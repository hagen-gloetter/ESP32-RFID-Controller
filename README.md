# ESP32 RFID Controller

Ein lokaler RFID-Leser fuer einen ESP32 mit RC522-Modul und Weboberflaeche zur Verwaltung einer kleinen Kartenliste.

> **Stand der ersten Implementierung:** Der Leser erkennt UID-Karten im RC522-kompatiblen 13,56-MHz-ISO14443-Type-A-Bereich. Neue Karten werden im Webinterface erfasst und zunaechst deaktiviert gespeichert. Es gibt keine Relais-, Tueroeffner- oder Zutrittssteuerung. Eine UID ist kein sicherer kryptografischer Identitaetsnachweis.

## Funktionen

- RC522-Anbindung ueber SPI und Erkennung neuer Karten-UIDs.
- Weboberflaeche mit HTTP-Basic-Authentifizierung.
- Karten anlernen, benennen, aktivieren/deaktivieren und loeschen.
- Kartendaten persistent in LittleFS speichern; begrenzt auf 50 Eintraege.
- WLAN- und Administratorzugangsdaten lokal konfigurieren und aus Git ausschliessen.
- Web-API fuer Kartenliste, Status und Verwaltungsaktionen.

## Voraussetzungen

- ESP32-Board mit Arduino-Framework (PlatformIO-Profil: `esp32dev`).
- MFRC522/RC522-Lesemodul und Karten, die mit dem Modul kompatibel sind.
- PlatformIO Core/IDE.
- WLAN im vertrauenswuerdigen lokalen Netz.

Das Foto im Projektkontext zeigt ein RC522-Modul, bestaetigt aber nicht den Typ der vorhandenen Karten. Der RC522 liest keine beliebigen RFID-Standards, beispielsweise keine 125-kHz-Karten. Siehe [Hardware und Verdrahtung](docs/HARDWARE.md).

## Einrichtung und Build

1. Erstelle aus der Vorlage eine lokale Konfigurationsdatei:

   ```powershell
   Copy-Item include\secrets.example.h include\secrets.h
   ```

2. Trage in `include/secrets.h` WLAN-SSID, WLAN-Passwort, einen Administratornamen und ein langes, individuelles Passwort ein. Diese Datei ist in `.gitignore` eingetragen.
3. Pruefe die GPIO-Zuordnung in [include/Config.h](include/Config.h) und passe sie bei abweichender Platine an.
4. Baue und lade die Firmware mit PlatformIO:

   ```powershell
   pio run
   pio run --target upload
   pio device monitor
   ```

   Stelle vor dem Upload sicher, dass das richtige Board und der richtige serielle Port ausgewaehlt sind.

5. Oeffne den seriellen Monitor mit 115200 Baud. Die IP-Adresse wird nach erfolgreicher WLAN-Verbindung ausgegeben. Rufe `http://<ESP32-IP>/` im Browser auf und melde dich mit den konfigurierten Zugangsdaten an.

Ohne Zugangsdaten bleibt das Webinterface deaktiviert. Ohne WLAN-Konfiguration funktioniert die lokale Kartenerkennung weiterhin, aber es gibt keinen Browserzugriff. Detaillierte Schritte und Fehlerbilder stehen in [docs/BETRIEB.md](docs/BETRIEB.md).

## Weboberflaeche

**Karte anlernen** aktiviert den Anlernmodus bis zur naechsten gelesenen Karte. Ist die UID bereits vorhanden, wird kein zweiter Eintrag angelegt. Eine neue Karte bekommt den Namen `New card` und wird deaktiviert gespeichert. Anschliessend kann sie benannt und bei Bedarf aktiviert werden. Die Aktivierung beschreibt nur den Status in der Liste; sie schaltet keine Hardware.

Die Statuszeile meldet Leser-, Speicher- und WLAN-Zustand sowie das Ergebnis des letzten Scans. Im seriellen Log werden keine vollstaendigen UIDs ausgegeben.

## Dokumentation

- [Hardware, Pinbelegung und Kartenkompatibilitaet](docs/HARDWARE.md)
- [Anschlussdiagramm ESP32-DevKit und RC522](docs/esp32-rc522-pinout.svg)
- [Betrieb, Einrichtung und Fehlerbehebung](docs/BETRIEB.md)
- [Web-API](docs/API.md)
- [Sicherheitsmodell und Grenzen](docs/SICHERHEIT.md)
- [ESPHome- und Tasmota-Alternativen](docs/ALTERNATIVEN.md)

## Aktuelle Grenzen

- Nur UID-Erkennung; keine Authentifizierung oder kryptografische Pruefung der Karten.
- Die Anzahl der Eintraege ist auf 50 begrenzt.
- Keine Tueroeffner-/Relaissteuerung und keine Ereignishistorie.
- HTTP-Basic-Authentifizierung bietet ohne TLS keinen Schutz gegen Mitlesen im Netz. Ausschliesslich in einem vertrauenswuerdigen, abgeschotteten LAN verwenden.
- Die konkrete ESP32-Platine, die Kartenmodelle und die physische Verdrahtung muessen vor dem Hardwareeinsatz verifiziert werden.
