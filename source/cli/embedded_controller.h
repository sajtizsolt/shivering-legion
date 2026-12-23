#ifndef EMBEDDED_CONTROLLER_H
#define EMBEDDED_CONTROLLER_H

int openEmbeddedController(const int writable);
int readRegister(const int controller, const unsigned char address, unsigned char * const value);
int writeRegister(const int controller, const unsigned char address, const unsigned char value);

#endif /* EMBEDDED_CONTROLLER_H */
