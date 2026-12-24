#include "file_util.h"

#include <stdio.h>
#include <string.h>

const char * const SYSTEM_DMI_PATH_LINUX = "/sys/devices/virtual/dmi/id";

int readSystemValue(const char* directory, const char* name, char* buffer, const size_t size) {
  char path[256];
  const int length = snprintf(path, sizeof(path), "%s/%s", directory, name);
  if (length < 0 || (size_t) length >= sizeof(path)) {
    return -1;
  }
  FILE* file = fopen(path, "r");
  if (file == NULL) {
    return -1;
  }
  const char* line = fgets(buffer, (int) size, file);
  fclose(file);
  if (line == NULL) {
    return -1;
  }
  buffer[strcspn(buffer, "\n")] = '\0';
  return 0;
}
