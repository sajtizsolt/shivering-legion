#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "argument_parser.h"
#include "file_util.h"
#include "extreme_cooling.h"

#define PARENT_CHECK_MILLISECONDS 1000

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

static void runLine(const char* line) {
  const int command = getCommand(line);
  if (command == START || command == STOP || command == STATUS) {
    runCommand(command);
  } else {
    fprintf(stderr, "Invalid command! Accepted commands: start/stop/status\n");
  }
}

// Reads one command per line until the input ends or the parent exits. The input alone is not enough, because any
// other process of the user can open the pipe of the tray applet and keep it open after the applet exited. The applet
// passes its own process ID, because it may have exited before this program could ask for its parent.
static void listenForCommands(const pid_t expectedParent) {
  const pid_t parent = expectedParent != 0 ? expectedParent : getppid();
  struct pollfd input = {STDIN_FILENO, POLLIN, 0};
  char line[16];
  size_t length = 0;
  setvbuf(stdout, NULL, _IOLBF, 0);
  while (1) {
    const int ready = poll(&input, 1, PARENT_CHECK_MILLISECONDS);
    if (getppid() != parent) {
      return;
    }
    if (ready == 0 || (ready < 0 && errno == EINTR)) {
      continue;
    }
    char character;
    const int ended = ready < 0 || read(STDIN_FILENO, &character, 1) != 1;
    if (!ended && character != '\n') {
      // No command fills the buffer, so a line that is too long stays invalid without its end.
      if (length < sizeof(line) - 1) {
        line[length++] = character;
      }
      continue;
    }
    if (length > 0) {
      line[length] = '\0';
      runLine(line);
      length = 0;
    }
    if (ended) {
      return;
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
    listenForCommands(getParentOption(argc, argv));
    return EXIT_SUCCESS;
  }
  return runCommand(command) == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
