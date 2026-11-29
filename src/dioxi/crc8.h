#pragma once

#include <stddef.h>
#include <stdint.h>

// CRC-8 as used by both sensors (AHT20 and SCD4x):
// polynomial x^8 + x^5 + x^4 + 1 (0x31), initial value 0xFF.
uint8_t crc8(const uint8_t* data, size_t length);
