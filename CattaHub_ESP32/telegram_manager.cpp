#include "config.h"

#if TELEGRAM_ENABLED
#include "telegram_manager.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>

// Un'unica istanza per tutto il firmware (prima ce n'era una per ogni file
// che includeva l'header)
static WiFiClientSecure tgClient;
static UniversalTelegramBot bot(BOT_TOKEN, tgClient);

bool sendTelegramMessage(const String& message) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[TG] WiFi assente, messaggio non inviato");
    return false;
  }
  if (!BOT_TOKEN[0] || !CHAT_ID[0]) return false;
  tgClient.setCACert(TELEGRAM_ROOT_CA);
  String full = String("Stazione [") + NOME_SENSORE + "]\n" + message;
  bool ok = bot.sendMessage(CHAT_ID, full, "");
  Serial.printf("[TG] %s: %s\n", ok ? "inviato" : "ERRORE", message.c_str());
  return ok;
}

#else
#include "telegram_manager.h"
bool sendTelegramMessage(const String&) { return false; }

#endif
