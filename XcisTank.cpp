// Xcis Flow Meter
#include "XcisTank.h"

SoftwareSerial usonic_tank(SERIAL_RX, SERIAL_TX); //SDA,SCL-  RX, TX

XcisTank::XcisTank()
{
    delayStart = 0;   // start delay
    delayRunning = 0; // not finished yet
}
void XcisTank::initialise()
{
    Serial.println("XcisTank::initialise new2");
    delayStart = millis();   // start delay
    delayRunning = true; // not finished yet
  
    usonic_tank.begin(9600);
}
void XcisTank::execute()
{
    
    if (delayRunning && ((millis() - delayStart) >= 100))// 100 ms  
    {
        delayStart +=100; // 100 ms
        // Send hunting message - looking for a gateway
        readDataStream();
    }
}
void XcisTank::execute(int mode)
{
    if (delayRunning && ((millis() - delayStart) >= 10000))// 10 secs 
    {
        delayStart +=10000; // 10 secs
        // Send hunting message - looking for a gateway
        Serial.println("Sending hunting message");
    }
}
void XcisTank::processMessage(uint8_t *data , uint8_t *responseData, int8_t snr, int16_t rssi, uint8_t hops, uint8_t loraID)
{
    uint8_t recvPayload[28];


    Serial.print("XcisTank::processMessage:");
    
    xcisMessage.dumpHex(data,XCIS_RH_MESH_MAX_MESSAGE_LEN);
    xcisMessage.processMessage(data);
    Serial.print(" LocationID:");
    Serial.print(xcisMessage.getLocationID(),HEX);
    Serial.print("My LoraID:");
    Serial.print(loraID,HEX);
    Serial.print(" DeviceType:");
    Serial.print(xcisMessage.getDeviceType(),HEX);
    Serial.print(" Command:");
    Serial.print(xcisMessage.getCommand(),HEX);
    xcisMessage.getPayload(recvPayload);
    Serial.print(" Payload:");
    xcisMessage.dumpHex(recvPayload,28);
    if (xcisMessage.getCommand() == SENSOR_DATA_REQUEST)
    { 
      Serial.println("Received:SENSOR_DATA_REQUEST");
    
      Serial.print("Voltage value:");
      uint16_t battery = getVoltageBytes();
      Serial.println(battery,HEX);
      Serial.print("Distance value:");
      Serial.println(distance,HEX);

      xcisMessage.createDistancePayload(SENSOR_DATA_RESPONSE, battery,distance);  
      //xcisMessage.createMessage(responseData,xcisMessage.getLocationID(), TANK, SENSOR_DATA_RESPONSE);
      xcisMessage.createMessage(responseData,loraID, TANK, SENSOR_DATA_RESPONSE,snr,rssi,hops);
  
      Serial.print("Response:");
      xcisMessage.dumpHex(responseData,XCIS_RH_MESH_MAX_MESSAGE_LEN);
    }
    if (xcisMessage.getCommand() == SET_SENSOR_LORAID)
    {
      Serial.println("XcisTank::processMessage:SET_SENSOR_LORAID");
      sensor_update_loraID_request update;
      uint32_t myUid;
      xcisMessage.processUpdatePayload(update);
      Serial.println(update.gatewayID,HEX);
      Serial.println(update.newLoraID,HEX);
      Serial.println(update.deviceUID,HEX);
      myUid =  Device::Instance()->getUID();
      Serial.println(myUid,HEX);
      if (myUid == update.deviceUID)
      {
        Serial.println("UID Match");
        Device::Instance()->setLoraID(update.newLoraID);
        Device::Instance()->setGWDeviceID(update.gatewayID);
        // Need to restart the sensor to reset the radio
        Device::Instance()->initialise(board);
      }
      else
      {
        return;
      }
    }
}

void XcisTank::readDataStream()
{
  unsigned char data[4]={};
  unsigned char incomingByte = 0;
  int byteCount = 0;
  bool foundPacket = false;
  usonic_tank.flush(); // Clear any previous data in the buffer

  while (usonic_tank.available() > 0) 
  {
    // read the incoming byte:
    incomingByte = usonic_tank.read();
    if (incomingByte == 0xFF)
    {
      //Serial.println("Found start");
      data[0] = incomingByte;
      byteCount++;
      while (usonic_tank.available() > 0) {
        data[byteCount] = usonic_tank.read();
        byteCount++;
        if (byteCount > 3)
        {
          foundPacket = true;
          break;
        }
      }
    }
    if (foundPacket)
        break;
  }
  usonic_tank.flush();

  if(data[0]==0xff)
  {
    int sum;
    sum=(data[0]+data[1]+data[2])&0x00FF;
    if(sum==data[3])
    {
        distance=(data[1]<<8)+data[2];
    }
    else 
    {
      //Serial.println(F("ERROR"));
    }
  }
 

}