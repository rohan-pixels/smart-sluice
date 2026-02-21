#include <SPI.h>
#include <LoRa.h>

#define SS    10
#define RST   9
#define DIO0  2

#define TRIG  6
#define ECHO  7

int nodeId = 1;

unsigned long lastSend = 0;
unsigned long interval = 5000;

void setup() {
  Serial.begin(9600);

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);

  LoRa.setPins(SS, RST, DIO0);

  if (!LoRa.begin(433E6)) {
    Serial.println("LoRa failed!");
    while (1);
  }

  Serial.println("Nano Node Ready");
}

float readLevel() {

  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  long duration = pulseIn(ECHO, HIGH, 30000);  // timeout

  if (duration == 0) {
    Serial.println("No echo");
    return -1;
  }

  float distance = duration * 0.034 / 2;
  return distance;
}

void sendPacket(float level) {

  String packet = "FROM:" + String(nodeId) +
                  "|LEVEL:" + String(level, 2) +
                  "|GATE:CLOSED";

  Serial.println("Sending: " + packet);

  LoRa.beginPacket();
  LoRa.print(packet);
  LoRa.endPacket();
}

void loop() {

  if (millis() - lastSend > interval) {
    lastSend = millis();

    float level = readLevel();

    if (level >= 0) {
      sendPacket(level);
    }
  }
}
