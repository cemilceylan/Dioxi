#pragma once

#include <Arduino.h>
#include <Wire.h>

// Driver for the Sensirion SCD40 / SCD41 CO2 sensor.
// Talks I2C, fixed address 0x62, max. 100 kHz. Call Wire.begin() before begin().
// Runs in periodic mode: the sensor measures on its own and has a new value every 5 s.
class Scd4x {
 public:
  explicit Scd4x(TwoWire& wire = Wire, uint8_t address = 0x62);

  // Waits for the sensor to power up, stops a measurement that may still be
  // running from before an ESP32 reset, then starts periodic measurement.
  // Blocks for about 0.5 to 1.5 s. The first value is ready about 5 s later.
  bool begin();

  // True if a new value is waiting. Cheap to call often.
  bool isDataReady();

  // Fetches the newest value. Call it only when isDataReady() is true,
  // otherwise the sensor refuses (NACK).
  // Temperature and humidity are measured inside the warm sensor housing,
  // so the AHT20 values are the better room values.
  bool read(uint16_t& co2Ppm, float& temperatureC, float& humidityPct);

  // Short description of the last error, for Serial output.
  const char* lastError() const { return lastError_; }

 private:
  bool sendCommand(uint16_t command);
  bool readWords(uint16_t command, uint16_t* words, uint8_t count);

  TwoWire& wire_;
  uint8_t address_;
  const char* lastError_ = "";
};
