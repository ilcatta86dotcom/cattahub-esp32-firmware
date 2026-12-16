# CattaHub · Firmware della stazione meteo ESP32

Questo è il firmware della stazione meteo raccontata nel capitolo 4 di CattaHub. Misura temperatura, umidità e pressione con un BME280 e luminosità con un BH1750. Tra una misura e l'altra l'ESP32 entra in deep sleep. Questa copia non include il sito, l'app, il server CattaHub o le configurazioni della stazione privata.

## Prima prova: solo via seriale

1. Nell'Arduino IDE installa **esp32 by Espressif Systems** e seleziona la tua scheda. I pin qui sotto sono per un ESP32 classico; per le varianti C3, S3 o altre, rivedi il cablaggio e le impostazioni.
2. Installa **Adafruit BME280 Library** con le dipendenze suggerite e **BH1750** di Christopher Laws.
3. Apri `CattaHub_ESP32/CattaHub_ESP32.ino`. Non serve creare o modificare alcun file di configurazione. Prima del caricamento, usa **Verifica** nell'IDE.
4. Per la prova alimenta l'ESP32 via USB e apri il Monitor seriale a **115200 baud**. Dopo il caricamento, premi il pulsante di reset se ti sei perso il primo ciclo. Il firmware legge subito i sensori e non apre connessioni di rete.

| Collegamento | SDA | SCL | Indirizzo |
| --- | --- | --- | --- |
| BME280 | GPIO 21 | GPIO 22 | `0x76` |
| BH1750 | GPIO 25 | GPIO 26 | `0x23` |

Collega la massa in comune e usa moduli compatibili con alimentazione e segnali a **3,3 V**. I due sensori sono su bus I²C separati. Se un sensore non risponde, controlla anche l'indirizzo configurato dal suo modulo.

Il ciclo normale dura circa **un'ora**: il timer sottrae il tempo trascorso da sveglio, con un minimo di **60 secondi** di deep sleep. Per provare un intervallo più breve, copia `config.example.h` in `config.local.h` nella stessa directory e imposta `SLEEP_INTERVAL_S` a `120UL`. Imposta `QUOTA_STAZIONE_M` alla quota di installazione in metri se vuoi calcolare la pressione al livello del mare per il tuo sito.

## Batteria e servizi opzionali

Personalizza solo `CattaHub_ESP32/config.local.h`. Il file è escluso da Git. Non inserire password, token o chiavi in `config.example.h`, nel README o nei messaggi di commit.

| Funzione | Cosa configurare in locale |
| --- | --- |
| Monitor batteria | `BATTERY_MONITOR_ENABLED 1`. Il GPIO 34 è un ingresso di misura: per **una singola cella** usa il partitore 1:2 e la massa comune descritti in `BatteryMonitor.h`. Non collegare direttamente la cella al GPIO o al pin 3V3. Il partitore non alimenta né protegge la cella. |
| Invio dati | Installa **ArduinoJson**. Attiva `DATA_UPLOAD_ENABLED` e configura `SERVER_URL`, `SERVER_ROOT_CA` e, se serve, `API_KEY`. |
| Telegram | Installa **UniversalTelegramBot** e **ArduinoJson**. Attiva `TELEGRAM_ENABLED` e configura `BOT_TOKEN`, `CHAT_ID` e `TELEGRAM_ROOT_CA`. |
| Aggiornamenti OTA | Installa **ArduinoJson**. Attiva `OTA_ENABLED` solo se sai gestire manifest, partizioni OTA e firmware del tuo dispositivo. Configura `JSON_URL`, `OTA_ROOT_CA` e `CURRENT_VERSION`. |

Per ogni servizio di rete imposta anche `WIFI_SSID` e `WIFI_PASSWORD`. I servizi HTTPS richiedono una CA attendibile e un orario valido: se non arriva l'orario da `NTP_SERVER` e l'orologio non è già valido, il ciclo salta le connessioni HTTPS. Non c'è un'opzione per ignorare i certificati. Lascia disattivate le funzioni che non usi.

Con il monitor batteria attivo, la soglia critica predefinita è **3,30 V**. Sotto soglia, se è stata rilevata una batteria, la misura dei sensori viene sospesa per circa tre ore. Se Telegram è attivo, la scheda può tentare un avviso prima del deep sleep. La percentuale è una stima e non sostituisce un circuito di protezione.

### Formato di invio

Il client spedisce al proprio endpoint HTTPS una POST JSON per ciascun gruppo di letture valide. Le operazioni restano `insert_luminosita` e `insert_stazione_meteo`. Per compatibilità, quest'ultima mantiene `Indirizzo_IP` nel formato `IP|percentuale`. Il server va implementato a parte e deve controllare la chiave se richiesta; il firmware considera riuscita una risposta HTTP 2xx.

### Manifest OTA

Esempio dei tre campi previsti: `{"version":"1.0.1","url":"https://example.com/firmware.bin","md5":"0123456789abcdef0123456789abcdef"}`. Sostituisci URL e checksum con quelli del tuo binario. Il manifest richiede una versione nuova; il checksum MD5 è un controllo d'integrità, non una firma del firmware. L'OTA resta disattivato nella configurazione pubblica.

## Struttura

- `CattaHub_ESP32.ino`: ciclo di misura, gestione degli avvisi e deep sleep.
- `config.example.h`: configurazione pubblica con demo seriale.
- `BatteryMonitor.*`, `bme280_sensor.*` e `bh1750_sensor.*`: misure.
- `wifi_manager.*`, `data_sender.*`, `telegram_manager.*` e `OTAUpdater.*`: integrazioni opzionali.

## Verifiche

Lo sketch è stato compilato con il core ESP32 **3.3.8** per la scheda `esp32:esp32:esp32`, sia in modalità seriale sia con i moduli opzionali abilitati e configurazione fittizia. Le verifiche non includono il caricamento su una scheda, il cablaggio, le notifiche, il server o un aggiornamento OTA effettivo.

## Licenza

[MIT](LICENSE), come nello sketch originale. Le librerie esterne non sono incluse nel repository e mantengono le proprie licenze.
