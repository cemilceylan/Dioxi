#include "measurement_average.h"

void MeasurementAverage::add(const Measurement& m) {
  if (m.hasClimate) {
    temperatureSum_ += m.temperatureC;
    humiditySum_    += m.humidityPct;
    climateCount_++;
  }
  if (m.hasCo2) {
    co2Sum_ += m.co2Ppm;
    co2Count_++;
  }
}

Measurement MeasurementAverage::mean() const {
  Measurement m;
  if (climateCount_ > 0) {
    m.hasClimate   = true;
    m.temperatureC = temperatureSum_ / climateCount_;
    m.humidityPct  = humiditySum_ / climateCount_;
  }
  if (co2Count_ > 0) {
    m.hasCo2 = true;
    m.co2Ppm = (co2Sum_ + co2Count_ / 2) / co2Count_;  // rounded, not cut off
  }
  return m;
}

void MeasurementAverage::reset() {
  *this = MeasurementAverage();
}
