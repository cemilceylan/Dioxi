#pragma once

#include <stdint.h>

// One set of readings, taken together in loop().
// The has... flags say which part is valid; a sensor can fail on its own.
struct Measurement {
  bool  hasClimate   = false;  // from AHT20
  float temperatureC = 0.0f;
  float humidityPct  = 0.0f;

  bool     hasCo2 = false;     // from SCD4x
  uint16_t co2Ppm = 0;
};
