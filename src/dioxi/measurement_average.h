#pragma once

#include <stdint.h>

#include "measurement.h"

// Collects measurements and returns their mean, e.g. one value per minute for the upload.
// Climate and CO2 are counted separately because a sensor can fail on its own.
class MeasurementAverage {
 public:
  void add(const Measurement& m);
  bool isEmpty() const { return climateCount_ == 0 && co2Count_ == 0; }
  Measurement mean() const;
  void reset();

 private:
  float    temperatureSum_ = 0.0f;
  float    humiditySum_    = 0.0f;
  uint32_t co2Sum_         = 0;
  uint16_t climateCount_   = 0;
  uint16_t co2Count_       = 0;
};
