VERSION=1
SUBVERSION=2

COMPILER=gcc
COMPILER_FLAGS=-Wall -Wextra -Wfloat-equal -Wundef -Wshadow -Wpointer-arith -Wcast-align -Wstrict-prototypes -Wstrict-overflow=5 -Wwrite-strings -Waggregate-return -Wcast-qual -Wswitch-default -Wswitch-enum -Wconversion -Wunreachable-code

TARGET_EXECUTABLE=shivering-legion
TRAY_EXECUTABLE=shivering-legion-tray
TRAY_POLICY=io.github.sajtizsolt.shivering-legion.policy

SOURCE_FILES=source/cli/main.c source/cli/argument_parser.c source/cli/file_util.c source/cli/embedded_controller.c source/cli/extreme_cooling.c
TRAY_SOURCE_FILES=source/applet/main.c

GTK_CFLAGS=`pkg-config --cflags gtk+-3.0`
GTK_LIBS=`pkg-config --libs gtk+-3.0`

all: compile compile-tray

clean:
	$(RM) $(TARGET_EXECUTABLE) $(TRAY_EXECUTABLE)

compile:
	$(COMPILER) $(COMPILER_FLAGS) -o $(TARGET_EXECUTABLE) $(SOURCE_FILES)

compile-tray:
	$(COMPILER) $(COMPILER_FLAGS) $(GTK_CFLAGS) -o $(TRAY_EXECUTABLE) $(TRAY_SOURCE_FILES) $(GTK_LIBS)

install:
	cp $(TARGET_EXECUTABLE) $(DESTDIR)/usr/bin/
	cp $(TRAY_EXECUTABLE) $(DESTDIR)/usr/bin/
	install -D -m 644 source/applet/$(TRAY_POLICY) $(DESTDIR)/usr/share/polkit-1/actions/$(TRAY_POLICY)

uninstall:
	$(RM) $(DESTDIR)/usr/bin/$(TARGET_EXECUTABLE)
	$(RM) $(DESTDIR)/usr/bin/$(TRAY_EXECUTABLE)
	$(RM) $(DESTDIR)/usr/share/polkit-1/actions/$(TRAY_POLICY)
