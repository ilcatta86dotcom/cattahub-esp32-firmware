#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <Arduino.h>

// Connessione rapida: riusa BSSID e canale dell'ultimo collegamento riuscito
// (salvati in RTC memory, sopravvivono al deep sleep). Se fallisce, ripiega
// sulla scansione normale. Se anche questa fallisce, riavvia la radio e riprova.
bool connectWiFi();

// Spegne la radio prima del deep sleep
void disconnectWiFi();

#endif
