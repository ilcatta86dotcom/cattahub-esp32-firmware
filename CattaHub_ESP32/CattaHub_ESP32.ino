#include <Arduino.h>
#include <Wire.h>
#include <esp_sleep.h>
#include <esp_system.h>
#include <time.h>
#include "config.h"
#include "wifi_manager.h"
#include "bh1750_sensor.h"
#include "bme280_sensor.h"
#include "data_sender.h"
#if OTA_ENABLED
#include "OTAUpdater.h"
#endif
#include "BatteryMonitor.h"
#include "telegram_manager.h"

#define SDA_BME 21
#define SCL_BME 22
#define SDA_BH  25
#define SCL_BH  26

TwoWire I2C_BME = TwoWire(0);
TwoWire I2C_BH  = TwoWire(1);

#if OTA_ENABLED
OTAUpdater updater(CURRENT_VERSION, JSON_URL);
#endif

// ---- Stato conservato in RTC memory (sopravvive al deep sleep) ----
RTC_DATA_ATTR static uint32_t bootCount     = 0;
#if NETWORK_ENABLED
RTC_DATA_ATTR static uint8_t  alertFlags    = 0;  // avvisi gia' notificati
RTC_DATA_ATTR static uint16_t wifiFailCount = 0;  // cicli consecutivi senza WiFi

enum : uint8_t {
  ALERT_BH1750   = 1 << 0,
  ALERT_BME280   = 1 << 1,
  ALERT_HTTP     = 1 << 2,
  ALERT_LOWBATT  = 1 << 3,
  ALERT_CRITBATT = 1 << 4,
};

// Notifica solo quando lo stato cambia (niente piu' messaggi ripetuti ogni ora).
// Se l'invio fallisce lo stato non cambia e si riprova al ciclo successivo.
static void updateAlert(uint8_t bit, bool active, const String& msgOn, const String& msgOff) {
  const bool wasActive = alertFlags & bit;
  if (active && !wasActive) {
    if (sendTelegramMessage(msgOn)) alertFlags |= bit;
  } else if (!active && wasActive) {
    if (msgOff.length() == 0 || sendTelegramMessage(msgOff)) alertFlags &= ~bit;
  }
}

// Dopo un avvio senza orario valido, attende la sincronizzazione prima del TLS.
static bool prepareTlsClock() {
  configTime(0, 0, NTP_SERVER);
  struct tm currentTime;
  if (getLocalTime(&currentTime, 8000)) return true;
  Serial.println("Orario non disponibile: connessioni HTTPS saltate per questo ciclo");
  return false;
}
#endif

// Il tempo passato da sveglio viene sottratto, cosi' il ciclo resta di 1 h
static void goToDeepSleep(uint32_t seconds) {
  const uint64_t awakeUs = (uint64_t)millis() * 1000ULL;
  uint64_t sleepUs = (uint64_t)seconds * 1000000ULL;
  sleepUs = (sleepUs > awakeUs + 60000000ULL) ? sleepUs - awakeUs : 60000000ULL;

  const esp_err_t timerResult = esp_sleep_enable_timer_wakeup(sleepUs);
  Serial.printf("Sveglio per %lu ms, deep sleep per %llu s, timer RTC: %s\n",
                (unsigned long)millis(), sleepUs / 1000000ULL, esp_err_to_name(timerResult));
  Serial.flush();
  esp_deep_sleep_start();
}

