#ifndef BATTERY_MONITOR_H
#define BATTERY_MONITOR_H

#include <Arduino.h>

#define BATTERY_PIN      34    // ADC1: funziona anche con il WiFi attivo
#define DIVIDER_RATIO    2.0   // partitore 1:2
#define NUM_SAMPLES      20

void  initBatteryMonitor();

// Tensione della batteria in volt (lettura calibrata eFuse, media troncata)
float readBatteryVoltage();

// Percentuale 0-100 stimata dalla curva di scarica Li-ion
int   batteryPercentFromVoltage(float voltage);

#endif
