#ifndef GET_DATA_H
#define GET_DATA_H

#include <ModbusMaster.h>
#include <PubSubClient.h>

extern PubSubClient mqttClient;

#define MAX485_DE 5
#define MAX485_RE_NEG 4
#define RX_PIN 16
#define TX_PIN 17

bool flag = 0;

void preTransmission()
{
  digitalWrite(MAX485_RE_NEG, HIGH);
  digitalWrite(MAX485_DE, HIGH);
}

void postTransmission()
{
  digitalWrite(MAX485_RE_NEG, LOW);
  digitalWrite(MAX485_DE, LOW);
}

void init_whole()
{
  Serial1.begin(9600, SERIAL_8N1, RX_PIN, TX_PIN);

  pinMode(MAX485_RE_NEG, OUTPUT);
  pinMode(MAX485_DE, OUTPUT);

  digitalWrite(MAX485_RE_NEG, LOW);
  digitalWrite(MAX485_DE, LOW);

  flag = 1;
}

//
// ================= ENERGY METER =================
//
class EnergyMeter
{
public:
  EnergyMeter(int id_)
  {
    id = id_;
    if (!flag) init_whole();

    node.begin(id, Serial1);
    node.preTransmission(preTransmission);
    node.postTransmission(postTransmission);
  }

  void load_data()
  {
    Serial.println("---- ENERGY METER ----");

    float v12 = modbus_read((40029 - 40001), 2, "VLL L12"); delay(300);
    // float v23 = modbus_read((40033 - 40001), 2, "VLL L23"); delay(300);
    // float v31 = modbus_read((40037 - 40001), 2, "VLL L31"); delay(300);

    // float iR = modbus_read((40045 - 40001), 2, "Current R"); delay(300);
    // float iY = modbus_read((40049 - 40001), 2, "Current Y"); delay(300);
    // float iB = modbus_read((40053 - 40001), 2, "Current B"); delay(300);

    float kwh = modbus_read((40001 - 40001), 2, "KWh"); delay(300);
    float pf  = modbus_read((40067 - 40001), 2, "PF"); delay(300);

    data = "";
    data += String(v12) + ",";
    //data += String(v23) + ",";
    // data += String(v31) + ",";
    // data += String(iR)  + ",";
    // data += String(iY)  + ",";
    // data += String(iB)  + ",";
    data += String(kwh) + ",";
    data += String(pf);

    Serial.println(data);
  }

  bool publish_data(const char* topic1)
  {
    return mqttClient.publish(topic1, data.c_str());
  }

private:
  ModbusMaster node;
  int id;
  String data = "";

  float modbus_read(int addr, int count, String name)
  {
    for(int i = 0; i < 3; i++)   // retry 3 times
    {
      uint8_t result = node.readHoldingRegisters(addr, count);

      if (result == node.ku8MBSuccess)
      {
        uint16_t low  = node.getResponseBuffer(0);
        uint16_t high = node.getResponseBuffer(1);

        uint32_t temp = ((uint32_t)high << 16) | low;
        float value = *((float*)&temp);

        Serial.print(name);
        Serial.print(": ");
        Serial.println(value);

        return value;
      }

      delay(20);
    }

    Serial.print(name);
    Serial.println(" -> Modbus Failed");
    return 0;
  }
};

//
// ================= HEATPUMP =================
//
class HeatPump
{
public:
  HeatPump(int id_)
  {
    id = id_;
    if (!flag) init_whole();

    node.begin(id, Serial1);
    node.preTransmission(preTransmission);
    node.postTransmission(postTransmission);
  }

