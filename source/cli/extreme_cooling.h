#ifndef EXTREME_COOLING_H
#define EXTREME_COOLING_H

int isExtremeCoolingSupported(const char* dmiPath);

// Succeeds only on models where Extreme Cooling is confirmed to work.
int isModelKnown(const char* dmiPath);

// Both return the state that the controller reports: 1 is active, 0 is inactive, -1 is unknown.
int getExtremeCoolingStatus(void);
int setExtremeCooling(const int active);

#endif /* EXTREME_COOLING_H */
