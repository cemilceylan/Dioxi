#pragma once

#include <Arduino.h>
#include <Wire.h>

// Driver for the Aosong AHT20 / AHT30 temperature and humidity sensor.
// Talks I2C, fixed address 0x38. Call Wire.begin() before begin().
class Aht20 {
 public:
  explicit Aht20(TwoWire& wire = Wire, uint8_t address = 0x38);

  // Checks that the sensor answers and loads its calibration if needed.
  bool begin();

  // Triggers one measurement and waits for it (about 80 ms).
  // Returns false if the sensor does not answer, is busy or the CRC is wrong.
  // Do not call it more often than every 2 s, or the sensor heats itself up.
  bool read(float& temperatureC, float& humidityPct);

  // Short description of the last error, for Serial output.
  const char* lastError() const { return lastError_; }

 private:
  bool sendCommand(const uint8_t* command, size_t length);
  bool readBytes(uint8_t* buffer, uint8_t length);

  TwoWire& wire_;
  uint8_t address_;
  const char* lastError_ = "";
};
