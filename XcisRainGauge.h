#ifndef XcisRainGauge_h
#define XcisRainGauge_h
#include "Sensor.h"
#include "Arduino.h"
#include <XcisMessage.h>
#include "Device.h"

// Digital PIN for Pulse Inpit
#define PULSE 20

class XcisRainGauge : public Sensor {
    public:
        XcisRainGauge();
        void initialise();
        void execute();
        void execute(int mode){;}
        void processMessage(uint8_t *data, uint8_t *responseData,int8_t snr, int16_t rssi, uint8_t hops, uint8_t loraID);
    

    private:
        uint8_t loraID;
        void storePulseCount();
        void countPulses();
        unsigned long delayStart; // the time the delay started
        unsigned long delayStartPulse;

        bool delayRunning; // true if still waiting for delay to finish
        uint16_t pulseCount;
        uint16_t accumulatedPulses;
        uint32_t accumulatedDataToken;
        int inputState;
        int lastInputState;
      
};
#endif