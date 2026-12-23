#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "argument_parser.h"
#include "file_util.h"

int isArgumentValid(const int argc, const char* argv[]) {
  if (argc != 2) {
    printf("Please only give one argument: help/info/start/stop/status/listen\n");
    showHelp();
    return -1;
  }
  if (getCommand(argv[1]) == -1) {
    printf("Invalid argument! Accepted arguments: help/info/start/stop/status/listen\n");
    return -2;
  }
  return 0;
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
  printf("Usage:\n  sudo shivering-legion <command>\n\nCommands:\n  help   - show help\n  info   - show system info\n  start  - start Extreme Cooling\n  stop   - stop Extreme Cooling\n  status - show Extreme Cooling status\n  listen - run the start, stop and status commands read from the standard input (used by the tray applet)\n");
}

static void showDmiValue(const char* dmiPath, const char* label, const char* name) {
  char value[DMI_VALUE_SIZE];
  if (readDmiValue(dmiPath, name, value, sizeof(value)) != 0) {
    printf("Failed to read file: %s/%s\n", dmiPath, name);
    exit(1);
  }
  printf("%s: %s\n", label, value);
}

void showSystemInfo(const char* dmiPath) {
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
}
