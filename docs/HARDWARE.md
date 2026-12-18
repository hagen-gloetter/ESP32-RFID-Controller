# Hardware und Kartenkompatibilitaet

## Bestaetigt und angenommen

- Das gezeigte Modul ist ein RC522/MFRC522-Leser.
- Die Firmware kommuniziert mit ihm ueber SPI.
- Die Pinbelegung unten ist ein **konfigurierbarer Ausgangswert** fuer ein gaengiges ESP32-DevKit, keine Bestaetigung der vorhandenen Platine.
- Der Kartentyp aus dem Projektfoto ist nicht bekannt. Die Kompatibilitaet muss mit den tatsaechlichen Karten getestet werden.

## Standardverdrahtung

| RC522-Pin | ESP32-DevKit GPIO (Voreinstellung) | Hinweis |
| --- | ---: | --- |
| 3.3V | 3V3 | Nur mit 3,3 V versorgen |
| GND | GND | Gemeinsame Masse |
| SCK | 18 | SPI-Takt |
| MISO | 19 | SPI-Daten zum ESP32 |
| MOSI | 23 | SPI-Daten zum Leser |
| SDA / SS | 5 | SPI-Chip-Select, nicht I2C-SDA |
| RST | 22 | Reset |
| IRQ | Nicht verbunden | Wird von dieser Firmware nicht verwendet |

![Logisches Anschlussdiagramm fuer ESP32-DevKit und RC522](esp32-rc522-pinout.svg)

Das Diagramm zeigt die logische GPIO-Zuordnung und nicht die physische Reihenfolge der Header-Pins. Die Position der GPIOs auf dem Board unterscheidet sich je nach ESP32-Modell. Vor dem Anschluss die Pinbeschriftung des konkreten Moduls und die ESP32-Pinout-Dokumentation pruefen. **Keine 5-V-Signale** an die RC522-Logikpins anlegen. Bei abweichenden Pins die Werte `RFID_*_PIN` in `include/Config.h` anpassen.

## Unterstuetzung und Grenzen

Der RC522 ist fuer 13,56-MHz-Karten nach ISO/IEC 14443 Type A gedacht. Diese Firmware liest die UID; sie authentifiziert nicht die Identitaet der Karte und liest/schreibt keine Kartenbloecke. 125-kHz-Karten sowie andere Funkstandards sind nicht kompatibel. Auch innerhalb der Type-A-Familie muessen konkrete Kartenmodelle und benoetigte Funktionen getestet werden.

Eine UID kann bei bestimmten Kartentypen kopiert oder emuliert werden. Fuer Zutritt oder andere sicherheitskritische Entscheidungen reicht ein UID-Abgleich nicht aus.

## Inbetriebnahme-Check

1. Modul bei ausgeschaltetem ESP32 verdrahten und Versorgung/GND pruefen.
2. Firmware starten und im seriellen Monitor `RC522 reader initialized` erwarten.
3. Karten einzeln scannen und die Ergebnisse `unknown`, `enrolled_disabled`, `disabled` oder `recognized` beobachten.
4. Leser bei fehlendem Modul, abweichender Verdrahtung und Karten ohne Unterstuetzung nicht als funktionsfaehig erklaeren.
5. Fuer reproduzierbare Praxistests Kartenmodell, Firmwarestand, Board und Ergebnis festhalten.
