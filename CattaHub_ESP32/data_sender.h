#ifndef DATA_SENDER_H
#define DATA_SENDER_H

#include <Arduino.h>

struct WeatherData {
  bool  luxValid = false;
  float lux = NAN;

  bool  bmeValid = false;
  float temperature = NAN;      // °C
  float humidity = NAN;         // %
  float pressure = NAN;         // hPa (alla quota della stazione)
  float seaLevelPressure = NAN; // hPa (QNH)
  float altitude = NAN;         // m (barometrica, solo compatibilita')
  float dewPoint = NAN;         // °C

  bool  batteryPresent = false;
  float batteryVoltage = 0;     // V
  int   batteryPercent = 0;     // %
};

// Invia le misure valide al server riusando una sola connessione TLS.
// Restituisce true se tutte le richieste sono andate a buon fine; in caso di
// errore 'error' contiene la descrizione.
bool sendAllData(const WeatherData& data, String& error);

#endif
