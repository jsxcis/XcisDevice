// UID Chip Class#ifndef Device_h
#ifndef PMEM_h
#define PMEM_h
#include "Arduino.h"
#include <EEPROM.h>

 // Sensor status payload 
    typedef struct{
        uint8_t loraID;
        uint8_t initFlag;
        uint8_t GWID;
        uint8_t GWIDinitFlag;
    } lorastate;

// Generated board UID, for boards without a UID chip.
// Kept clear of lorastate (address 0) so that PMEM::reset() does not erase it.
#define UID_EEPROM_ADDR 16
#define UID_EEPROM_MAGIC 0x5849

    typedef struct{
        uint16_t magic;
        uint32_t uid;
        uint16_t crc; // over magic and uid
    } uidrecord;

class PMEM
{
    public:
    PMEM();
    void initialise();
    void reset();
    void setLoraID(uint8_t loraID);
    uint8_t getLoraID();
    void setGWDeviceID(uint8_t GWID);
    uint8_t getGWDeviceID();
    void displayPMEM();
    bool getInitState();
    bool getGWIDInitState();
    bool isGWIDSet(); // true only if a gateway ID has really been saved
    bool readUID(uint32_t &uid);  // false if no valid UID is stored
    bool writeUID(uint32_t uid);  // false if it did not read back correctly

    private:
    uint8_t addr;

};


#endif