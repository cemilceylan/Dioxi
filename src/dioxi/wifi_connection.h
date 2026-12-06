#pragma once

#include <stdint.h>

// Named wifi_connection.h (not wifi.h): macOS ignores upper/lower case in
// file names, so a wifi.h here could shadow the ESP32 core's WiFi.h.

// Tries to connect for at most timeoutMs. Returns true if connected,
// false if the time ran out (the caller tries again later).
bool connectWiFi(const char* ssid, const char* password, uint32_t timeoutMs);

bool isWiFiConnected();

// Prints local IP and signal strength.
void printWiFiStatus();
