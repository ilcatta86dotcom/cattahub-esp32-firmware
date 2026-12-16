#include "BatteryMonitor.h"
#include <algorithm>

void initBatteryMonitor() {
    pinMode(BATTERY_PIN, INPUT);
    analogReadResolution(12);
    analogSetPinAttenuation(BATTERY_PIN, ADC_11db);
    // Letture a vuoto per stabilizzare l'ADC
    for (int i = 0; i < 3; i++) {
        analogReadMilliVolts(BATTERY_PIN);
        delay(2);
    }
}

float readBatteryVoltage() {
    uint32_t samples[NUM_SAMPLES];
    for (int i = 0; i < NUM_SAMPLES; i++) {
        // analogReadMilliVolts usa la calibrazione di fabbrica del chip:
        // corregge la non linearita' dell'ADC a 11 dB (V_REF fisso era sbagliato)
        samples[i] = analogReadMilliVolts(BATTERY_PIN);
        delay(2);
    }
    std::sort(samples, samples + NUM_SAMPLES);

    // Media troncata: scarta il 20% dei valori a ciascun estremo
    const int trim = NUM_SAMPLES / 5;
    uint32_t total = 0;
    for (int i = trim; i < NUM_SAMPLES - trim; i++) total += samples[i];
    const float mv = (float)total / (NUM_SAMPLES - 2 * trim);

    return mv * DIVIDER_RATIO / 1000.0f;
}

int batteryPercentFromVoltage(float v) {
    float p;
    if      (v >= 4.10f) p = 100.0f;
    else if (v >= 3.90f) p = 80.0f + (v - 3.90f) * (20.0f / 0.20f);
    else if (v >= 3.70f) p = 50.0f + (v - 3.70f) * (30.0f / 0.20f);
    else if (v >= 3.50f) p = 20.0f + (v - 3.50f) * (30.0f / 0.20f);
    else if (v >= 3.20f) p =  0.0f + (v - 3.20f) * (20.0f / 0.30f);
    else                 p =  0.0f;
    return (int)roundf(constrain(p, 0.0f, 100.0f));
}
