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
#include "firebase.h"
#include "measurement.h"
#include "measurement_average.h"
#include "scd4x.h"
#include "wifi_connection.h"

Aht20 climateSensor;
Scd4x co2Sensor;
MeasurementAverage uploadAverage;

uint32_t lastMeasurementMs = 0;
uint32_t lastUploadMs = 0;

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
  connectWiFi(ssid, pw);
  //firebaseLogin(apiKey, eMail, pwd);
}

Measurement takeMeasurement(bool co2Ready) {
  Measurement m;

  m.hasClimate = climateSensor.read(m.temperatureC, m.humidityPct);
  if (!m.hasClimate) {
    Serial.print("AHT20: ");
    Serial.println(climateSensor.lastError());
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

// Sends the mean of all measurements since the last upload, every UPLOAD_INTERVAL_MS.
void uploadIfDue() {
  if (uploadAverage.isEmpty() || millis() - lastUploadMs < UPLOAD_INTERVAL_MS) {
    return;
  }
  lastUploadMs = millis();

  Measurement mean = uploadAverage.mean();
  uploadAverage.reset();  // start a new window even if sending fails

  if (sendMeasurement(mean)) {
    Serial.println("Upload: sent");
  } else {
    Serial.print("Upload: ");
    Serial.println(apiClientLastError());
  }
}

void setup() {
  Serial.begin(SERIAL_BAUD);
  startSensors();
  connectOnline();
  configureApiClient(serviceLocation, DEVICE_ID, serviceApiKey);
}

void loop() {
  if (!isWiFiConnected()) {
    Serial.println("WiFi Lost! Reconnecting...");
    connectOnline();
  }

  // Measure as soon as the SCD4x has a new value (every 5 s),
  // or after MAX_MEASUREMENT_INTERVAL_MS at the latest.
  bool co2Ready = co2Sensor.isDataReady();
  bool intervalOver = millis() - lastMeasurementMs >= MAX_MEASUREMENT_INTERVAL_MS;
  if (!co2Ready && !intervalOver) {
    delay(POLL_INTERVAL_MS);
    return;
  }
  lastMeasurementMs = millis();

  Measurement m = takeMeasurement(co2Ready);
  printMeasurement(m);
  //printWiFiStatus();
  Serial.println("------------------");

  uploadAverage.add(m);
  uploadIfDue();
}
