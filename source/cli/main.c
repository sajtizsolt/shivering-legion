#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "argument_parser.h"
#include "file_util.h"
#include "extreme_cooling.h"

// If a standard stream is closed, the controller could take its place, and messages would be written into it.
static void openStandardStreams(void) {
  int descriptor;
  do {
    descriptor = open("/dev/null", O_RDWR);
  } while (descriptor >= 0 && descriptor <= STDERR_FILENO);
  if (descriptor < 0) {
    perror("Error while opening /dev/null");
    exit(EXIT_FAILURE);
  }
  close(descriptor);
}

// Succeeds only if the controller reports the state that the command asked for.
static int runCommand(const int command) {
  const int status = command == STATUS ? getExtremeCoolingStatus() : setExtremeCooling(command == START);
  if (status == 1) {
    printf("Extreme Cooling is active.\n");
  } else if (status == 0) {
    printf("Extreme Cooling is inactive.\n");
  } else {
    printf("Extreme Cooling is in an unknown state.\n");
  }
  if (command == STATUS) {
    return status == -1 ? -1 : 0;
  }
  return status == (command == START) ? 0 : -1;
}

static void listenForCommands(void) {
  char line[16];
  setvbuf(stdout, NULL, _IOLBF, 0);
  // Reads one command per line and skips the rest of a line that is too long.
  while (scanf(" %15[^\n]%*[^\n]", line) == 1) {
    const int command = getCommand(line);
    if (command == START || command == STOP || command == STATUS) {
      runCommand(command);
    } else {
      fprintf(stderr, "Invalid command! Accepted commands: start/stop/status\n");
    }
  }
}

int main(const int argc, const char* argv[]) {
  openStandardStreams();

  if (isArgumentValid(argc, argv) != 0) {
    return EXIT_FAILURE;
  }

  const int command = getCommand(argv[1]);
  if (command == HELP) {
    showHelp();
    return EXIT_SUCCESS;
  } else if (command == INFO) {
    return showSystemInfo(SYSTEM_DMI_PATH_LINUX) == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
  }

  if (isExtremeCoolingSupported(SYSTEM_DMI_PATH_LINUX) != 0) {
    return EXIT_FAILURE;
  }
  if (command != STATUS && !isForced(argc, argv) && isModelKnown(SYSTEM_DMI_PATH_LINUX) != 0) {
    return EXIT_FAILURE;
  }

  if (command == LISTEN) {
    listenForCommands();
    return EXIT_SUCCESS;
  }
  return runCommand(command) == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
