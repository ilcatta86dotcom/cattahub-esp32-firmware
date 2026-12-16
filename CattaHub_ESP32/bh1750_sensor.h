#ifndef BH1750_SENSOR_H
#define BH1750_SENSOR_H

#include <Wire.h>

// Avvia il sensore in modalita' one-shot (si spegne da solo dopo la misura,
// quindi non consuma durante il deep sleep). Richiede la libreria BH1750 >= 1.3.
bool  initBH1750(TwoWire* wireBus);

// Lux misurati, NAN in caso di errore
float readBH1750();

#endif
