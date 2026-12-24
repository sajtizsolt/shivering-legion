# Shivering Legion

Shivering Legion is a command line application and a system tray applet written in C, which enables the Extreme Cooling feature of Lenovo Nerve Sense on some Lenovo laptops.

## Installation

### From source code

To install the application simply clone the source code, compile it with `make` and install it with `make install`. You will need the GTK3 development libraries (e.g., `libgtk-3-dev` on Debian/Ubuntu based distros) to compile the tray applet. Please note, that only the last step needs root privileges, because it copies the executables into your `/usr/bin` directory.

```
$ git clone https://github.com/sajtizsolt/shivering-legion
$ cd shivering-legion
$ make
$ sudo make install
```

If you only need the command line application, use `make compile` and `sudo make install-cli` instead. These do not need GTK3.

### Uninstall

To uninstall the application, you can also use `make`. You will also need root privileges to remove the executables from `/usr/bin`. Thanks for giving it a try!

```
$ sudo make uninstall
$ cd ..
$ rm -rf shivering-legion
```

## Usage

### Command Line

To start using the application you should execute a simple command. You will need root privileges to use `start`, `stop` and `status`, because the program will communicate with the embedded controller of your system.

```
$ sudo shivering-legion [help|info|start|stop|status]
```

Extreme Cooling stays active until you stop it. On laptops not listed under [Compatibility](#compatibility), `start`, `stop` and the tray applet need the `--force` option.

The embedded controller is accessed through the `ec_sys` module of the Linux kernel, which is loaded automatically. Most distributions provide it, but the kernels of Fedora and RHEL do not. If Secure Boot is enabled, the kernel usually does not allow starting or stopping Extreme Cooling.

### Tray Applet

A lightweight GTK3 tray applet is also included. Run it in the background to access start and stop controls directly from your system tray:

```
$ shivering-legion-tray &
```

Please do not use `sudo` here, the applet refuses to run as root. It asks for your password when it starts, because it uses `pkexec` (part of polkit) to run the underlying CLI tool with root privileges. The password prompt needs a polkit authentication agent, which most desktops start automatically.

The applet needs a desktop that supports X11 tray icons, and it exits if it cannot find a system tray. If Extreme Cooling is active when you quit the applet, it asks whether to stop it.

## Acknowledgement

Despite of creating a tool like this was an original idea, during my research I've found a great Python application called [ExtremeCooling4Linux](https://gitlab.com/OdinTdh/extremecooling4linux) which already allows the feature. It's a nice desktop app created by Alberto Vicente, maybe it's the easier choice for most people.

## Compatibility

The application was tested on my Lenovo Legion Y530-15ICH. According to ExtremeCooling4Linux, the feature also works on the Legion Y520-15IKB, Legion Y540-15IRH and Rescuer R720-15IKB. I appreciate every form of feedback!

It should work on the Y720 and similar models as well, but there you need the `--force` option. Please only use it if Lenovo Nerve Sense offers Extreme Cooling on your laptop.

This application will only work on Linux, on Windows please stick with Lenovo Nerve Sense.
