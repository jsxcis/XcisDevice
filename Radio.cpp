// Lora Radio
#include "Radio.h"

Radio* Radio::m_pInstance = NULL;

RH_RF95 rf95(RFM95_CS, RFM95_INT);

//RHMesh manager(rf95, 4);

Radio::Radio()
{
    address = 0; // For EEPROM
    delayStart = 0;   // start delay
    delayRunning = 0; // not finished yet
    gwID = 0;
    gwIDSet = false;
    

}
Radio* Radio::Instance()
{
  if (!m_pInstance)
  {
      m_pInstance = new Radio;
  }
  return m_pInstance;
}
void Radio::sayHello()
{
    Serial.println("Radio::Hello");
}
void Radio::initialise(uint8_t loraID)
{
    Serial.print("Radio::initialise with loraID:");
    Serial.println(loraID);
    setLoraID(loraID);

    delayStart = millis();   // start delay
    delayRunning = true; // not finished yet

    pinMode(LORA,OUTPUT); 
    digitalWrite(LORA,0);//  LED off
    
    pinMode(RFM95_RST, OUTPUT); // LORA RESET
    digitalWrite(RFM95_RST, 1);
    // manual reset
    digitalWrite(RFM95_RST, 0);
    delay(10);
    digitalWrite(RFM95_RST, 1);
    delay(10);
    manager = new RHMesh(rf95, loraID);
    if (!manager->init())
    {
      Serial.println(F("Radio init failed"));
      digitalWrite(LORA,1);//  LED OFF
    }
    else
    {
      Serial.println("Radio initialised");
      rf95.setFrequency(915.0);
      digitalWrite(LORA,1);//  LED OFF
    }
}
// from is the mesh address of the original sender, also when the message was
// relayed. The first payload byte is not used, in data requests the gateway does
// not put its own ID there.
bool Radio::isFromMyGateway(uint8_t from)
{
  if (!gwIDSet || (from == gwID))
  {
    return true;
  }
  Serial.print(F("Ignoring message from gateway ID: "));
  Serial.print(from);
  Serial.print(F(" my GWID: "));
  Serial.println(gwID);
  return false;
}
void Radio::onReceive(Sensor *pSensor)
{
  uint8_t buf[32] = {0};
  uint8_t len = sizeof(buf);
  uint8_t from;
  uint8_t responseData[32];
  uint8_t hops;

  if (manager->recvfromAck(buf, &len, &from,NULL, NULL, NULL, &hops))
  {
    
    // Assume message is for me.
    digitalWrite(LORA,0); 
    Serial.print("onReceive()");
    Serial.print("From: ");
    Serial.println(from);
    //Serial.println((char*)buf);
    xcisMessage.dumpHex(buf,sizeof(buf));
    
    // Read these now, sending the reply can overwrite them.
    int16_t rssi = rf95.lastRssi();
    int8_t snr = rf95.lastSNR();
    //Serial.print("RSSI: ");
    //Serial.print(rssi);
    //Serial.print(" SNR: ");
    //Serial.println(snr);
    //Serial.print("Hops: ");
    //Serial.println(hops);

    xcisMessage.processMessage(buf);
    Serial.print("Radio::onReceive() Command:");
    Serial.println(xcisMessage.getCommand(),HEX);
    Serial.print("LocationID: ");
    Serial.println(xcisMessage.getLocationID());
    //if (xcisMessage.getCommand() == STATUS_REQUEST)
    if (xcisMessage.getCommand() == NEW_DEVICE_REQUEST)
    { 
      // This is a broadcast message to check for new devices
      Serial.println("Device Received:NEW_DEVICE_REQUEST");
      // Check if initialised
      // if not - return STATUS_NEW + UID + DEVICE_TYPE
      if (Device::Instance()->getLoraInitState() == false)
      {
        Serial.println("Device not initialised!! - sending device data");
        xcisMessage.createStatusPayload(STATUS_RESPONSE, Device::Instance()->getUID(),Device::Instance()->getDeviceType() );
        xcisMessage.createMessage(responseData,xcisMessage.getLocationID(), Device::Instance()->getDeviceType(), STATUS_RESPONSE,snr,rssi,hops);
        manager->sendtoWait(responseData, sizeof(responseData), from);
        Serial.print("Response:");
        xcisMessage.dumpHex(responseData,XCIS_RH_MESH_MAX_MESSAGE_LEN);
      }
      else
      {
        Serial.println("Device already initialised!! - ignoring new device request");
      }
    }
    else if (!isFromMyGateway(from))
    {
      // Another gateway's message - do not act on it or reply
    }
    else if (xcisMessage.getCommand() == SET_SENSOR_LORAID)
    {
      // This is a message update the loraID
      Serial.println("Device Received:SET_SENSOR_LORAID");
      pSensor->processMessage(buf,responseData, snr, rssi, hops,getLoraID());

    }
    else
    {
      Serial.print("Radio::onReceive() my LoraID: ");
      Serial.println(getLoraID());
      Serial.print(" my GWID: ");
      Serial.println(getGWID());

      pSensor->processMessage(buf,responseData, snr, rssi, hops,getLoraID());
      manager->sendtoWait(responseData, sizeof(responseData), from);
    }
    digitalWrite(LORA,1);
  }
  return;
}
void Radio::sendID(Sensor *pSensor)
{
  uint8_t buf[32] = {0};
  uint8_t len = sizeof(buf);
  uint8_t from;
  uint8_t responseData[32];
  uint8_t hops = 0;
  int16_t rssi = rf95.lastRssi();
  int8_t snr = rf95.lastSNR();
  Serial.print("RSSI: ");
  Serial.print(rssi);
  Serial.print(" SNR: ");
  Serial.println(snr);

  if (delayRunning && ((millis() - delayStart) >= 10000))// 10 secs 
  {
     digitalWrite(LORA,1);
      delayStart +=10000; // 10 secs
      // Send hunting message - looking for a gateway
      Serial.println("Device not initialised!! - sending hunting message data");
  
      xcisMessage.createStatusPayload(STATUS_RESPONSE, Device::Instance()->getUID(),Device::Instance()->getDeviceType() );
      xcisMessage.createMessage(responseData,xcisMessage.getLocationID(), Device::Instance()->getDeviceType(), STATUS_RESPONSE,snr,rssi, hops);
      manager->sendtoWait(responseData, sizeof(responseData), from);
      Serial.print("Response:");
      xcisMessage.dumpHex(responseData,XCIS_RH_MESH_MAX_MESSAGE_LEN);
  
  }
  digitalWrite(LORA,0);
  return;
}
void Radio::setLoraDefault()
{
     EEPROM.write(address, 1);
}
void Radio::setLoraInitialised()
{
  EEPROM.write(address, 2);
}
bool Radio::checkLoraInitialised()
{
  // read a byte from the current address of the EEPROM
  byte value  = 0;
  value = EEPROM.read(address);

  //Serial.print(address);
  //Serial.print("\t");
  //Serial.print(value, DEC);
  //Serial.println();

  if (value == 1)
  {
    return false;
  }
  else if (value == 2)
  {
    return true;
  }
}
int Radio::getChipID()
{
  // Code to get the Chip ID
  int chipID = 2222;

  return chipID;
}
String Radio::getChipID_string()
{
  String chipID = "2222";
  // Code to get the Chip ID
  return chipID;
}
