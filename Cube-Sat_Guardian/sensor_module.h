#ifndef SENSOR_MODULE_H
#define SENSOR_MODULE_H

#include <DHT.h>
#include "config.h"

DHT dhtSensor(PIN_DHT, DHT22);

void initSensors() {
  dhtSensor.begin();
  analogReadResolution(12); // ESP32 12-bit ADC (0 - 4095)
}

float readBatteryVoltage() {
  int raw = analogRead(PIN_BAT_ADC);
  // Maps 0..4095 ADC counts linearly to 3.00V..4.30V simulated Li-Ion bus
  return 3.00f + (raw / 4095.0f) * 1.30f;
}

float readSolarVoltage() {
  int raw = analogRead(PIN_SOLAR_ADC);
  // Maps 0..4095 ADC counts linearly to 0.00V..5.00V simulated solar array
  return (raw / 4095.0f) * 5.00f;
}

int readLightIntensity() {
  return analogRead(PIN_LIGHT_ADC);
}

float readTemperature() {
  return dhtSensor.readTemperature(); // Returns NAN if DHT22 fails/disconnects
}

void acquireAllSensors(TelemetryData &data) {
  data.batVoltage     = readBatteryVoltage();
  data.solarVoltage   = readSolarVoltage();
  data.lightRaw       = readLightIntensity();
  data.internalTemp   = readTemperature();

  // Derived orbital & power status flags (FR-03, FR-04)
  data.isEclipse      = (data.lightRaw < ECLIPSE_ADC_TH);
  data.solarAvailable = (data.solarVoltage >= SOLAR_MIN_V) && (!data.isEclipse);
}

#endif