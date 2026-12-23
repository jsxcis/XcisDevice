#include "XcisBoard.h"

#if defined(ARDUINO_AVR_UNO)
const char board[] = "ARDUINO_AVR_UNO";
#elif defined(ARDUINO_AVR_MEGA2560)
const char board[] = "ARDUINO_AVR_MEGA2560";
#elif defined(__AVR_ATmega1284P__)
const char board[] = "__AVR_ATmega1284P__";
#elif defined(__AVR_ATmega1284__)
const char board[] = "__AVR_ATmega1284__";
#else
const char board[] = "XCIS Pro or Pro mini";
#endif
