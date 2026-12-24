#include "discrete_gpu.h"

#include <dirent.h>
#include <stdio.h>
#include <string.h>

#include "file_util.h"

static const char * const PCI_DEVICES_PATH = "/sys/bus/pci/devices";

int isDiscreteGpuPowered(void) {
  DIR* devices = opendir(PCI_DEVICES_PATH);
  if (devices == NULL) {
    return 1;
  }
  int powered = 0;
  const struct dirent* device;
  while (!powered && (device = readdir(devices)) != NULL) {
    char path[sizeof(device->d_name) + 32];
    char value[32];
    unsigned int bus;
    // The integrated GPU of the known models is on bus 0. Class 0x03 means display controllers.
    if (sscanf(device->d_name, "%*x:%x:", &bus) != 1 || bus == 0) {
      continue;
    }
    snprintf(path, sizeof(path), "%s/%s", PCI_DEVICES_PATH, device->d_name);
    if (readSystemValue(path, "class", value, sizeof(value)) != 0 || strncmp(value, "0x03", 4) != 0) {
      continue;
    }
    // Reading the power state does not wake the device. Kernels before 5.11 do not provide it.
    powered = readSystemValue(path, "power_state", value, sizeof(value)) != 0 || strcmp(value, "D3cold") != 0;
  }
  closedir(devices);
  return powered;
}
