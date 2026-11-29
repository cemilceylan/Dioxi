#include "wifi_connection.h"

#include <Arduino.h>
#include <WiFi.h>

namespace {

const int RSSI_GREAT = -60;  // dBm
const int RSSI_OKAY  = -75;

void printSignalQuality(int rssi) {
  if (rssi > RSSI_GREAT) {
    Serial.println("My Signal Strength is Great :)");
  } else if (rssi > RSSI_OKAY) {
    Serial.println("My Signal Strength is Okay :p");
  } else {
    Serial.println("My Signal Strength is Weak :(");
  }
}

}  // namespace

void connectWiFi(const char* ssid, const char* password) {
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print("Wifi connecting to ");
    Serial.print(ssid);
    Serial.print(" with Status ");
    Serial.print(WiFi.status());
    Serial.println(" ...");
    delay(500);
  }

  Serial.print("Connected to Wifi ");
  Serial.println(ssid);
}

bool isWiFiConnected() {
  return WiFi.status() == WL_CONNECTED;
}

void printWiFiStatus() {
  Serial.print("Hi I Am ESP32 and my local IP is ");
  Serial.println(WiFi.localIP());
  printSignalQuality(WiFi.RSSI());
}
