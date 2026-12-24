#include "embedded_controller.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

// The kernel's ec_sys interface takes the same lock as the kernel's own controller driver.
// Direct access to the I/O ports cannot do that and can corrupt transactions on both sides.
static const char * const CONTROLLER_PATH = "/sys/kernel/debug/ec/ec0/io";
static const char * const WRITE_SUPPORT_PATH = "/sys/module/ec_sys/parameters/write_support";

static void printError(const char * const action) {
  const int error = errno;
  const char* reason = strerror(error);
  if (error == EACCES) {
    reason = "Root privileges are needed";
  } else if (error == EPERM) {
    reason = "The kernel does not allow it, probably because Secure Boot is enabled";
  } else if (error == ENOENT) {
    reason = "The kernel does not provide the ec_sys module";
  }
  fprintf(stderr, "Error while %s: %s.\n", action, reason);
}

static void loadControllerModule(void) {
  // The tray applet asks for the status every few seconds, but a missing module stays missing.
  static int attempted = 0;
  if (attempted) {
    return;
  }
  attempted = 1;
  char command[] = "modprobe";
  char quiet[] = "-q";
  char module[] = "ec_sys";
  char * const arguments[] = {command, quiet, module, NULL};
  char * const environment[] = {NULL};
  pid_t process;
  if (posix_spawn(&process, "/sbin/modprobe", NULL, NULL, arguments, environment) == 0) {
    waitpid(process, NULL, 0);
  }
}

int openEmbeddedController(const int writable) {
  const int flags = (writable ? O_RDWR : O_RDONLY) | O_CLOEXEC;
  int controller = open(CONTROLLER_PATH, flags);
  if (controller < 0 && errno == ENOENT) {
    loadControllerModule();
    controller = open(CONTROLLER_PATH, flags);
  }
  if (controller < 0) {
    printError("opening the embedded controller");
  }
  return controller;
}

int readRegister(const int controller, const unsigned char address, unsigned char * const value) {
  if (pread(controller, value, 1, address) != 1) {
    printError("reading the embedded controller");
    return -1;
  }
  return 0;
}

// The kernel refuses writes unless a parameter is set, so set it only for this one write.
static int writeWithSupport(const int controller, const unsigned char address, const unsigned char value) {
  char writeSupport;
  const int parameter = open(WRITE_SUPPORT_PATH, O_RDWR | O_CLOEXEC);
  if (parameter < 0 || pread(parameter, &writeSupport, 1, 0) != 1 || pwrite(parameter, "Y", 1, 0) != 1) {
    printError("enabling writes to the embedded controller");
    if (parameter >= 0) {
      close(parameter);
    }
    return -1;
  }
  const int failed = pwrite(controller, &value, 1, address) != 1;
  if (failed) {
    printError("writing the embedded controller");
  }
  if (pwrite(parameter, &writeSupport, 1, 0) != 1) {
    printError("restoring the write protection of the embedded controller");
  }
  close(parameter);
  return failed ? -1 : 0;
}

int writeRegister(const int controller, const unsigned char address, const unsigned char value) {
  // Do not let a signal end the program while writes are enabled.
  sigset_t signals;
  sigset_t previousSignals;
  sigfillset(&signals);
  sigprocmask(SIG_BLOCK, &signals, &previousSignals);
  const int result = writeWithSupport(controller, address, value);
  sigprocmask(SIG_SETMASK, &previousSignals, NULL);
  return result;
}
