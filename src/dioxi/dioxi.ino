// Dioxi: measures CO2, temperature and humidity and reports them.

//   dioxi_config.h       pins, intervals, device ID
//   secrets.h            WiFi, Firebase and service credentials
//   aht20.*              temperature + humidity sensor
//   scd4x.*              CO2 sensor
//   measurement_average.* mean over several measurements
//   api_client.*         sends measurements to the Dioxi service
//   wifi_connection.*    WiFi
//   firebase.*           Firebase login

#include <Wire.h>

#include "dioxi_config.h"
#include "secrets.h"

#include "aht20.h"
#include "api_client.h"
#include "measurement.h"
#include "measurement_average.h"
#include "scd4x.h"
#include "wifi_connection.h"

Aht20 climateSensor;
Scd4x co2Sensor;
MeasurementAverage uploadAverage;

uint32_t lastMeasurementMs = 0;
uint32_t lastUploadMs = 0;
uint32_t lastCo2Ms = 0;          // last time the SCD4x delivered a value
uint32_t lastWiFiAttemptMs = 0;
uint8_t failedUploads = 0;       // failed uploads in a row

void startSensors() {
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN, I2C_FREQUENCY_HZ);

  if (climateSensor.begin()) {
    Serial.println("AHT20 ready");
  } else {
    Serial.print("AHT20: ");
    Serial.println(climateSensor.lastError());
  }

  if (co2Sensor.begin()) {
    Serial.println("SCD4x ready");
  } else {
    Serial.print("SCD4x: ");
    Serial.println(co2Sensor.lastError());
  }
}

void connectOnline() {
  lastWiFiAttemptMs = millis();
  connectWiFi(ssid, pw, WIFI_CONNECT_TIMEOUT_MS);
}

// While the connection is lost, tries again every WIFI_RETRY_INTERVAL_MS.
// Each attempt blocks for at most WIFI_CONNECT_TIMEOUT_MS, so loop() keeps running.
void reconnectWiFiIfNeeded() {
  if (isWiFiConnected() || millis() - lastWiFiAttemptMs < WIFI_RETRY_INTERVAL_MS) {
    return;
  }
  Serial.println("WiFi lost, reconnecting...");
  connectOnline();
}

Measurement takeMeasurement(bool co2Ready) {
  Measurement m;

  m.hasClimate = climateSensor.read(m.temperatureC, m.humidityPct);
  if (!m.hasClimate) {
    Serial.print("AHT20: ");
    Serial.println(climateSensor.lastError());
    climateSensor.begin();  // reloads the calibration in case the sensor lost power
  }

  if (co2Ready) {
    // The SCD4x also reports temperature and humidity, but measured inside its
    // warm housing. The AHT20 values above are the better room values.
    float scdTemperatureC;
    float scdHumidityPct;
    m.hasCo2 = co2Sensor.read(m.co2Ppm, scdTemperatureC, scdHumidityPct);
    if (!m.hasCo2) {
      Serial.print("SCD4x: ");
      Serial.println(co2Sensor.lastError());
    }
  }

  return m;
}

void printMeasurement(const Measurement& m) {
  Serial.println("------------------");

  if (m.hasClimate) {
    Serial.print("Temperature: ");
    Serial.print(m.temperatureC, 2);
    Serial.print(" °C   Humidity: ");
    Serial.print(m.humidityPct, 1);
    Serial.println(" %");
  } else {
    Serial.println("Temperature / Humidity: --");
  }

  Serial.print("CO2: ");
  if (m.hasCo2) {
    Serial.print(m.co2Ppm);
    Serial.println(" ppm");
  } else {
    Serial.println("--");
  }
}

// After a brief power loss the SCD4x wakes up idle and delivers nothing.
// No value for CO2_TIMEOUT_MS -> start its periodic measurement again.
void restartCo2SensorIfSilent() {
  if (millis() - lastCo2Ms < CO2_TIMEOUT_MS) {
    return;
  }
  Serial.print("SCD4x: no value for ");
  Serial.print(CO2_TIMEOUT_MS / 1000);
  Serial.println(" s, restarting measurement");
  if (!co2Sensor.begin()) {
    Serial.print("SCD4x: ");
    Serial.println(co2Sensor.lastError());
  }
  lastCo2Ms = millis();  // give it another CO2_TIMEOUT_MS before the next attempt
}

// Measures as soon as the SCD4x has a new value (every 5 s),
// or after MAX_MEASUREMENT_INTERVAL_MS at the latest.
void measureIfDue() {
  bool co2Ready = co2Sensor.isDataReady();
  bool intervalOver = millis() - lastMeasurementMs >= MAX_MEASUREMENT_INTERVAL_MS;
  if (!co2Ready && !intervalOver) {
    return;
  }
  lastMeasurementMs = millis();

  Measurement m = takeMeasurement(co2Ready);
  if (m.hasCo2) {
    lastCo2Ms = millis();
  }
  printMeasurement(m);
  //printWiFiStatus();
  Serial.println("------------------");

  uploadAverage.add(m);
}

// Every UPLOAD_INTERVAL_MS: sends the mean of all measurements since the last upload.
// After MAX_FAILED_UPLOADS failures in a row the ESP restarts itself.
void uploadIfDue() {
  if (millis() - lastUploadMs < UPLOAD_INTERVAL_MS) {
    return;
  }
  lastUploadMs = millis();

  Measurement mean = uploadAverage.mean();
  uploadAverage.reset();  // start a new window even if sending fails

  if (sendMeasurement(mean)) {
    Serial.println("Upload: sent");
    failedUploads = 0;
    return;
  }

  failedUploads++;
  Serial.print("Upload failed (");
  Serial.print(failedUploads);
  Serial.print("/");
  Serial.print(MAX_FAILED_UPLOADS);
  Serial.print("): ");
  Serial.println(apiClientLastError());

  if (failedUploads >= MAX_FAILED_UPLOADS) {
    Serial.println("Too many failed uploads, restarting the ESP");
    Serial.flush();
    ESP.restart();
  }
}

void setup() {
  Serial.begin(SERIAL_BAUD);
  startSensors();
  connectOnline();
  configureApiClient(serviceLocation, DEVICE_ID, serviceApiKey);
  lastCo2Ms = millis();  // the first CO2 value comes about 5 s after begin()
}

void loop() {
  reconnectWiFiIfNeeded();
  restartCo2SensorIfSilent();
  measureIfDue();
  uploadIfDue();
  delay(POLL_INTERVAL_MS);
}
