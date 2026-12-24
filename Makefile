CFLAGS?=-O2
COMPILER_FLAGS=-Wall -Wextra -Wfloat-equal -Wundef -Wshadow -Wpointer-arith -Wcast-align -Wstrict-prototypes -Wstrict-overflow=5 -Wwrite-strings -Waggregate-return -Wcast-qual -Wswitch-default -Wswitch-enum -Wconversion -Wunreachable-code

TARGET_EXECUTABLE=shivering-legion
TRAY_EXECUTABLE=shivering-legion-tray
TRAY_POLICY=io.github.sajtizsolt.shivering-legion.policy

SOURCE_FILES=source/cli/main.c source/cli/argument_parser.c source/cli/file_util.c source/cli/discrete_gpu.c source/cli/embedded_controller.c source/cli/extreme_cooling.c
HEADER_FILES=$(wildcard source/cli/*.h)
TRAY_SOURCE_FILES=source/applet/main.c

GTK_CFLAGS=`pkg-config --cflags gtk+-3.0`
GTK_LIBS=`pkg-config --libs gtk+-3.0`

BIN_DIRECTORY=$(DESTDIR)/usr/bin
POLICY_DIRECTORY=$(DESTDIR)/usr/share/polkit-1/actions

.PHONY: all clean compile compile-tray install install-cli install-tray uninstall

# Keeps the order of the targets in commands like "make -j clean all"
.NOTPARALLEL:

all: compile compile-tray

clean:
	$(RM) $(TARGET_EXECUTABLE) $(TRAY_EXECUTABLE)

compile: $(TARGET_EXECUTABLE)

compile-tray: $(TRAY_EXECUTABLE)

$(TARGET_EXECUTABLE): $(SOURCE_FILES) $(HEADER_FILES)
	$(CC) $(COMPILER_FLAGS) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $(SOURCE_FILES)

$(TRAY_EXECUTABLE): $(TRAY_SOURCE_FILES)
	$(CC) $(COMPILER_FLAGS) $(CPPFLAGS) $(CFLAGS) $(GTK_CFLAGS) $(LDFLAGS) -o $@ $(TRAY_SOURCE_FILES) $(GTK_LIBS)

install: install-cli install-tray

install-cli: $(TARGET_EXECUTABLE)
	install -D -m 755 $(TARGET_EXECUTABLE) "$(BIN_DIRECTORY)/$(TARGET_EXECUTABLE)"

install-tray: $(TRAY_EXECUTABLE)
	install -D -m 755 $(TRAY_EXECUTABLE) "$(BIN_DIRECTORY)/$(TRAY_EXECUTABLE)"
	install -D -m 644 source/applet/$(TRAY_POLICY) "$(POLICY_DIRECTORY)/$(TRAY_POLICY)"

uninstall:
	$(RM) "$(BIN_DIRECTORY)/$(TARGET_EXECUTABLE)"
	$(RM) "$(BIN_DIRECTORY)/$(TRAY_EXECUTABLE)"
	$(RM) "$(POLICY_DIRECTORY)/$(TRAY_POLICY)"
