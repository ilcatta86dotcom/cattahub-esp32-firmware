#include "config.h"

#if DATA_UPLOAD_ENABLED
#include "data_sender.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// Arrotondamento fatto solo al momento dell'invio: i calcoli derivati
// (es. punto di rugiada) usano i valori a piena precisione.
static float roundTo(float v, int decimals) {
  const float f = powf(10.0f, decimals);
  return roundf(v * f) / f;
}

static bool postJson(HTTPClient& http, WiFiClientSecure& client,
                     const String& body, const char* label, String& error) {
  if (!String(SERVER_URL).startsWith("https://") || !http.begin(client, SERVER_URL)) {
    error = String(label) + ": URL non valido";
    return false;
  }
  http.addHeader("Content-Type", "application/json");
  http.addHeader("User-Agent", "Mozilla/5.0");
  if (strlen(API_KEY) > 0) http.addHeader("X-Api-Key", API_KEY);

  Serial.printf("[%s] invio: %s\n", label, body.c_str());
  const int code = http.POST(body);
  bool ok = false;

  if (code >= 200 && code < 300) {
    Serial.printf("[%s] HTTP %d: %s\n", label, code, http.getString().c_str());
    ok = true;
  } else if (code > 0) {
    error = String(label) + ": HTTP " + code;
    Serial.printf("[%s] HTTP %d: %s\n", label, code, http.getString().c_str());
  } else {
    error = String(label) + ": " + http.errorToString(code);
    Serial.printf("[%s] ERRORE %d: %s\n", label, code, http.errorToString(code).c_str());
  }

  http.end();  // con setReuse(true) la connessione TLS resta aperta
  return ok;
}

bool sendAllData(const WeatherData& d, String& error) {
  if (!WiFi.isConnected()) {
    error = "WiFi non connesso";
    return false;
  }

  WiFiClientSecure client;
  client.setCACert(SERVER_ROOT_CA);

  HTTPClient http;
  http.setReuse(true);           // un solo handshake TLS per entrambe le POST
  http.setConnectTimeout(10000);
  http.setTimeout(15000);

  const String ip = WiFi.localIP().toString();
  const int rssi = WiFi.RSSI();
  bool allOk = true;

  // --- Luminosita' (stesso formato di prima) ---
  if (d.luxValid) {
#if ARDUINOJSON_VERSION_MAJOR >= 7
    JsonDocument doc;
#else
    DynamicJsonDocument doc(256);
#endif
    doc["operazione"]   = "insert_luminosita";
    doc["Nome_Sensore"] = NOME_SENSORE;
    doc["Lux"]          = roundTo(d.lux, 1);
    doc["WifiSignal"]   = rssi;
    doc["Indirizzo_IP"] = ip;

    String body;
    serializeJson(doc, body);  // String: nessun troncamento silenzioso
    allOk &= postJson(http, client, body, "LUX", error);
  }

  // --- Dati meteo ---
  if (d.bmeValid) {
#if ARDUINOJSON_VERSION_MAJOR >= 7
    JsonDocument doc;
#else
    DynamicJsonDocument doc(512);
#endif
    doc["operazione"]   = "insert_stazione_meteo";
    doc["Nome_Sensore"] = NOME_SENSORE;
    doc["Temperatura"]  = roundTo(d.temperature, 1);
    doc["Umidita"]      = roundTo(d.humidity, 0);
    doc["pressione"]    = roundTo(d.pressure, 2);
    doc["Altitudine"]   = roundTo(d.altitude, 2);
    if (!isnan(d.dewPoint)) doc["puntoRugiada"] = roundTo(d.dewPoint, 1);
    doc["WifiSignal"]   = rssi;
    // Formato "ip|batteria" mantenuto per compatibilita' con il server attuale
    const String ipWithBattery = ip + "|" + String(d.batteryPercent);
    doc["Indirizzo_IP"] = ipWithBattery;
    // Campi nuovi: il server li puo' ignorare finche' non li gestisce
    doc["PressioneSLM"] = roundTo(d.seaLevelPressure, 2);
    if (d.batteryPresent) {
      doc["Batteria"]         = d.batteryPercent;
      doc["TensioneBatteria"] = roundTo(d.batteryVoltage, 2);
    }

    String body;
    serializeJson(doc, body);
    String err2;
    if (!postJson(http, client, body, "METEO", err2)) {
      allOk = false;
      error = error.length() ? error + " | " + err2 : err2;
    }
  }

  http.end();
  client.stop();
  return allOk;
}

#endif
