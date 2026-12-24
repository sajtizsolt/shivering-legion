#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "argument_parser.h"
#include "file_util.h"

int isArgumentValid(const int argc, const char* argv[]) {
  if (argc != 2 && !isForced(argc, argv)) {
    printf("Please only give one argument (help/info/start/stop/status/listen) and optionally --force\n");
    showHelp();
    return -1;
  }
  if (getCommand(argv[1]) == -1) {
    printf("Invalid argument! Accepted arguments: help/info/start/stop/status/listen\n");
    return -2;
  }
  return 0;
}

int isForced(const int argc, const char* argv[]) {
  return argc == 3 && strcmp(argv[2], "--force") == 0;
}

int getCommand(const char* argument) {
  if (strcmp(argument, "help") == 0) {
    return HELP;
  } else if (strcmp(argument, "info") == 0) {
    return INFO;
  } else if (strcmp(argument, "start") == 0) {
    return START;
  } else if (strcmp(argument, "stop") == 0) {
    return STOP;
  } else if (strcmp(argument, "status") == 0) {
    return STATUS;
  } else if (strcmp(argument, "listen") == 0) {
    return LISTEN;
  } else {
    return -1;
  }
}

void showHelp(void) {
  printf("Usage:\n  shivering-legion <command> [--force]\n\nCommands without root privileges:\n  help   - show help\n  info   - show system info\n\nCommands with root privileges:\n  start  - start Extreme Cooling\n  stop   - stop Extreme Cooling\n  status - show Extreme Cooling status\n  listen - run the start, stop and status commands read from the standard input (used by the tray applet)\n\nOptions:\n  --force - allow changes on laptops where Extreme Cooling is not confirmed to work\n");
}

static void showDmiValue(const char* dmiPath, const char* label, const char* name) {
  char value[DMI_VALUE_SIZE];
  const int available = readSystemValue(dmiPath, name, value, sizeof(value)) == 0;
  printf("%s: %s\n", label, available ? value : "not available");
}

int showSystemInfo(const char* dmiPath) {
  if (access(dmiPath, R_OK) != 0) {
    fprintf(stderr, "Failed to read the system information from %s.\n", dmiPath);
    return -1;
  }
  printf("[BIOS]\n");
  showDmiValue(dmiPath, "Date", "bios_date");
  showDmiValue(dmiPath, "Release", "bios_release");
  showDmiValue(dmiPath, "Vendor", "bios_vendor");
  showDmiValue(dmiPath, "Version", "bios_version");
  printf("[BOARD]\n");
  showDmiValue(dmiPath, "Name", "board_name");
  showDmiValue(dmiPath, "Vendor", "board_vendor");
  printf("[CHASSIS]\n");
  showDmiValue(dmiPath, "Type", "chassis_type");
  showDmiValue(dmiPath, "Vendor", "chassis_vendor");
  printf("[PRODUCT]\n");
  showDmiValue(dmiPath, "Name", "product_name");
  showDmiValue(dmiPath, "Version", "product_version");
  return 0;
}
