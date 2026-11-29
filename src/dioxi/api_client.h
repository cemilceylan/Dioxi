#pragma once

#include "measurement.h"

// Call once in setup(). The strings must stay valid, e.g. constants from secrets.h.
// baseUrl without path, e.g. "http://192.168.0.87:8080".
void configureApiClient(const char* baseUrl, const char* deviceId, const char* deviceKey);

// Sends one measurement as JSON. Only complete measurements (climate + CO2) are sent.
// Returns true on HTTP 201. Blocks for at most a few seconds if the service is unreachable.
bool sendMeasurement(const Measurement& m);

// Description of the last failure, for Serial output.
const char* apiClientLastError();
