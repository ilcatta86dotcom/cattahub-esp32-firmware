#ifndef OTAUpdater_h
#define OTAUpdater_h

#include <Arduino.h>

class OTAUpdater {
public:
    OTAUpdater(const char* currentVersion, const char* jsonUrl);

    // Legge il JSON remoto {"version","url","md5"} e aggiorna solo se la
    // versione e' PIU' NUOVA di quella corrente e l'MD5 e' presente.
    // Se l'aggiornamento riesce il dispositivo si riavvia.
    bool checkAndUpdate();

    // Conferma che il firmware in esecuzione funziona (annulla il rollback,
    // efficace se il bootloader ha il rollback abilitato).
    static void markAppValid();

    // <0 se a<b, 0 se uguali, >0 se a>b; INT_MIN se una versione non e' valida
    static int compareVersions(const char* a, const char* b);

private:
    const char* _currentVersion;
    const char* _jsonUrl;

    bool downloadAndUpdate(const String& firmwareUrl, const String& expectedMD5);
};

#endif
