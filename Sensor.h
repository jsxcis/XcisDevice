#ifndef Sensor_h
#define Sensor_h
#include "Arduino.h"
#include "XcisMessage.h"

// Analog PIN for Battery input
#define BATTERY_VOLTAGE A0


class Sensor {
    public:
        Sensor();
        virtual void initialise()=0;
        virtual void execute()=0;
        virtual void execute(int mode)=0;
        virtual void processMessage(uint8_t *data, uint8_t *responseData,int8_t snr, int16_t rssi, uint8_t hops, uint8_t loraID)=0;
        void setLoraID(uint8_t loraID){this->loraID = loraID;};
        uint8_t getLoraID(){return loraID;};
        uint16_t getVoltageBytes();

        XcisMessage xcisMessage;
        uint8_t loraID;
};
#endif