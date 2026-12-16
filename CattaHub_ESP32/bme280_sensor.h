#ifndef BME280_SENSOR_H
#define BME280_SENSOR_H

#include <Wire.h>

// Avvia il BME280 in forced mode: misura solo su richiesta e poi torna in
// sleep (niente autoriscaldamento, consumo trascurabile in deep sleep).
bool  initBME280(uint8_t address, TwoWire* wireBus);

// Esegue una misura. Valori grezzi (non arrotondati): temperatura in °C,
// umidita' in %, pressione in hPa. Restituisce false se fuori range / NaN.
bool  readBME280(float& temperature, float& humidity, float& pressureHpa);

// Punto di rugiada (Magnus-Tetens), NAN se l'umidita' non e' valida
float calculateDewPoint(float temp, float hum);

// Pressione ridotta al livello del mare (QNH) data la quota della stazione
float seaLevelPressure(float pressureHpa, float altitudeM);

// Altitudine barometrica con pressione standard (mantenuta per compatibilita')
float barometricAltitude(float pressureHpa);

#endif
