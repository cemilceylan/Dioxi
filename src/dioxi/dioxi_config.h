#pragma once

#include <stdint.h>

// Settings that are not secret. Credentials live in secrets.h.

const uint32_t SERIAL_BAUD = 115200;

// Both sensors share one I2C bus (AHT20 at 0x38, SCD4x at 0x62).
const int      I2C_SDA_PIN      = 21;
const int      I2C_SCL_PIN      = 22;
const uint32_t I2C_FREQUENCY_HZ = 100000;  // SCD4x allows max. 100 kHz

// The SCD4x has a new value every 5 s; loop() measures as soon as it is ready.
// Without a CO2 value (e.g. sensor not connected) loop() still
// measures temperature and humidity at least this often.
const uint32_t MAX_MEASUREMENT_INTERVAL_MS = 10000;

// How long loop() waits between two "is a CO2 value ready?" checks.
const uint32_t POLL_INTERVAL_MS = 600;

// This ESP's ID in the Dioxi service. It must match the device created there
// (POST /api/v1/devices). The service address and API key live in secrets.h.
const char* const DEVICE_ID = "6b0c73fdab690a27d5dc7cd6";

// Measurements are averaged and sent this often. Lower it (e.g. 10000) for testing.
const uint32_t UPLOAD_INTERVAL_MS = 10000;
