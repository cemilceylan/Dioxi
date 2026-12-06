#include "api_client.h"

#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFiClient.h>
#include <WiFiClientSecure.h>

namespace {

const char* const API_PATH      = "/api/v1/devices/";
const char* const READINGS_PATH = "/readings";

const uint32_t TIMEOUT_MS   = 15000;  // connect and read. keeps loop() from hanging
const int      HTTP_CREATED = 201;

const char* baseUrl_   = "";
const char* deviceId_  = "";
const char* deviceKey_ = "";
String lastError_;

String readingsUrl() {
  String url = baseUrl_;
  if (url.endsWith("/")) {
    url.remove(url.length() - 1);
  }
  url += API_PATH;
  url += deviceId_;
  url += READINGS_PATH;
  return url;
}

}  // namespace

void configureApiClient(const char* baseUrl, const char* deviceId, const char* deviceKey) {
  baseUrl_   = baseUrl;
  deviceId_  = deviceId;
  deviceKey_ = deviceKey;
}

bool sendMeasurement(const Measurement& m) {
  if (!m.hasClimate || !m.hasCo2) {
    lastError_ = "incomplete measurement, not sent";
    return false;
  }

  // measuredAt is left out on purpose: the ESP has no clock, the service sets the time.
  char body[96];
  snprintf(body, sizeof(body), "{\"co2Ppm\":%u,\"temperatureC\":%.2f,\"humidityPct\":%.1f}",
           (unsigned)m.co2Ppm, m.temperatureC, m.humidityPct);

  String url = readingsUrl();
  bool https = url.startsWith("https://");

  WiFiClient plainClient;
  WiFiClientSecure secureClient;
  if (https) {
    secureClient.setInsecure();  // TODO: skips certificate check, fine for testing only
  }
  WiFiClient& client = https ? secureClient : plainClient;

  HTTPClient http;
  http.setConnectTimeout(TIMEOUT_MS);
  http.setTimeout(TIMEOUT_MS);
  if (!http.begin(client, url)) {
    lastError_ = "invalid URL: " + url;
    return false;
  }
  http.addHeader("Content-Type", "application/json");
  if (deviceKey_[0] != '\0') {
    http.addHeader("X-Device-Key", deviceKey_);
  }

  int status = http.POST(body);
  bool sent = status == HTTP_CREATED;
  if (status < 0) {
    // negative = no HTTP answer
    lastError_ = "no connection to " + url + " (" + HTTPClient::errorToString(status) + ")";
  } else if (!sent) {
    // the service answered with an error
    lastError_ = "HTTP " + String(status) + ": " + http.getString();
  }
  http.end();
  return sent;
}

const char* apiClientLastError() {
  return lastError_.c_str();
}
