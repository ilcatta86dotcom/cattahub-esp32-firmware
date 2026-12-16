#include "bme280_sensor.h"
#include <Adafruit_BME280.h>
#include <math.h>

#define SEALEVELPRESSURE_HPA 1013.25f

static Adafruit_BME280 bme;

bool initBME280(uint8_t address, TwoWire* wireBus) {
  if (!bme.begin(address, wireBus)) {
    Serial.println("Errore avvio BME280, controllare cablaggio!");
    return false;
  }
  // Impostazioni consigliate da Bosch per il monitoraggio meteo
  bme.setSampling(Adafruit_BME280::MODE_FORCED,
                  Adafruit_BME280::SAMPLING_X1,   // temperatura
                  Adafruit_BME280::SAMPLING_X1,   // pressione
                  Adafruit_BME280::SAMPLING_X1,   // umidita'
                  Adafruit_BME280::FILTER_OFF);
  Serial.println("BME280 avviato correttamente");
  return true;
}

bool readBME280(float& temperature, float& humidity, float& pressureHpa) {
  if (!bme.takeForcedMeasurement()) return false;
  temperature = bme.readTemperature();
  humidity    = bme.readHumidity();
  pressureHpa = bme.readPressure() / 100.0f;

  Serial.printf("BME280: %.2f °C, %.1f %%, %.2f hPa\n", temperature, humidity, pressureHpa);

  if (isnan(temperature) || temperature < -40.0f || temperature > 85.0f) return false;
  if (isnan(humidity)    || humidity < 0.0f      || humidity > 100.0f)   return false;
  if (isnan(pressureHpa) || pressureHpa < 300.0f || pressureHpa > 1100.0f) return false;
  return true;
}

float calculateDewPoint(float temp, float hum) {
  if (hum <= 0.0f) return NAN;  // log(0) = -inf
  const float a = 17.27f;
  const float b = 237.7f;
  float alpha = ((a * temp) / (b + temp)) + logf(hum / 100.0f);
  return (b * alpha) / (a - alpha);
}

float seaLevelPressure(float pressureHpa, float altitudeM) {
  return pressureHpa / powf(1.0f - (altitudeM / 44330.0f), 5.255f);
}

float barometricAltitude(float pressureHpa) {
  return 44330.0f * (1.0f - powf(pressureHpa / SEALEVELPRESSURE_HPA, 0.1903f));
}
