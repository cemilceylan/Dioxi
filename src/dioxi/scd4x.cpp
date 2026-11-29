#include "scd4x.h"

#include "crc8.h"

namespace {

// 16-bit commands from the Sensirion SCD4x datasheet
const uint16_t CMD_START_PERIODIC_MEASUREMENT = 0x21B1;
const uint16_t CMD_STOP_PERIODIC_MEASUREMENT  = 0x3F86;
const uint16_t CMD_READ_MEASUREMENT           = 0xEC05;
const uint16_t CMD_GET_DATA_READY_STATUS      = 0xE4B8;

const uint32_t POWER_UP_MS      = 1000;  // after power-on until the sensor is idle
const uint32_t STOP_DURATION_MS = 500;   // after stop until it accepts commands again
const uint32_t READ_DURATION_MS = 1;     // between command and reading the answer

const uint16_t DATA_READY_MASK = 0x07FF; // lowest 11 bits: 0 means no new value

const uint8_t BYTES_PER_WORD = 3;        // 2 data bytes + 1 CRC byte
const uint8_t MAX_WORDS      = 3;        // read_measurement: CO2, temperature, humidity

const float TWO_POW_16 = 65536.0f;

}  // namespace

Scd4x::Scd4x(TwoWire& wire, uint8_t address) : wire_(wire), address_(address) {}

bool Scd4x::begin() {
  while (millis() < POWER_UP_MS) {
    delay(10);
  }

  // After an ESP32 reset the sensor keeps its power and may still be measuring.
  // In that state it rejects "start", so stop first. If it was idle, this does no harm,
  // which is why the result is ignored.
  sendCommand(CMD_STOP_PERIODIC_MEASUREMENT);
  delay(STOP_DURATION_MS);

  return sendCommand(CMD_START_PERIODIC_MEASUREMENT);
}

bool Scd4x::isDataReady() {
  uint16_t status;
  if (!readWords(CMD_GET_DATA_READY_STATUS, &status, 1)) {
    return false;
  }
  return (status & DATA_READY_MASK) != 0;
}

bool Scd4x::read(uint16_t& co2Ppm, float& temperatureC, float& humidityPct) {
  uint16_t words[MAX_WORDS];
  if (!readWords(CMD_READ_MEASUREMENT, words, MAX_WORDS)) {
    return false;
  }
  co2Ppm       = words[0];                                // already in ppm
  temperatureC = -45.0f + 175.0f * words[1] / TWO_POW_16;
  humidityPct  = 100.0f * words[2] / TWO_POW_16;
  return true;
}

bool Scd4x::sendCommand(uint16_t command) {
  wire_.beginTransmission(address_);
  wire_.write((uint8_t)(command >> 8));    // high byte first
  wire_.write((uint8_t)(command & 0xFF));
  if (wire_.endTransmission() != 0) {
    lastError_ = "no ACK (check wiring)";
    return false;
  }
  return true;
}

// Sends a command, then reads `count` answer words.
// Each word arrives as [high byte, low byte, CRC] and is checked on its own.
bool Scd4x::readWords(uint16_t command, uint16_t* words, uint8_t count) {
  if (count > MAX_WORDS) {
    lastError_ = "too many words requested";
    return false;
  }
  if (!sendCommand(command)) {
    return false;
  }
  delay(READ_DURATION_MS);

  uint8_t length = count * BYTES_PER_WORD;
  if (wire_.requestFrom((int)address_, (int)length) != length) {
    lastError_ = "too few bytes received";
    return false;
  }

  for (uint8_t i = 0; i < count; i++) {
    uint8_t chunk[BYTES_PER_WORD];
    for (uint8_t b = 0; b < BYTES_PER_WORD; b++) {
      chunk[b] = wire_.read();
    }
    if (crc8(chunk, 2) != chunk[2]) {
      lastError_ = "CRC mismatch";
      return false;
    }
    words[i] = ((uint16_t)chunk[0] << 8) | chunk[1];
  }
  return true;
}
