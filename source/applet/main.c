#pragma GCC diagnostic ignored "-Wdeprecated-declarations"

#include <gio/gio.h>
#include <gtk/gtk.h>
#include <glib.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// The applet must never run as root: GTK loads code that any other program on the display can choose.
// Only the command line tool gets root privileges. pkexec starts it once, and then it reads commands
// from its standard input until the applet exits.
#define PKEXEC_PATH "/usr/bin/pkexec"
#define CLI_PATH "/usr/bin/shivering-legion"
#define TRAY_TIMEOUT_SECONDS 30

enum state { STATE_UNKNOWN, STATE_INACTIVE, STATE_ACTIVE };

static GtkStatusIcon *tray_icon;
static GtkWidget *menu;
static GtkWidget *menu_item_start;
static GtkWidget *menu_item_stop;
static GtkWidget *menu_item_quit;

static GSubprocess *cli;
static GDataInputStream *cli_output;
static GString *cli_messages;                 // Printed by the tool since its last status line
static GQueue expected_states = G_QUEUE_INIT; // One entry for every command without an answer yet
static guint tray_timer;                      // Runs while no tray shows the icon
static gulong embedded_handler;
static enum state last_known_state = STATE_UNKNOWN; // Never goes back to unknown
static GtkWidget *quit_dialog;   // The question about active Extreme Cooling, NULL if it is not open
static gboolean quit_after_stop;
static gboolean force;           // Allow laptops where Extreme Cooling is not confirmed to work

static void read_cli_output(void);

static gboolean may_be_active(void) {
    return last_known_state == STATE_ACTIVE || g_queue_find(&expected_states, GINT_TO_POINTER(STATE_ACTIVE)) != NULL;
}

static void show_error(const char *message, gboolean fatal) {
    GtkWidget *dialog = gtk_message_dialog_new(NULL, 0, GTK_MESSAGE_ERROR, GTK_BUTTONS_CLOSE, "%s", message);
    fprintf(stderr, "%s\n", message);
    if (fatal) {
        if (may_be_active()) {
            const char *note = force ? "Extreme Cooling may still be active. Use \"sudo shivering-legion stop --force\" to stop it."
                                     : "Extreme Cooling may still be active. Use \"sudo shivering-legion stop\" to stop it.";
            gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(dialog), "%s", note);
            fprintf(stderr, "%s\n", note);
        }
        gtk_dialog_run(GTK_DIALOG(dialog));
        exit(EXIT_FAILURE);
    }
    g_signal_connect(dialog, "response", G_CALLBACK(gtk_widget_destroy), NULL);
    gtk_widget_show(dialog);
}

static void show_state(enum state state) {
    if (state != STATE_UNKNOWN) {
        last_known_state = state;
    }
    const char *name = "UNKNOWN";
    const char *icon = "dialog-warning";
    if (state == STATE_ACTIVE) {
        name = "ACTIVE";
        icon = "weather-snow";
    } else if (state == STATE_INACTIVE) {
        name = "INACTIVE";
        icon = "weather-clear";
    }
    char *tooltip = g_strchomp(g_strdup_printf("Extreme Cooling: %s\n%s", name, cli_messages->str));
    gtk_status_icon_set_tooltip_text(tray_icon, tooltip);
    g_free(tooltip);
    gtk_status_icon_set_from_icon_name(tray_icon, icon);
    gtk_widget_set_sensitive(menu_item_start, state == STATE_INACTIVE);
    gtk_widget_set_sensitive(menu_item_stop, state == STATE_ACTIVE);
}

static void send_command(const char *command, enum state expected_state) {
    GOutputStream *input = g_subprocess_get_stdin_pipe(cli);
    if (g_output_stream_write_all(input, command, strlen(command), NULL, NULL, NULL)) {
        g_queue_push_tail(&expected_states, GINT_TO_POINTER(expected_state));
    }
}

static void on_cli_exited(void) {
    g_subprocess_wait(cli, NULL, NULL);
    // pkexec exits with 126 if the user closes the password prompt.
    if (g_subprocess_get_if_exited(cli) && g_subprocess_get_exit_status(cli) == 126) {
        exit(EXIT_FAILURE);
    }
    show_error(cli_messages->len > 0 ? cli_messages->str : "The command line tool stopped unexpectedly.", TRUE);
}