  void load_data()
  {
    Serial.println("---- HEATPUMP ----");

    float onOff          = modbus_read(0x0000);
    float mode           = modbus_read(0x0002);
    float ecoMode        = modbus_read(0x0005);
    float pumpMode       = modbus_read(0x0006);
    float celsiusSelect  = modbus_read(0x0008,1);
    float defrostCycle   = modbus_read(0x0009,1);
    float defrostMax     = modbus_read(0x000A,1);
    float eevManualStep  = modbus_read(0x000E,1);
    float tempHysteresis = modbus_read(0x002E,1);
    float tempHeatSet    = modbus_read(0x002F,1);
    float tempCoolSet    = modbus_read(0x0030,1);
    float backWaterSet   = modbus_read(0x0032,1);
    float coilDefRun     = modbus_read(0x0036,1);
    float coilDefQuit    = modbus_read(0x0037,1);

    float waterTankTemp  = modbus_read(0x801F);//A0 WATER TANK
    float ambientTemp    = modbus_read(0x8020);   //A4 AMBIENT
    float coil1Temp      = modbus_read(0x8021);   // A1 EVAPORATER 1
    float coil2Temp      = modbus_read(0x8022);    
    float discharge1Temp  = modbus_read(0x8023,1);   //A3 DISCHARGE 1
    float discharge2Temp  = modbus_read(0x8024,1);
    float returnAir1Temp  = modbus_read(0x8025,1);
    float returnAir2Temp  = modbus_read(0x8026,1);
    float outletWaterTemp = modbus_read(0x8027,1);  //A5 OUTLET
    float backWaterTemp   = modbus_read(0x8028,1);

    float comp_current    = modbus_read(0x0033,1);

    float comp_temp       = modbus_read(0x5FE55,1);
    float ambient_temp2   = modbus_read(0x5FE60,1);
    float comp_discharge  = modbus_read(0x5FE63,1);
    float coil_temp2      = modbus_read(0x5FE61,1);
    float suction_temp    = modbus_read(0x5FE65,1);  //A2 SUCTION
    float hex_temp        = modbus_read(0x5FE67,1);
    float eev1_new        = modbus_read(0x5FE57,1);
    float tank_temp2      = modbus_read(0x5FE5F,1);

    float comp1Current    = modbus_read(0x8015,1);
    float comp2Current    = modbus_read(0x8016,1);
    float eev1Steps       = modbus_read(0x8018,1);  //A9 EEV1
    float eev2Steps       = modbus_read(0x8019,1);

    float status1         = modbus_read(0x800D,1);
    float status2         = modbus_read(0x800E,1);
    float status3         = modbus_read(0x800F,1);
    float output1         = modbus_read(0x800B,1);
    float output2         = modbus_read(0x800C,1);

    float errorCode       = modbus_read(0x8000,1);
    float faultHistory1   = modbus_read(0x8001,1);

    data1 = "";
    data1 += String(onOff) + ",";
    data1 += String(mode) + ",";
    data1 += String(ecoMode) + ",";
    data1 += String(pumpMode) + ",";
    data1 += String(celsiusSelect) + ",";
    data1 += String(defrostCycle) + ",";
    data1 += String(defrostMax) + ",";
    data1 += String(eevManualStep) + ",";
    data1 += String(tempHysteresis) + ",";
    data1 += String(tempHeatSet) + ",";
    data1 += String(tempCoolSet) + ",";
    data1 += String(backWaterSet) + ",";
    data1 += String(coilDefRun) + ",";
    data1 += String(coilDefQuit) + ",";
    data1 += String(waterTankTemp) + ",";
    data1 += String(ambientTemp) + ",";
    data1 += String(coil1Temp) + ",";
    data1 += String(coil2Temp) + ",";
    data1 += String(discharge1Temp) + ",";
    data1 += String(discharge2Temp) + ",";
    data1 += String(returnAir1Temp) + ",";
    data1 += String(returnAir2Temp) + ",";
    data1 += String(outletWaterTemp) + ",";
    data1 += String(backWaterTemp) + ",";
    data1 += String(comp_current) + ",";
    data1 += String(comp_temp) + ",";
    data1 += String(ambient_temp2) + ",";
    data1 += String(comp_discharge) + ",";
    data1 += String(coil_temp2) + ",";
    data1 += String(suction_temp) + ",";
    data1 += String(hex_temp) + ",";
    data1 += String(eev1_new) + ",";
    data1 += String(tank_temp2) + ",";
    data1 += String(comp1Current) + ",";
    data1 += String(comp2Current) + ",";
    data1 += String(eev1Steps) + ",";
    data1 += String(eev2Steps) + ",";
    data1 += String(status1) + ",";
    data1 += String(status2) + ",";
    data1 += String(status3) + ",";
    data1 += String(output1) + ",";
    data1 += String(output2) + ",";
    data1 += String(errorCode) + ",";
    data1 += String(faultHistory1);

    Serial.println(data1);
  }

  bool publish_data(const char* topic2)
  {
    if (!mqttClient.connected())
    {
      Serial.println("MQTT Not Connected! Reconnecting...");
      mqttClient.connect("ESP32_Client");
      delay(200);
    }

    bool status = mqttClient.publish(topic2, data1.c_str());

    Serial.print("HeatPump Publish Status: ");
    Serial.println(status);

    Serial.print("Payload Size: ");
    Serial.println(data1.length());

    return status;
  }
  bool write_onoff(uint16_t value)
{
  for(int i = 0; i < 3; i++)
  {
    uint8_t result = node.writeSingleRegister(0x0000, value);

    if(result == node.ku8MBSuccess)
    {
      Serial.print("HeatPump ON/OFF Write Success: ");
      Serial.println(value);
      return true;
    }

    delay(50);
  }

  Serial.println("HeatPump ON/OFF Write Failed");
  return false;
}
private:
  ModbusMaster node;
  int id;
  String data1 = "";

  float modbus_read(int addr)
  {
    for(int i = 0; i < 3; i++)
    {
      delay(5);
      uint8_t result = node.readHoldingRegisters(addr, 1);

      if(result == node.ku8MBSuccess)
        return node.getResponseBuffer(0);

      delay(20);
    }

    Serial.print("Modbus Fail Addr: ");
    Serial.println(addr);
    return 0;
  }

  float modbus_read(int addr, int sm)
  {
    return modbus_read(addr);
  }
};

#endif