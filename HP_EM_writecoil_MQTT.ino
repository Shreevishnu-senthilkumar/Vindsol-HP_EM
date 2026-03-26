// #define MQTT_MAX_PACKET_SIZE 512
// #include <WiFi.h>
// #include <PubSubClient.h>
// #include "Get_data.h"


// // ---------- WIFI ----------
// const char* ssid = "HEAT-PUMP";
//  const char* password = "55005500";

// // ---------- MQTT ----------
// const char* mqtt_server = "broker.hivemq.com";   // your broker IP
// const char* topic1="ID_1/Emeter/data";
// const char* topic2="ID_1/Heatpump/data";

// WiFiClient espClient;
// PubSubClient mqttClient(espClient);

// // ---------- DEVICE IDs ----------
// #define ENERGY_METER_ID  2
// #define HEATPUMP_ID      1

// EnergyMeter meter(ENERGY_METER_ID);
// HeatPump heatpump(HEATPUMP_ID);

// void setup_wifi()
// {
//   WiFi.begin(ssid, password);
//   while (WiFi.status() != WL_CONNECTED)
//   {
//     delay(500);
//     Serial.print(".");
//   }
//   Serial.println("\nWiFi Connected");
// }

// void reconnect()
// {
//   while (!mqttClient.connected())
//   {
//     if (mqttClient.connect("ESP32_Client"))
//       Serial.println("MQTT Connected");
//     else
//       delay(2000);
//   }
// }

// void setup()
// {
//   Serial.begin(9600);
//   setup_wifi();
//   mqttClient.setServer(mqtt_server, 1883);
//   mqttClient.setBufferSize(512);
//   mqttClient.setKeepAlive(60);  
//   //mqttClient.setBufferSize(4096); 
//   Serial.println("System Started");
// }

// void loop()
// {
//   if (!mqttClient.connected())
//     reconnect();

//   mqttClient.loop();

//   meter.load_data();
//   mqttClient.loop();
//   meter.publish_data(topic1);
//   delay(200);
//   heatpump.load_data();
//   mqttClient.loop();
//   heatpump.publish_data(topic2);

//   delay(2000);
// }
#define MQTT_MAX_PACKET_SIZE 512
#include <WiFi.h>
#include <PubSubClient.h>
#include "Get_data.h"

// ---------- WIFI ----------
const char* ssid = "HEAT-PUMP";
const char* password = "55005500";

// ---------- MQTT ----------
const char* mqtt_server = "broker.hivemq.com";
const char* topic1 = "vinbit/BIT/d01/em/em1/data";      //Energy Meter Data
const char* topic2 = "vinbit/BIT/d01/hp/hp1/data";      //HeatPump Data
const char* topic3 = "vinbit/BIT/d01/hp/hp1/control";  //ON/OFF

WiFiClient espClient;
PubSubClient mqttClient(espClient);
// ---------- DEVICE IDs ----------
#define ENERGY_METER_ID  2
#define HEATPUMP_ID      1

EnergyMeter meter(ENERGY_METER_ID);
HeatPump heatpump(HEATPUMP_ID);


// ---------- WIFI SETUP ----------
void setup_wifi()
{
  IPAddress local_IP(10,10,64,45);   // Static IP for ESP32
  IPAddress gateway(10,10,64,1);     // Router IP
  IPAddress subnet(255,255,248,0);    // Subnet mask
  IPAddress primaryDNS(172,16,16,16);
  IPAddress secondaryDNS(172,16,16,17);

  if(!WiFi.config(local_IP, gateway, subnet, primaryDNS, secondaryDNS))
  {
    Serial.println("STA Failed to configure");
  }

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected");
  Serial.print("ESP32 IP Address: ");
  Serial.println(WiFi.localIP());
}


// ---------- MQTT RECONNECT ----------
void reconnect()
{
  while (!mqttClient.connected())
  {
    if (mqttClient.connect("ESP32_Client"))
    {
      Serial.println("MQTT Connected");
        mqttClient.subscribe(topic3); 
        Serial.println("Subscribed to HeatPump Control");
    }
    else
    {
      delay(2000);
    }
  }
}

void get_user_input()
{
if (Serial.available())
{
int value = Serial.parseInt();


if (value == 0 || value == 1)
{
  Serial.print("Writing value: ");
  Serial.println(value);

  heatpump.write_onoff(value);
}
else
{
  Serial.println("Enter a valid input : 0 or 1");
}

while (Serial.available()) Serial.read();   // clear buffer


}
}

void callback(char* topic, byte* payload, unsigned int length)
{
String msg = "";

for (int i = 0; i < length; i++)
msg += (char)payload[i];

Serial.print("MQTT Command Received: ");
Serial.println(msg);

if (msg == "1")
{
Serial.println("Turning HeatPump ON");
heatpump.write_onoff(1);
}
else if (msg == "0")
{
Serial.println("Turning HeatPump OFF");
heatpump.write_onoff(0);
}
else
{
Serial.println("Invalid command. Use 1 or 0.");
}
}


// ---------- SETUP ----------
void setup()
{
  Serial.begin(9600);

  setup_wifi();

  mqttClient.setServer(mqtt_server, 1883);
  mqttClient.setCallback(callback);
  mqttClient.setBufferSize(512);
  mqttClient.setKeepAlive(60);

  Serial.println("System Started");
  Serial.println("Enter a valid input : 0 or 1");
}


// ---------- MAIN LOOP ----------
void loop()
{
  get_user_input();
  if (!mqttClient.connected())
    reconnect();

  mqttClient.loop();

  meter.load_data();
  mqttClient.loop();
  meter.publish_data(topic1);

  delay(200);

  heatpump.load_data();
  mqttClient.loop();
  heatpump.publish_data(topic2);

  delay(2000);
  // heatpump.write_onoff(1);   // turn ON
  // delay(10000);
  // heatpump.write_onoff(0);   // turn OFF
  // delay(20000);
}


// error 15 - tank temp is disconnected
//red wire error 255 
//error 27 outlet sensor fault
//error 16 - coil pipe sensor 1
//error 29 suction sensor 1 fault
//error 21 - ambient temp sensor fault
//error 05 - comp 1 high pressure 
//error 06 - 
//error 09 - not coming , display , comm error 