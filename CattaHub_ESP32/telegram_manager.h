#ifndef TELEGRAM_MANAGER_H
#define TELEGRAM_MANAGER_H

#include <Arduino.h>

// Invia un messaggio in testo semplice (niente Markdown: caratteri come _ o *
// nei messaggi di errore non fanno piu' rifiutare il messaggio).
// Restituisce true se Telegram ha accettato il messaggio.
bool sendTelegramMessage(const String& message);

#endif
