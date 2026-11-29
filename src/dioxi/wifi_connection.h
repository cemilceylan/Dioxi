#pragma once

// Named wifi_connection.h (not wifi.h): macOS ignores upper/lower case in
// file names, so a wifi.h here could shadow the ESP32 core's WiFi.h.

// Blocks until the ESP32 is connected.
void connectWiFi(const char* ssid, const char* password);

bool isWiFiConnected();

// Prints local IP and signal strength.
void printWiFiStatus();
