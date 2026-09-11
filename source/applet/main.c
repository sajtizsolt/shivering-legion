#pragma GCC diagnostic ignored "-Wdeprecated-declarations"

#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <glib.h>

GtkStatusIcon *tray_icon;
GtkWidget *menu;
GtkWidget *menu_item_start;
GtkWidget *menu_item_stop;
GtkWidget *menu_item_quit;

static gboolean check_status(gpointer data) {
    (void)data;
    FILE *fp;
    char path[1035];
    int is_active = -1;

    // Call shivering-legion status. Since this GUI runs as root, we don't need sudo.
    // The executable is assumed to be in the PATH (e.g. /usr/bin)
    fp = popen("shivering-legion status 2>&1", "r");
    if (fp == NULL) {
        return TRUE; // keep running
    }

    while (fgets(path, sizeof(path), fp) != NULL) {
        if (strstr(path, "Extreme Cooling is active") != NULL) {
            is_active = 1;
        } else if (strstr(path, "Extreme Cooling is inactive") != NULL) {
            is_active = 0;
        }
    }
    pclose(fp);

    if (is_active == 1) {
        gtk_status_icon_set_tooltip_text(tray_icon, "Extreme Cooling: ACTIVE");
        gtk_status_icon_set_from_icon_name(tray_icon, "weather-snow");
        gtk_widget_set_sensitive(menu_item_start, FALSE);
        gtk_widget_set_sensitive(menu_item_stop, TRUE);
    } else if (is_active == 0) {
        gtk_status_icon_set_tooltip_text(tray_icon, "Extreme Cooling: INACTIVE");
        gtk_status_icon_set_from_icon_name(tray_icon, "weather-clear");
        gtk_widget_set_sensitive(menu_item_start, TRUE);
        gtk_widget_set_sensitive(menu_item_stop, FALSE);
    } else {
        gtk_status_icon_set_tooltip_text(tray_icon, "Extreme Cooling: UNKNOWN");
        gtk_status_icon_set_from_icon_name(tray_icon, "dialog-warning");
        gtk_widget_set_sensitive(menu_item_start, FALSE);
        gtk_widget_set_sensitive(menu_item_stop, FALSE);
    }

    return TRUE;
}

static void on_start_clicked(GtkMenuItem *item, gpointer data) {
    (void)item;
    (void)data;
    system("shivering-legion start");
    check_status(NULL); // immediately update
}

static void on_stop_clicked(GtkMenuItem *item, gpointer data) {
    (void)item;
    (void)data;
    system("shivering-legion stop");
    check_status(NULL);
}

static void on_quit_clicked(GtkMenuItem *item, gpointer data) {
    (void)item;
    (void)data;
    gtk_main_quit();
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
    gtk_init(&argc, &argv);

    tray_icon = gtk_status_icon_new();
    gtk_status_icon_set_from_icon_name(tray_icon, "dialog-information");
    gtk_status_icon_set_tooltip_text(tray_icon, "Shivering Legion Tray");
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

    // Run initial check
    check_status(NULL);

    // Check status every 5 seconds
    g_timeout_add_seconds(5, check_status, NULL);

    gtk_main();

    return 0;
}
