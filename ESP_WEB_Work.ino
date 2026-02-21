#include <Arduino.h>
#include <WiFi.h>
#include <SPI.h>
#include <LoRa.h>
#include <FirebaseESP32.h>

#define WIFI_SSID "rohan"
#define WIFI_PASSWORD "vanakamda"

#define API_KEY "AIzaSyBBToRSf1El5qwKC6etBdPHpZDQWyVvGDY"
#define DATABASE_URL "eyantra-pi-default-rtdb.asia-southeast1.firebasedatabase.app"

#define SS    5
#define RST   14
#define DIO0  26

#define SCK   18
#define MISO  19
#define MOSI  23

FirebaseData fbdoWrite;
FirebaseData fbdoRead;
FirebaseConfig config;

float currentLevel = 0;
String gateStatus = "CLOSED";
int nodeId = 1;

unsigned long lastLiveUpload = 0;
unsigned long lastHistoryUpload = 0;
unsigned long lastCommandCheck = 0;

const unsigned long liveInterval = 5000;
const unsigned long historyInterval = 15000;
const unsigned long commandInterval = 10000;

void setup()
{
  Serial.begin(115200);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) delay(300);

  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  config.signer.test_mode = true;

  Firebase.begin(&config, nullptr);
  Firebase.reconnectNetwork(true);

  fbdoWrite.setBSSLBufferSize(4096, 1024);
  fbdoRead.setBSSLBufferSize(4096, 1024);

  SPI.begin(SCK, MISO, MOSI, SS);

  LoRa.setPins(SS, RST, DIO0);
  LoRa.begin(433E6);

  LoRa.setSpreadingFactor(7);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(5);

  Serial.println("Gateway Ready");
}

void loop()
{
  if (WiFi.status() != WL_CONNECTED)
  {
    WiFi.reconnect();
    return;
  }

  receiveFromNano();

  unsigned long now = millis();

  if (now - lastLiveUpload > liveInterval)
  {
    lastLiveUpload = now;
    uploadLiveData();
  }

  if (now - lastHistoryUpload > historyInterval)
  {
    lastHistoryUpload = now;
    uploadHistory();
  }

  if (now - lastCommandCheck > commandInterval)
  {
    lastCommandCheck = now;
    checkForCommand();
  }
}

void receiveFromNano()
{
  int packetSize = LoRa.parsePacket();
  if (!packetSize) return;

  String data = "";
  while (LoRa.available())
    data += (char)LoRa.read();

  if (!data.startsWith("FROM:")) return;

  int levelIndex = data.indexOf("|LEVEL:");
  int gateIndex = data.indexOf("|GATE:");

  nodeId = data.substring(5, levelIndex).toInt();
  currentLevel = data.substring(levelIndex + 7, gateIndex).toFloat();
  gateStatus = data.substring(gateIndex + 6);
}

void uploadLiveData()
{
  String base = "/plots/plot_1/nodes/" + String(nodeId);

  FirebaseJson json;
  json.set("nodeId", nodeId);
  json.set("waterLevel", currentLevel);
  json.set("gateStatus", gateStatus);
  json.set("timestamp", millis() / 1000);

  Firebase.setJSON(fbdoWrite, base + "/liveData", json);
}

void uploadHistory()
{
  String base = "/plots/plot_1/nodes/" + String(nodeId);
  String historyPath = base + "/history/" + String(millis() / 1000);

  FirebaseJson json;
  json.set("nodeId", nodeId);
  json.set("waterLevel", currentLevel);
  json.set("gateStatus", gateStatus);

  Firebase.setJSON(fbdoWrite, historyPath, json);
}

void checkForCommand()
{
  String base = "/plots/plot_1/nodes/" + String(nodeId) + "/settings";

  if (!Firebase.getInt(fbdoRead, base + "/commandId")) return;
  int commandId = fbdoRead.intData();

  if (!Firebase.getInt(fbdoRead, base + "/lastExecutedCommandId")) return;
  int lastExecuted = fbdoRead.intData();

  if (commandId <= lastExecuted) return;

  Firebase.getFloat(fbdoRead, base + "/targetLevel");
  float target = fbdoRead.floatData();

  LoRa.beginPacket();
  LoRa.print("TO:");
  LoRa.print(nodeId);
  LoRa.print("|CMD:");
  LoRa.print(commandId);
  LoRa.print("|TARGET:");
  LoRa.print(target);
  LoRa.print("|MODE:AUTO");
  LoRa.endPacket();

  Firebase.setInt(fbdoWrite, base + "/lastExecutedCommandId", commandId);
}
