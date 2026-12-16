#include "bh1750_sensor.h"
#include <BH1750.h>

static BH1750 lightMeter;

bool initBH1750(TwoWire* wireBus) {
  // begin() in ONE_TIME avvia gia' la prima misura
  if (lightMeter.begin(BH1750::ONE_TIME_HIGH_RES_MODE, 0x23, wireBus)) {
    Serial.println("BH1750 avviato correttamente");
    return true;
  }
  Serial.println("Errore avvio BH1750, controllare cablaggio!");
  return false;
}

float readBH1750() {
  lightMeter.measurementReady(true);  // attende la fine della misura
  float lux = lightMeter.readLightLevel();
  if (lux < 0) {                      // -1 / -2 = errore di lettura
    Serial.println("BH1750: lettura non valida");
    return NAN;
  }

  // Con la sensibilita' predefinita il sensore satura a ~54.600 lx:
  // in pieno sole si riduce la sensibilita' (range fino a ~117.000 lx).
  if (lux > 40000.0f) {
    lightMeter.setMTreg(32);
    lightMeter.configure(BH1750::ONE_TIME_HIGH_RES_MODE);
    lightMeter.measurementReady(true);
    float luxHigh = lightMeter.readLightLevel();
    if (luxHigh >= 0) lux = luxHigh;
  }

  Serial.printf("Luminosita': %.1f lx\n", lux);
  return lux;
}