void setup() {
  Serial.begin(115200);
  bootCount++;
  Serial.printf("\n---- AVVIO STAZIONE METEO v%s (boot #%lu) ----\n",
                CURRENT_VERSION, (unsigned long)bootCount);
  const esp_sleep_wakeup_cause_t wakeCause = esp_sleep_get_wakeup_cause();
  Serial.printf("Risveglio: %s (codice %d), motivo reset ESP32: %d\n",
                wakeCause == ESP_SLEEP_WAKEUP_TIMER ? "timer RTC" : "altra causa o avvio normale",
                (int)wakeCause, (int)esp_reset_reason());

  // 1) BATTERIA: letta subito, a radio spenta (nessun calo di tensione dovuto al WiFi)
  WeatherData data;
#if BATTERY_MONITOR_ENABLED
  initBatteryMonitor();
  data.batteryVoltage = readBatteryVoltage();
  data.batteryPresent = data.batteryVoltage >= VBAT_PRESENT_MIN;
  data.batteryPercent = batteryPercentFromVoltage(data.batteryVoltage);
  Serial.printf("Batteria: %.2f V (%d %%)%s\n", data.batteryVoltage, data.batteryPercent,
                data.batteryPresent ? "" : " - non rilevata, alimentazione esterna");

  // Batteria critica: sospende le misure; la rete serve solo per un eventuale avviso.
  if (data.batteryPresent && data.batteryVoltage < VBAT_CRITICAL) {
    Serial.printf("Batteria CRITICA (soglia %.2f V), acquisizione dati sospesa\n", VBAT_CRITICAL);
    #if TELEGRAM_ENABLED
    if (!(alertFlags & ALERT_CRITBATT) && connectWiFi()) {
      if (prepareTlsClock() && sendTelegramMessage("Batteria CRITICA (" + String(data.batteryVoltage, 2) +
                              " V): stazione sospesa fino alla ricarica")) {
        alertFlags |= ALERT_CRITBATT;
      }
      disconnectWiFi();
    }
    #endif
    goToDeepSleep(SLEEP_CRITICAL_BATT_S);
  }
#endif

  // 2) SENSORI: letti prima del WiFi (la radio scalda la scheda e falsa la temperatura)
  I2C_BME.begin(SDA_BME, SCL_BME, 100000);
  I2C_BH.begin(SDA_BH, SCL_BH, 100000);

  const bool bhInit  = initBH1750(&I2C_BH);
  const bool bmeInit = initBME280(0x76, &I2C_BME);

  if (bhInit) {
    data.lux = readBH1750();
    data.luxValid = !isnan(data.lux);
  }
  if (bmeInit) {
    data.bmeValid = readBME280(data.temperature, data.humidity, data.pressure);
    if (data.bmeValid) {
      data.dewPoint         = calculateDewPoint(data.temperature, data.humidity);
      data.seaLevelPressure = seaLevelPressure(data.pressure, QUOTA_STAZIONE_M);
      data.altitude         = barometricAltitude(data.pressure);
      Serial.printf("Rugiada: %.1f °C, pressione s.l.m.: %.2f hPa\n",
                    data.dewPoint, data.seaLevelPressure);
    }
  }

  // 3) RETE (opzionale: la demo lavora solo via seriale)
#if NETWORK_ENABLED
  if (connectWiFi()) {
    if (!prepareTlsClock()) {
      disconnectWiFi();
      goToDeepSleep(SLEEP_INTERVAL_S);
      return;
    }
    if (wifiFailCount > 0) {
#if TELEGRAM_ENABLED
      if (sendTelegramMessage("WiFi ripristinato dopo " + String(wifiFailCount) + " cicli senza connessione")) wifiFailCount = 0;
#else
      wifiFailCount = 0;
#endif
    }

    // Avvisi (inviati solo al cambio di stato)
    updateAlert(ALERT_BH1750, !data.luxValid,
                "Errore sensore BH1750 (luminosita'): dato non inviato",
                "Sensore BH1750 di nuovo funzionante");
    updateAlert(ALERT_BME280, !data.bmeValid,
                "Errore sensore BME280 (temp/umidita'/pressione): dati non inviati",
                "Sensore BME280 di nuovo funzionante");
    if (data.batteryPresent) {
      const bool low = (alertFlags & ALERT_LOWBATT)
                         ? data.batteryPercent < LOW_BATT_RESET_PCT
                         : data.batteryPercent <= LOW_BATT_ALERT_PCT;
      updateAlert(ALERT_LOWBATT, low,
                  "Batteria scarica: " + String(data.batteryPercent) + "% (" +
                    String(data.batteryVoltage, 2) + " V)",
                  "Batteria ricaricata: " + String(data.batteryPercent) + "%");
      if (data.batteryVoltage >= VBAT_CRITICAL + VBAT_CRITICAL_HYST) {
        alertFlags &= ~ALERT_CRITBATT;
      }
    }

    // 4) INVIO DATI
#if DATA_UPLOAD_ENABLED
    bool sentOk = false;
    if (data.luxValid || data.bmeValid) {
      String error;
      sentOk = sendAllData(data, error);
      if (sentOk) {
        Serial.println("Invio dati completato");
      } else {
        Serial.printf("Invio dati fallito: %s\n", error.c_str());
      }
      updateAlert(ALERT_HTTP, !sentOk,
                  "Errore invio dati al server: " + error,
                  "Invio dati al server ripristinato");
    } else {
      Serial.println("Invio dati saltato: nessuna lettura valida dai sensori");
    }
#endif

#if OTA_ENABLED
    // Non confermare un nuovo firmware se i sensori non hanno letto nulla.
    if ((data.luxValid || data.bmeValid)
#if DATA_UPLOAD_ENABLED
        && sentOk
#endif
    ) {
      OTAUpdater::markAppValid();
    }
    // 5) OTA: una volta al giorno (e al primo avvio), solo con batteria sufficiente
    const bool otaDue = OTA_CHECK_EVERY_N_BOOTS <= 1 || (bootCount % OTA_CHECK_EVERY_N_BOOTS) == 1;
    const bool otaBatteryOk = !data.batteryPresent || data.batteryPercent >= OTA_MIN_BATTERY_PCT;
    if (otaDue && otaBatteryOk) {
      updater.checkAndUpdate();  // se aggiorna, riavvia da solo
    } else if (otaDue) {
      Serial.println("OTA saltato: batteria insufficiente");
    }
#endif
  } else {
    if (wifiFailCount < UINT16_MAX) wifiFailCount++;
    Serial.printf("Invio dati saltato: WiFi assente da %u cicli consecutivi\n", (unsigned)wifiFailCount);
  }

  disconnectWiFi();
#else
  Serial.println("Modalita' seriale: nessuna connessione di rete");
#endif
  goToDeepSleep(SLEEP_INTERVAL_S);
}

void loop() {
  // Non usato: tutto il ciclo avviene in setup() seguito dal deep sleep
}
