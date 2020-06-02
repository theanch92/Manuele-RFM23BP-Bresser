#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <SPI.h>
#include <RH_RF22.h>

#define NOME_ESP "Manuele_Bresser"
#define MQTT_PUBLISH "Manuele/Bresser/Valori"

const char *hostname = "Manuele_Bresser";
const char *ssid = "Vodafone-42180441";
const char *password = "";
const char *mqtt_server = "theanch.com";

RH_RF22 rf22(D8, D1);
WiFiClient espClient;
PubSubClient client(espClient);

unsigned long loopMillis = 0;
unsigned long datiMillis = 0;
unsigned long currentMillis;
String Modalita = "Auto";

void setup_wifi()
{
  delay(10);
  WiFi.hostname(hostname);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  while (WiFi.waitForConnectResult() != WL_CONNECTED)
  {
    ESP.reset();
  }
  delay(10);
}

void reconnect()
{
  while (!client.connected())
  {
    String clientId = NOME_ESP;
    if (client.connect(clientId.c_str()))
    {
      //client.publish(MQTT_PUBLISH, NOME_ESP);
      //client.subscribe(MQTT_SUBSCRIBE);
    }
    else
    {
      delay(5000);
    }
  }
}

void setup()
{
  setup_wifi();
  client.setServer(mqtt_server, 1883);
  if (!rf22.init())
  {
    //Init Failed
  }
}

void loop()
{
  if (!client.connected())
  {
    reconnect();
  }
  client.loop();

  if (rf22.available())
  {
    uint8_t msg[26];
    uint8_t len = sizeof(msg);
    if (rf22.recv(msg, &len))
    {
      for (unsigned col = 0; col < sizeof(msg) / 2; ++col)
      {
        if ((msg[col] ^ msg[col + 13]) != 0xff)
        {
          Serial.println("Messaggio errato");
        }
      }
      int temp_raw = (msg[20] & 0x0f) + ((msg[20] & 0xf0) >> 4) * 10 + (msg[21] & 0x0f) * 100;
      if (msg[25] & 0x0f)
        temp_raw = -temp_raw;
      float temperature = temp_raw * 0.1f;
      int humidity = (msg[22] & 0x0f) + ((msg[22] & 0xf0) >> 4) * 10;
      float wind_direction_deg = ((msg[17] & 0xf0) >> 4) * 22.5f;
      //int gust_raw = (msg[16] & 0x0f) + ((msg[16] & 0xf0) >> 4) * 10 + (msg[15] & 0x0f) * 100; old
      int gust_raw = ((msg[17] & 0x0f) << 8) + msg[16]; //fix merbanan/rtl_433#1315
      float wind_gust = gust_raw * 0.1f;
      //int wind_raw = (msg[18] & 0x0f) + ((msg[18] & 0xf0) >> 4) * 10 + (msg[17] & 0x0f) * 100; old
      int wind_raw = (msg[18] & 0x0f) + ((msg[18] & 0xf0) >> 4) * 10 + (msg[19] & 0x0f) * 100; 
      float wind_avg = wind_raw * 0.1f;
      int rain_raw = (msg[23] & 0x0f) + ((msg[23] & 0xf0) >> 4) * 10 + (msg[24] & 0x0f) * 100;
      float rain = rain_raw * 0.1f;

      DynamicJsonDocument doc(512);
      doc["Dispositivo"] = NOME_ESP;
      doc["Indirizzo IP"] = WiFi.localIP().toString();
      doc["Segnale"] = WiFi.RSSI();
      doc["Temperatura"] = temperature;
      doc["Umidita"] = humidity;
      doc["Pioggia"] = rain;
      doc["Veloc"] = wind_avg;
      doc["Raffiche"] = wind_gust;
      doc["Direzione"] = wind_direction_deg;

      char buffer[512];
      size_t n = serializeJson(doc, buffer);
      client.publish(MQTT_PUBLISH, buffer, n);
    }
    else
    {
      //Failed
    }
  }
}
