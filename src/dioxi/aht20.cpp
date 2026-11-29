#include "aht20.h"

#include "crc8.h"

namespace {

const uint8_t CMD_INIT[]    = {0xBE, 0x08, 0x00};  // load calibration
const uint8_t CMD_MEASURE[] = {0xAC, 0x33, 0x00};  // start one measurement

const uint8_t STATUS_BUSY       = 0x80;  // bit 7: measurement still running
const uint8_t STATUS_CALIBRATED = 0x08;  // bit 3: calibration loaded

const uint8_t  READ_LENGTH        = 7;   // status + 5 data bytes + CRC
const uint32_t POWER_UP_MS        = 40;
const uint32_t INIT_DURATION_MS   = 10;
const uint32_t MEASURE_DURATION_MS = 80;

const float TWO_POW_20 = 1048576.0f;

}  // namespace

Aht20::Aht20(TwoWire& wire, uint8_t address) : wire_(wire), address_(address) {}

bool Aht20::begin() {
  while (millis() < POWER_UP_MS) {
    delay(1);
  }

  uint8_t status;
  if (!readBytes(&status, 1)) {
    return false;
  }

  if (!(status & STATUS_CALIBRATED)) {
    if (!sendCommand(CMD_INIT, sizeof(CMD_INIT))) {
      return false;
    }
    delay(INIT_DURATION_MS);
  }
  return true;
}

bool Aht20::read(float& temperatureC, float& humidityPct) {
  if (!sendCommand(CMD_MEASURE, sizeof(CMD_MEASURE))) {
    return false;
  }
  delay(MEASURE_DURATION_MS);

  uint8_t data[READ_LENGTH];
  if (!readBytes(data, READ_LENGTH)) {
    return false;
  }
  if (data[0] & STATUS_BUSY) {
    lastError_ = "still busy after 80 ms";
    return false;
  }
  if (crc8(data, 6) != data[6]) {
    lastError_ = "CRC mismatch";
    return false;
  }

  // Humidity: data[1] | data[2] | upper half of data[3]   (20 bit)
  // Temperature: lower half of data[3] | data[4] | data[5] (20 bit)
  uint32_t rawHumidity = ((uint32_t)data[1] << 12)
                       | ((uint32_t)data[2] << 4)
                       | (data[3] >> 4);
  uint32_t rawTemperature = ((uint32_t)(data[3] & 0x0F) << 16)
                          | ((uint32_t)data[4] << 8)
                          | data[5];

  humidityPct  = rawHumidity * 100.0f / TWO_POW_20;
  temperatureC = rawTemperature * 200.0f / TWO_POW_20 - 50.0f;
  return true;
}

bool Aht20::sendCommand(const uint8_t* command, size_t length) {
  wire_.beginTransmission(address_);
  wire_.write(command, length);
  if (wire_.endTransmission() != 0) {
    lastError_ = "no ACK (check wiring)";
    return false;
  }
  return true;
}

bool Aht20::readBytes(uint8_t* buffer, uint8_t length) {
  if (wire_.requestFrom((int)address_, (int)length) != length) {
    lastError_ = "too few bytes received";
    return false;
  }
  for (uint8_t i = 0; i < length; i++) {
    buffer[i] = wire_.read();
  }
  return true;
}
