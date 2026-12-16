#include "config.h"

#if OTA_ENABLED
#include "OTAUpdater.h"

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Update.h>
#include <ArduinoJson.h>
#include <esp_ota_ops.h>
#include <limits.h>
#include "telegram_manager.h"

static void configureClient(WiFiClientSecure& client) {
    client.setCACert(OTA_ROOT_CA);
}

static bool isValidMD5(const String& md5) {
    if (md5.length() != 32) return false;
    for (size_t i = 0; i < md5.length(); i++) {
        if (!isxdigit((unsigned char)md5[i])) return false;
    }
    return true;
}

OTAUpdater::OTAUpdater(const char* currentVersion, const char* jsonUrl)
: _currentVersion(currentVersion), _jsonUrl(jsonUrl) {}

int OTAUpdater::compareVersions(const char* a, const char* b) {
    int a1 = 0, a2 = 0, a3 = 0, b1 = 0, b2 = 0, b3 = 0;
    if (sscanf(a, "%d.%d.%d", &a1, &a2, &a3) < 1) return INT_MIN;
    if (sscanf(b, "%d.%d.%d", &b1, &b2, &b3) < 1) return INT_MIN;
    if (a1 != b1) return a1 - b1;
    if (a2 != b2) return a2 - b2;
    return a3 - b3;
}

void OTAUpdater::markAppValid() {
    esp_ota_mark_app_valid_cancel_rollback();
}

bool OTAUpdater::checkAndUpdate() {
    Serial.println("Controllo nuova versione firmware...");

    WiFiClientSecure client;
    configureClient(client);

    HTTPClient https;
    https.setConnectTimeout(10000);
    https.setTimeout(15000);
    https.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

    if (!String(_jsonUrl).startsWith("https://") || !https.begin(client, _jsonUrl)) {
        sendTelegramMessage("OTA: URL JSON non valido");
        return false;
    }

    const int httpCode = https.GET();
    if (httpCode != HTTP_CODE_OK) {
        Serial.printf("OTA: errore HTTP %d sul JSON\n", httpCode);
        sendTelegramMessage("OTA: errore HTTP " + String(httpCode) + " sul JSON versione");
        https.end();
        return false;
    }
    const String payload = https.getString();
    https.end();

#if ARDUINOJSON_VERSION_MAJOR >= 7
    JsonDocument doc;
#else
    StaticJsonDocument<512> doc;
#endif
    if (deserializeJson(doc, payload)) {
        sendTelegramMessage("OTA: JSON versione non valido");
        return false;
    }

    const char* newVersion  = doc["version"] | "";
    const char* firmwareUrl = doc["url"]     | "";
    const char* md5         = doc["md5"]     | "";

    const int cmp = compareVersions(newVersion, _currentVersion);
    if (cmp == INT_MIN || strlen(firmwareUrl) == 0) {
        sendTelegramMessage("OTA: JSON incompleto (version/url mancanti)");
        return false;
    }
    if (cmp <= 0) {
        // Uguale o PIU' VECCHIA: nessun aggiornamento (evita downgrade e loop)
        Serial.printf("Firmware aggiornato (locale %s, remoto %s)\n", _currentVersion, newVersion);
        return false;
    }
    if (!isValidMD5(md5)) {
        sendTelegramMessage("OTA: versione " + String(newVersion) + " senza MD5 valido, aggiornamento rifiutato");
        return false;
    }

    Serial.printf("Nuova versione %s trovata, avvio aggiornamento...\n", newVersion);
    return downloadAndUpdate(firmwareUrl, md5);
}

bool OTAUpdater::downloadAndUpdate(const String& firmwareUrl, const String& expectedMD5) {
    WiFiClientSecure client;
    configureClient(client);

    HTTPClient https;
    https.setConnectTimeout(10000);
    https.setTimeout(30000);
    https.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

    if (!firmwareUrl.startsWith("https://") || !https.begin(client, firmwareUrl)) {
        sendTelegramMessage("OTA: URL firmware non valido");
        return false;
    }

    const int httpCode = https.GET();
    if (httpCode != HTTP_CODE_OK) {
        sendTelegramMessage("OTA: errore download firmware HTTP " + String(httpCode));
        https.end();
        return false;
    }

    const int contentLength = https.getSize();
    if (contentLength <= 0) {
        sendTelegramMessage("OTA: dimensione firmware non valida");
        https.end();
        return false;
    }

    if (!Update.begin(contentLength)) {
        sendTelegramMessage("OTA: spazio insufficiente per l'aggiornamento");
        https.end();
        return false;
    }
    Update.setMD5(expectedMD5.c_str());

    // Stream gestito da HTTPClient (corretto anche dopo eventuali redirect)
    auto* stream = https.getStreamPtr();
    const size_t written = Update.writeStream(*stream);

    if (written != (size_t)contentLength) {
        Update.abort();
        sendTelegramMessage("OTA: scritti solo " + String(written) + " di " + String(contentLength) + " byte");
        https.end();
        return false;
    }

    if (!Update.end() || !Update.isFinished()) {
        sendTelegramMessage("OTA: errore aggiornamento: " + String(Update.errorString()));
        https.end();
        return false;
    }
    https.end();

    Serial.println("Aggiornamento completato, riavvio...");
    sendTelegramMessage("OTA: firmware aggiornato, riavvio");
    delay(200);
    ESP.restart();
    return true;
}

#endif
