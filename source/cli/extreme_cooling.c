#include "extreme_cooling.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <unistd.h>

#include "discrete_gpu.h"
#include "embedded_controller.h"
#include "file_util.h"

static const unsigned char EXTREME_COOLING_REGISTER = 0xBD;
static const unsigned char EXTREME_COOLING_ACTIVE = 0x40;
static const unsigned char EXTREME_COOLING_INACTIVE = 0x00;
// The firmware sets this bit while the discrete GPU is powered on, it does not belong to Extreme Cooling.
static const unsigned char GPU_ON = 0x80;

// Other laptops can use the same register for something else, and their controller accepts the new value all the same.
// The product version contains these names with different prefixes, e.g., "Lenovo Legion Y530-15ICH".
static const char * const KNOWN_MODELS[] = {"Y520-15IKB", "Y530-15ICH", "Y540-15IRH", "R720-15IKB"};

// Stores the register value that start replaced, and serialises start and stop.
static const char * const STATE_PATH = "/run/shivering-legion";

int isExtremeCoolingSupported(const char* dmiPath) {
  char vendor[DMI_VALUE_SIZE];
  char chassisType[DMI_VALUE_SIZE];
  if (readSystemValue(dmiPath, "sys_vendor", vendor, sizeof(vendor)) != 0 || readSystemValue(dmiPath, "chassis_type", chassisType, sizeof(chassisType)) != 0) {
    fprintf(stderr, "Failed to read the system information from %s.\n", dmiPath);
    return -1;
  }
  if (strcmp(vendor, "LENOVO") != 0) {
    fprintf(stderr, "Extreme Cooling is only supported by LENOVO laptops. The detected manufacturer is %s.\n", vendor);
    return -1;
  }
  const int type = atoi(chassisType);
  if (!(type == 9 || type == 10 || type == 14)) {
    fprintf(stderr, "Extreme Cooling is only supported by LENOVO laptops with chassis type 9, 10 or 14. The detected chassis type is %d.\n", type);
    return -1;
  }
  return 0;
}

int isModelKnown(const char* dmiPath) {
  char model[DMI_VALUE_SIZE];
  if (readSystemValue(dmiPath, "product_version", model, sizeof(model)) != 0) {
    strcpy(model, "unknown model");
  }
  for (size_t i = 0; i < sizeof(KNOWN_MODELS) / sizeof(KNOWN_MODELS[0]); ++i) {
    if (strstr(model, KNOWN_MODELS[i]) != NULL) {
      return 0;
    }
  }
  fprintf(stderr, "Extreme Cooling is not confirmed to work on this laptop (%s), and changing it could cause damage. Use --force to do it anyway.\n", model);
  return -1;
}

static int toStatus(const unsigned char value) {
  const int withoutGpu = value & ~GPU_ON;
  if (withoutGpu == EXTREME_COOLING_ACTIVE) {
    return 1;
  }
  return withoutGpu == EXTREME_COOLING_INACTIVE ? 0 : -1;
}

static int readStatus(const int controller, unsigned char * const value) {
  if (readRegister(controller, EXTREME_COOLING_REGISTER, value) != 0) {
    return -1;
  }
  const int status = toStatus(*value);
  if (status == -1) {
    fprintf(stderr, "Unexpected value in the Extreme Cooling register: 0x%02X. This laptop may not be supported.\n", *value);
  }
  return status;
}

int getExtremeCoolingStatus(void) {
  const int controller = openEmbeddedController(0);
  if (controller < 0) {
    return -1;
  }
  unsigned char value;
  const int status = readStatus(controller, &value);
  close(controller);
  return status;
}

// Returns the value for stopping Extreme Cooling without a wrong report about the discrete GPU.
static unsigned char getInactiveValue(const unsigned char value, const int stateFile) {
  if (value & GPU_ON) {
    return GPU_ON;
  }
  // Start cleared the bit of the GPU, but the GPU may have been powered off since then.
  unsigned char replaced;
  if (pread(stateFile, &replaced, 1, 0) == 1 && replaced == GPU_ON && isDiscreteGpuPowered()) {
    return GPU_ON;
  }
  return EXTREME_COOLING_INACTIVE;
}

static int changeStatus(const int controller, const int stateFile, const int active) {
  unsigned char value;
  int status = readStatus(controller, &value);
  if (status == !active) {
    unsigned char target = EXTREME_COOLING_ACTIVE;
    if (active) {
      if (pwrite(stateFile, &value, 1, 0) != 1) {
        fprintf(stderr, "Error while writing %s: %s.\n", STATE_PATH, strerror(errno));
        return status;
      }
    } else {
      target = getInactiveValue(value, stateFile);
    }

    // A write that reports an error may still have changed the register, so always read it back.
    const int written = writeRegister(controller, EXTREME_COOLING_REGISTER, target) == 0;
    status = readStatus(controller, &value);
    if (written && status != active) {
      fprintf(stderr, "The embedded controller did not keep the new value.\n");
    }
  }
  // The stored value is only valid while Extreme Cooling is active.
  if (status == 0 && ftruncate(stateFile, 0) != 0) {
    fprintf(stderr, "Error while clearing %s: %s.\n", STATE_PATH, strerror(errno));
  }
  return status;
}

int setExtremeCooling(const int active) {
  const int controller = openEmbeddedController(1);
  if (controller < 0) {
    return -1;
  }
  int status = -1;
  const int stateFile = open(STATE_PATH, O_RDWR | O_CREAT | O_NOFOLLOW | O_CLOEXEC, 0600);
  if (stateFile < 0 || flock(stateFile, LOCK_EX) != 0) {
    fprintf(stderr, "Error while locking %s: %s.\n", STATE_PATH, strerror(errno));
  } else {
    status = changeStatus(controller, stateFile, active);
  }
  if (stateFile >= 0) {
    close(stateFile);
  }
  close(controller);
  return status;
}
