// UID Class
#include "pmem.h"
#include <stddef.h>
#include <util/crc16.h>

//We create two fucntions for writing and reading data from the EEPROM

template <class T> int EEPROM_writeAnything(int ee, const T& value)

{

    const byte* p = (const byte*)(const void*)&value;

    unsigned int i;

    for (i = 0; i < sizeof(value); i++)

          EEPROM.write(ee++, *p++);

    return i;

}



template <class T> int EEPROM_readAnything(int ee, T& value)

{

    byte* p = (byte*)(void*)&value;

    unsigned int i;

    for (i = 0; i < sizeof(value); i++)

          *p++ = EEPROM.read(ee++);

    return i;

}



PMEM::PMEM()
{
    addr = 0;

}
void PMEM::initialise()
{
    Serial.println("PMEM::initialisePMEM");

   
}
void PMEM::reset()
{
    Serial.println("PMEM::reset()");
    lorastate ls;
    ls.loraID = 0xFE;
    ls.initFlag = 0x00;
    ls.GWID = 0x00;
    ls.GWIDinitFlag = 0x00;
    //EEPROM.write(addr,ls.loraID);
    //EEPROM.write(addr + sizeof(ls.loraID),ls.initFlag);
    EEPROM_writeAnything(0,ls);
}
void PMEM::displayPMEM()
{ 
    lorastate ls;
    EEPROM_readAnything(addr,ls);
    Serial.print("displayPMEM:");
    Serial.print(ls.loraID);
    Serial.print(",");
    Serial.println(ls.initFlag);
    Serial.print(ls.GWID);
    Serial.print(",");
    Serial.println(ls.GWIDinitFlag);
}
void PMEM::setLoraID(uint8_t loraID)
{
    Serial.print("PMEM::setLoraID() to:");
    Serial.println(loraID);
    lorastate ls;
    EEPROM_readAnything(addr,ls); // keep the gateway ID fields
    ls.loraID = loraID;
    ls.initFlag = 0x01;
    //EEPROM.write(addr,ls.loraID);
    //EEPROM.write(addr + sizeof(ls.loraID),ls.initFlag);
    EEPROM_writeAnything(0,ls);
}
uint8_t PMEM::getLoraID()
{
    Serial.println("PMEM::getLoraID()");
    lorastate ls;
    EEPROM_readAnything(addr,ls);
    return ls.loraID;

}
void PMEM::setGWDeviceID(uint8_t GWID)
{
    Serial.print("PMEM::setGWDeviceID() to:");
    Serial.println(GWID);
    lorastate ls;
    EEPROM_readAnything(addr,ls);
    ls.GWIDinitFlag = 0x01;
    // Assuming GWID is stored in loraID for simplicity
    ls.GWID = GWID;
    EEPROM_writeAnything(0,ls);
}

uint8_t PMEM::getGWDeviceID()
{
    Serial.println("PMEM::getGWDeviceID()");
    lorastate ls;
    EEPROM_readAnything(addr,ls);
    return ls.GWID;
}
bool PMEM::getInitState()
{
    Serial.println("PMEM::getInitState()");
    lorastate ls;
    EEPROM_readAnything(addr,ls);
    // Blank EEPROM reads 0xFF, so only 0x01 (written by setLoraID) counts as set
    return ls.initFlag == 0x01;
}
bool PMEM::getGWIDInitState()
{
    Serial.println("PMEM::getGWIDInitState()");
    lorastate ls;
    EEPROM_readAnything(addr,ls);
    return ls.GWIDinitFlag;
}
bool PMEM::isGWIDSet()
{
    // Stricter than getGWIDInitState(). Boards set up by older firmware never
    // saved a gateway ID and read 0xFF here, they must not reject every gateway.
    lorastate ls;
    EEPROM_readAnything(addr,ls);
    return ls.GWIDinitFlag == 0x01;
}
static uint16_t uidRecordCrc(const uidrecord &rec)
{
    const uint8_t *p = (const uint8_t *)&rec;
    uint16_t crc = 0xFFFF;
    for (uint8_t i = 0; i < offsetof(uidrecord, crc); i++)
    {
        crc = _crc16_update(crc, p[i]);
    }
    return crc;
}
bool PMEM::readUID(uint32_t &uid)
{
    uidrecord rec;
    EEPROM_readAnything(UID_EEPROM_ADDR,rec);
    if ((rec.magic != UID_EEPROM_MAGIC) || (rec.crc != uidRecordCrc(rec)))
    {
        return false;
    }
    uid = rec.uid;
    return true;
}
bool PMEM::writeUID(uint32_t uid)
{
    uidrecord rec;
    rec.magic = UID_EEPROM_MAGIC;
    rec.uid = uid;
    rec.crc = uidRecordCrc(rec);
    EEPROM_writeAnything(UID_EEPROM_ADDR,rec);

    uint32_t check;
    return readUID(check) && (check == uid);
}
