#ifndef SENSOR_H
#define SENSOR_H

#include <Adafruit_BME280.h>
#include <Adafruit_Sensor.h>

struct SensorReading {
  float temperature;  // °C
  float humidity;     // %
  float pressure;     // hPa
  bool valid;
};

class Sensor {
public:
  explicit Sensor(Adafruit_BME280* bme);
  bool begin();
  SensorReading read();

private:
  Adafruit_BME280* _bme;
  bool _initialized;
};

#endif // SENSOR_H