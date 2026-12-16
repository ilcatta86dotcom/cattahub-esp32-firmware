#pragma once

// La demo seriale funziona senza account, rete o altri file di configurazione.
// Copia questo file in config.local.h solo per personalizzare il firmware.
#define DATA_UPLOAD_ENABLED 0
#define TELEGRAM_ENABLED    0
#define OTA_ENABLED         0
#define BATTERY_MONITOR_ENABLED 0

#define WIFI_SSID     ""
#define WIFI_PASSWORD ""
#define NOME_SENSORE  "CattaHub-demo"
#define QUOTA_STAZIONE_M 0.0f

#define SERVER_URL "https://example.com/meteo"
#define API_KEY ""
// #define SERVER_ROOT_CA "-----BEGIN CERTIFICATE-----\n...\n-----END CERTIFICATE-----\n"

#define BOT_TOKEN ""
#define CHAT_ID ""
// #define TELEGRAM_ROOT_CA "-----BEGIN CERTIFICATE-----\n...\n-----END CERTIFICATE-----\n"

#define JSON_URL "https://example.com/firmware.json"
#define CURRENT_VERSION "1.0.0"
#define OTA_CHECK_EVERY_N_BOOTS 24
#define OTA_MIN_BATTERY_PCT 40
// #define OTA_ROOT_CA "-----BEGIN CERTIFICATE-----\n...\n-----END CERTIFICATE-----\n"

#define NTP_SERVER "pool.ntp.org"
#define SLEEP_INTERVAL_S        3600UL
#define SLEEP_CRITICAL_BATT_S   (3UL * 3600UL)
#define WIFI_TIMEOUT_MS         15000UL

#define VBAT_CRITICAL       3.30
#define VBAT_CRITICAL_HYST  0.15
#define VBAT_PRESENT_MIN    1.00
#define LOW_BATT_ALERT_PCT  20
#define LOW_BATT_RESET_PCT  30
