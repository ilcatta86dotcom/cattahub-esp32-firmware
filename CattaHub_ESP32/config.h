#pragma once

#if __has_include("config.local.h")
#include "config.local.h"
#else
#include "config.example.h"
#endif

#define NETWORK_ENABLED (DATA_UPLOAD_ENABLED || TELEGRAM_ENABLED || OTA_ENABLED)

#if DATA_UPLOAD_ENABLED && !defined(SERVER_ROOT_CA)
#error "Definisci SERVER_ROOT_CA in config.local.h prima di abilitare l'invio dati."
#endif
#if TELEGRAM_ENABLED && !defined(TELEGRAM_ROOT_CA)
#error "Definisci TELEGRAM_ROOT_CA in config.local.h prima di abilitare Telegram."
#endif
#if OTA_ENABLED && !defined(OTA_ROOT_CA)
#error "Definisci OTA_ROOT_CA in config.local.h prima di abilitare OTA."
#endif
