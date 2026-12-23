// UID Class
#include "UID.h"

UID::UID()
{


}
void UID::initialise()
{
    Serial.println("UID::initialiseUID");

#if !defined(ARDUINO_AVR_MEGA2560)
    // These are the 1284P SPI pins. On the MEGA2560 SPI is on 50-52, set up by
    // SPI.begin(), and pins 5-7 may be in use by a shield so leave them alone.
    pinMode(DATAOUT, OUTPUT);
    pinMode(DATAIN, INPUT);
    pinMode(SPICLOCK,OUTPUT);
#endif
    pinMode(SLAVESELECT,OUTPUT); 
    digitalWrite(SLAVESELECT,HIGH); //disable device
    SPI.begin();
}
void UID::readUIDManufacturer()
{
    unsigned int addr;
    byte one;
    byte two;
    byte three;
    byte four;
    Serial.println("Read Manufacturer");
    digitalWrite(SLAVESELECT, LOW);

    /* transmit read id command - jedec does not require 3 dummy bytes */
    SPI.transfer(READ);
    delay(10);
  
    SPI.transfer(0xFA);
    delay(10);
    one = SPI.transfer(0x00);
    Serial.println(one,HEX);
    digitalWrite(SLAVESELECT, HIGH);

    delay(10);
 
    digitalWrite(SLAVESELECT, HIGH);
}
void UID::readDeviceCode()
{
    unsigned int addr;
    byte one;
    byte two;
    byte three;
    byte four;
    Serial.println("Read Device Code");
    digitalWrite(SLAVESELECT, LOW);

    /* transmit read id command - jedec does not require 3 dummy bytes */
    SPI.transfer(READ);
    delay(10);
    
    SPI.transfer(0xFB);
    delay(10);
    one = SPI.transfer(0x00);
    Serial.println(one,HEX);
    digitalWrite(SLAVESELECT, HIGH);

    delay(10);
    
    digitalWrite(SLAVESELECT, HIGH);
}
void UID::readStatusReg()
{
  byte resp;
  digitalWrite(SLAVESELECT, LOW);
  SPI.transfer(RDSR); // returns one byte
  delay(10);

  resp = SPI.transfer(0x00);
  Serial.println("Status Register");
  Serial.print("bit 0 - WIP\t");
  Serial.println(bitRead(resp, 0));
  Serial.print("bit 1 - WEL\t");
  Serial.println(bitRead(resp, 1));
  Serial.print("bit 2 - BP0\t");
  Serial.println(bitRead(resp, 2));
  Serial.print("bit 3 - BP1\t");
  Serial.println(bitRead(resp, 3));
  Serial.print("bit 4 -\t");
  Serial.println(bitRead(resp, 4));
  Serial.print("bit 5 -\t");
  Serial.println(bitRead(resp, 5));
  Serial.print("bit 6 -\t");
  Serial.println(bitRead(resp, 6));
  Serial.print("bit 7 -\t");
  Serial.println(bitRead(resp, 7));
  digitalWrite(SLAVESELECT, HIGH);
}

uint32_t UID::readID()
{
  unsigned int addr;
  unsigned int one;
  unsigned int two;
  unsigned int three;
  unsigned int four;
  unsigned int five;
  unsigned int six;
  uint8_t data[8];
  uint32_t result;

  Serial.println("Read Serial number memory map");
 
  digitalWrite(SLAVESELECT, LOW);

  SPI.transfer(READ);
  delay(10);  
  SPI.transfer(0xFA);
  delay(10);

  one = SPI.transfer(0x00);
  data[0] = one;
  //Serial.println(one,HEX);
  
  two = SPI.transfer(0x00);
  data[1] = two;
  //Serial.println(two,HEX);
  
  three = SPI.transfer(0x00);
  data[2] = three;
  //Serial.println(three,HEX);
  
  four = SPI.transfer(0x00);
  data[3] = four;
  //Serial.println(four,HEX);
  
  five = SPI.transfer(0x00);
  //Serial.println(five,HEX);
  data[4] = five;
  
  six = SPI.transfer(0x00);
  //Serial.println(six,HEX);
  data[5] = six;

  result = (uint32_t)data[2] << 24 |
           (uint32_t)data[3] << 16 |
           (uint32_t)data[4] << 8 |
           (uint32_t)data[5];

  Serial.println(result,HEX);
    
  digitalWrite(SLAVESELECT, HIGH);
  return result;

}

#if defined(ARDUINO_AVR_MEGA2560)
#include <avr/boot.h>
#include <avr/wdt.h>

static uint32_t hashByte(uint32_t hash, uint8_t value) // FNV-1a
{
  return (hash ^ value) * 16777619UL;
}

// Generate a random ID. The caller must store it, each call gives a new one.
//
// randomSeed(analogRead()) only has a few hundred possible seeds, so boards
// would soon clash. Instead this times the watchdog's RC oscillator against the
// crystal, the jitter between the two is random.
//
// The ID is limited to 16 bits because SET_SENSOR_LORAID carries a 16 bit
// deviceUID. A larger ID would never match, so the device could not be given
// a LoRa ID.
uint32_t UID::generateID()
{
  uint32_t hash = 2166136261UL;
  uint16_t id;

  Serial.flush();

  // Factory data (lot, wafer, position). Not documented for the 2560, so it is
  // only an extra input and is not relied on.
  for (uint8_t addr = 0x0E; addr <= 0x17; addr++)
  {
    noInterrupts();
    uint8_t value = boot_signature_byte_get(addr);
    interrupts();
    hash = hashByte(hash, value);
  }

  // Watchdog in interrupt only mode, 16ms. The flag is polled with interrupts
  // off, so no WDT interrupt handler is needed.
  noInterrupts();
  uint8_t savedWdt = WDTCSR & ~(_BV(WDIF) | _BV(WDCE));
  wdt_reset();
  MCUSR &= ~_BV(WDRF);
  WDTCSR = _BV(WDCE) | _BV(WDE);
  WDTCSR = _BV(WDIF) | _BV(WDIE);

  do
  {
    for (uint8_t i = 0; i < 64; i++)
    {
      uint16_t count = 0;
      while (!(WDTCSR & _BV(WDIF)))
      {
        count++;
      }
      WDTCSR = _BV(WDIF) | _BV(WDIE); // writing WDIF clears it
      hash = hashByte(hash, count & 0xFF);
      hash = hashByte(hash, count >> 8);
    }
    id = (uint16_t)(hash >> 16) ^ (uint16_t)hash;
  } while (id == 0x0000 || id == 0xFFFF || id == 55556); // 55556 is the test UID

  // Put the watchdog back how it was
  wdt_reset();
  WDTCSR = _BV(WDCE) | _BV(WDE);
  WDTCSR = savedWdt;
  interrupts();

  return id;
}
#endif
