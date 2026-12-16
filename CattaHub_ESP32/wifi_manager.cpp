#include "config.h"

#if NETWORK_ENABLED
#include "wifi_manager.h"
#include <WiFi.h>

RTC_DATA_ATTR static uint8_t rtcBssid[6] = {0};
RTC_DATA_ATTR static int32_t rtcChannel  = 0;
RTC_DATA_ATTR static bool    rtcValid    = false;

static bool waitConnected(uint32_t timeoutMs) {
  const uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < timeoutMs) {
    delay(50);
  }
  return WiFi.status() == WL_CONNECTED;
}

static void startWiFiStation() {
  WiFi.persistent(false);  // niente scritture in flash a ogni avvio
  WiFi.mode(WIFI_STA);
}

static void logWiFiDisconnect(WiFiEvent_t, WiFiEventInfo_t info) {
  Serial.printf("[WiFi] Evento disconnessione, motivo ESP32 %u\n",
                (unsigned)info.wifi_sta_disconnected.reason);
}

bool connectWiFi() {
  const uint32_t t0 = millis();
  // Un solo listener per avvio, anche quando la radio viene riavviata.
  static const auto disconnectEvent = WiFi.onEvent(logWiFiDisconnect, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  (void)disconnectEvent;
  startWiFiStation();
  bool ok = false;

  if (rtcValid) {
    Serial.printf("Connessione WiFi rapida, canale %ld\n", (long)rtcChannel);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD, rtcChannel, rtcBssid, true);
    ok = waitConnected(5000);
    if (!ok) {
      Serial.printf("Tentativo rapido fallito (stato WiFi %d)\n", (int)WiFi.status());
      rtcValid = false;  // AP cambiato o canale diverso: si riprova da zero
      WiFi.disconnect();
      delay(100);
    }
  }

  if (!ok) {
    Serial.println("Connessione WiFi con scansione normale");
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    ok = waitConnected(WIFI_TIMEOUT_MS);
  }

  if (!ok) {
    Serial.printf("Scansione normale fallita (stato WiFi %d), riavvio radio\n", (int)WiFi.status());
    disconnectWiFi();
    delay(500);
    startWiFiStation();
    Serial.println("Nuovo tentativo WiFi dopo il riavvio radio");
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    ok = waitConnected(WIFI_TIMEOUT_MS);
  }

  if (ok) {
    memcpy(rtcBssid, WiFi.BSSID(), sizeof(rtcBssid));
    rtcChannel = WiFi.channel();
    rtcValid = true;
    Serial.printf("\nWiFi connesso in %lu ms, IP %s, RSSI %d dBm\n",
                  (unsigned long)(millis() - t0),
                  WiFi.localIP().toString().c_str(), WiFi.RSSI());
  } else {
    Serial.printf("Errore connessione WiFi dopo %lu ms (stato WiFi %d)\n",
                  (unsigned long)(millis() - t0), (int)WiFi.status());
  }
  return ok;
}

void disconnectWiFi() {
  Serial.println("[WiFi] Spegnimento programmato della radio");
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
}

#endif
