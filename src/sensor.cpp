#include "sensor.h"

Sensor::Sensor(Adafruit_BME280* bme) : _bme(bme) {}

bool Sensor::begin() {
  if (!_bme->begin(0x76)) {
    // Tenta endereço alternativo 0x77
    return _bme->begin(0x77);
  }
  return true;
}

SensorReading Sensor::read() {
  SensorReading reading{};
  reading.valid = false;

  float temp = _bme->readTemperature();
  float hum  = _bme->readHumidity();
  float pres = _bme->readPressure() / 100.0F;  // hPa

  if (isnan(temp) || isnan(hum) || isnan(pres)) {
    return reading;
  }

  reading.temperature = temp;
  reading.humidity    = hum;
  reading.pressure    = pres;
  reading.valid       = true;
  return reading;
}