static void on_cli_output(GObject *source, GAsyncResult *result, gpointer data) {
    (void)source;
    (void)data;
    char *line = g_data_input_stream_read_line_finish(cli_output, result, NULL, NULL);
    if (line == NULL) {
        on_cli_exited();
        return;
    }

    enum state state = STATE_UNKNOWN;
    if (strcmp(line, "Extreme Cooling is active.") == 0) {
        state = STATE_ACTIVE;
    } else if (strcmp(line, "Extreme Cooling is inactive.") == 0) {
        state = STATE_INACTIVE;
    } else if (strcmp(line, "Extreme Cooling is in an unknown state.") != 0) {
        g_string_append_printf(cli_messages, "%s\n", line);
        g_free(line);
        read_cli_output();
        return;
    }
    g_free(line);

    show_state(state);
    enum state expected_state = GPOINTER_TO_INT(g_queue_pop_head(&expected_states));
    if (expected_state == STATE_ACTIVE && state == STATE_UNKNOWN) {
        last_known_state = STATE_ACTIVE; // The tool could not read the result, but it may have changed the register
    }
    if (quit_after_stop && expected_state == STATE_INACTIVE) {
        if (state == STATE_INACTIVE && !may_be_active()) {
            gtk_main_quit();
            return;
        }
        quit_after_stop = g_queue_find(&expected_states, GINT_TO_POINTER(STATE_INACTIVE)) != NULL;
    }
    if (expected_state != STATE_UNKNOWN && expected_state != state) {
        show_error(cli_messages->len > 0 ? cli_messages->str : "Extreme Cooling could not be changed.", FALSE);
    }
    g_string_truncate(cli_messages, 0);
    read_cli_output();
}

static void read_cli_output(void) {
    g_data_input_stream_read_line_async(cli_output, G_PRIORITY_DEFAULT, NULL, on_cli_output, NULL);
}

static gboolean check_status(gpointer data) {
    (void)data;
    if (g_queue_is_empty(&expected_states)) {
        send_command("status\n", STATE_UNKNOWN);
    }
    return TRUE;
}

static void start_cli(void) {
    GError *error = NULL;
    char *parent_option = g_strdup_printf("--parent=%d", (int)getpid());
    // Without a graphical prompt pkexec would ask in the terminal, which suspends an applet in the background.
    cli = g_subprocess_new(G_SUBPROCESS_FLAGS_STDIN_PIPE | G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_MERGE,
                           &error, PKEXEC_PATH, "--disable-internal-agent", CLI_PATH, "listen", parent_option, force ? "--force" : NULL, NULL);
    g_free(parent_option);
    if (cli == NULL) {
        show_error(error->message, TRUE);
    }
    cli_output = g_data_input_stream_new(g_subprocess_get_stdout_pipe(cli));
    read_cli_output();
    send_command("status\n", STATE_UNKNOWN);

    // Check status every 5 seconds
    g_timeout_add_seconds(5, check_status, NULL);
}

static gboolean on_tray_missing(gpointer data) {
    (void)data;
    g_signal_handler_disconnect(tray_icon, embedded_handler);
    show_error("No system tray was found. The applet needs a desktop that supports X11 tray icons.", TRUE);
    return FALSE;
}

static void on_embedded_changed(GObject *object, GParamSpec *property, gpointer data) {
    (void)object;
    (void)property;
    (void)data;
    if (tray_timer != 0) {
        g_source_remove(tray_timer);
        tray_timer = 0;
    }
    if (!gtk_status_icon_is_embedded(tray_icon)) {
        tray_timer = g_timeout_add_seconds(TRAY_TIMEOUT_SECONDS, on_tray_missing, NULL);
    } else if (cli == NULL) {
        start_cli();
    }
}

static void on_start_clicked(GtkMenuItem *item, gpointer data) {
    (void)item;
    (void)data;
    send_command("start\n", STATE_ACTIVE);
}

static void on_stop_clicked(GtkMenuItem *item, gpointer data) {
    (void)item;
    (void)data;
    send_command("stop\n", STATE_INACTIVE);
}

