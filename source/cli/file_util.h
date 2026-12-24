#ifndef FILE_UTIL_H
#define FILE_UTIL_H

#include <stddef.h>

#define DMI_VALUE_SIZE 256

extern const char * const SYSTEM_DMI_PATH_LINUX;

int readSystemValue(const char* directory, const char* name, char* buffer, const size_t size);

#endif /* FILE_UTIL_H */