static void on_quit_response(GtkDialog *dialog, gint response, gpointer data) {
    (void)data;
    gtk_widget_destroy(GTK_WIDGET(dialog));
    quit_dialog = NULL;
    if (response == GTK_RESPONSE_YES) {
        quit_after_stop = TRUE;
        send_command("stop\n", STATE_INACTIVE);
    } else if (response == GTK_RESPONSE_NO) {
        gtk_main_quit();
    }
}

static void on_quit_clicked(GtkMenuItem *item, gpointer data) {
    (void)item;
    (void)data;
    if (!may_be_active()) {
        gtk_main_quit();
        return;
    }
    if (quit_dialog == NULL) {
        quit_dialog = gtk_message_dialog_new(NULL, 0, GTK_MESSAGE_QUESTION, GTK_BUTTONS_NONE,
                                             "Do you want to stop Extreme Cooling before quitting?");
        gtk_dialog_add_buttons(GTK_DIALOG(quit_dialog), "Cancel", GTK_RESPONSE_CANCEL, "Leave It Active", GTK_RESPONSE_NO,
                               "Stop and Quit", GTK_RESPONSE_YES, NULL);
        gtk_dialog_set_default_response(GTK_DIALOG(quit_dialog), GTK_RESPONSE_YES);
        g_signal_connect(quit_dialog, "response", G_CALLBACK(on_quit_response), NULL);
    }
    gtk_window_present(GTK_WINDOW(quit_dialog));
}

static void on_popup_menu(GtkStatusIcon *status_icon, guint button, guint activate_time, gpointer user_data) {
    (void)user_data;
    gtk_menu_popup(GTK_MENU(menu), NULL, NULL, gtk_status_icon_position_menu, status_icon, button, activate_time);
}

static void on_activate(GtkStatusIcon *status_icon, gpointer user_data) {
    (void)user_data;
    gtk_menu_popup(GTK_MENU(menu), NULL, NULL, gtk_status_icon_position_menu, status_icon, 1, gtk_get_current_event_time());
}

int main(int argc, char **argv) {
    // This has to happen before gtk_init, which already loads modules.
    if (getuid() == 0 || geteuid() == 0) {
        fprintf(stderr, "Do not run the tray applet as root. Start it as your normal user, and it will ask for a password.\n");
        return EXIT_FAILURE;
    }

    signal(SIGPIPE, SIG_IGN);
    gdk_set_allowed_backends("x11"); // GtkStatusIcon needs X11 or XWayland
    gtk_init(&argc, &argv);

    force = argc == 2 && strcmp(argv[1], "--force") == 0;
    if (argc > 1 && !force) {
        fprintf(stderr, "Usage: shivering-legion-tray [--force]\n");
        return EXIT_FAILURE;
    }

    tray_icon = gtk_status_icon_new();
    gtk_status_icon_set_visible(tray_icon, TRUE);

    menu = gtk_menu_new();
    
    menu_item_start = gtk_menu_item_new_with_label("Start Extreme Cooling");
    g_signal_connect(menu_item_start, "activate", G_CALLBACK(on_start_clicked), NULL);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), menu_item_start);

    menu_item_stop = gtk_menu_item_new_with_label("Stop Extreme Cooling");
    g_signal_connect(menu_item_stop, "activate", G_CALLBACK(on_stop_clicked), NULL);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), menu_item_stop);

    GtkWidget *separator = gtk_separator_menu_item_new();
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), separator);

    menu_item_quit = gtk_menu_item_new_with_label("Quit");
    g_signal_connect(menu_item_quit, "activate", G_CALLBACK(on_quit_clicked), NULL);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), menu_item_quit);

    gtk_widget_show_all(menu);

    g_signal_connect(tray_icon, "popup-menu", G_CALLBACK(on_popup_menu), NULL);
    g_signal_connect(tray_icon, "activate", G_CALLBACK(on_activate), NULL);

    cli_messages = g_string_new(NULL);
    show_state(STATE_UNKNOWN);

    // Do not ask for the password until there is a tray that shows the icon
    embedded_handler = g_signal_connect(tray_icon, "notify::embedded", G_CALLBACK(on_embedded_changed), NULL);
    on_embedded_changed(NULL, NULL, NULL);

    gtk_main();

    return 0;
}
