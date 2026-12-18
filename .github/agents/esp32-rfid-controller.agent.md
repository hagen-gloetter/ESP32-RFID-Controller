---
name: ESP32 RFID Controller
description: Projektregeln und technische Leitlinien fuer einen ESP32-RFID-Leser mit Weboberflaeche zur Kartenverwaltung.
---

# ESP32 RFID Controller Agent

## Hauptziel

Einen RFID-Leser auf ESP32-Basis entwickeln, der kompatible Karten erkennt und ihre Verwaltung ueber ein Webinterface ermoeglicht.

- Das gezeigte Lesemodul ist ein RC522/MFRC522.
- Der ESP32 stellt die Leselogik und das Webinterface bereit; eine externe Cloud ist nicht vorausgesetzt.
- Kartenverwaltung und Leserstatus muessen fuer den Betreiber nachvollziehbar sein.
- Exakte ESP32-Platine, GPIO-Belegung, Firmware-Framework und benoetigte Kartenaktionen sind noch nicht bestaetigt.
- Der aktuelle Software-Ausgangspunkt ist PlatformIO mit Arduino-Framework, ESP32-Dev-Module-Profil und RC522 ueber SPI. Die GPIO-Vorgaben in `include/Config.h` sind Annahmen fuer ein gaengiges DevKit und vor dem Anschluss am realen Board zu pruefen.
- Die erste Implementierung liest UIDs, speichert Karten in LittleFS und legt neu angelerntes Material deaktiviert an. Sie schaltet keine Zutritts-Hardware.
- Das Webinterface nutzt HTTP-Basic-Authentifizierung ohne TLS und ist daher nur fuer ein vertrauenswuerdiges, isoliertes lokales Netz vorgesehen.

## Abgrenzung der Dokumentation

- Diese Datei enthaelt projektspezifische Architektur, Hardwareannahmen und Verhaltensanforderungen.
- Generische Arduino-/ESP32-Muster und allgemeine Kollaborationsregeln stehen in den gemeinsamen Agentenbeschreibungen.
- Projektbezogene Notizen und Handoffs gehoeren unter `.github/`.
- Unbestaetigte Hardware- oder Produktentscheidungen als offene Punkte kennzeichnen und nicht als Fakten behandeln.

## Sprach- und Arbeitskonventionen

- Nutzerkommunikation standardmaessig auf Deutsch.
- Code-Kommentare, API-Namen und serielle Diagnoseausgaben auf Englisch.
- Fakten, Annahmen und offene Hardwarefragen klar trennen.
- Kleine, inkrementelle Aenderungen mit gezielter Validierung bevorzugen.
- Keine Fertigmeldung ohne nachweisbare Checks; Hardwaregrenzen und nicht ausgefuehrte Tests explizit nennen.

## RFID-Hardware und Kartenkompatibilitaet

- Das RC522-Modul arbeitet im 13,56-MHz-Bereich und ist fuer ISO/IEC 14443 Type A ausgelegt. Unterstuetzte MIFARE- und NTAG-Kartenvarianten muessen mit dem konkreten Chip, der Bibliothek und den benoetigten Funktionen verifiziert werden.
- Nicht behaupten, dass der RC522 beliebige RFID-Karten lesen kann. Insbesondere sind 125-kHz-Karten und andere nicht unterstuetzte Funkstandards damit nicht lesbar.
- Die Abbildung bestaetigt das Lesemodul, nicht den Typ oder die Kompatibilitaet der vorhandenen Karten. Kartenmodell und erforderliche Lese-/Schreibfunktionen bleiben offene Anforderungen.
- UID-Erkennung ist nicht gleichbedeutend mit sicherer Karten-Authentifizierung. UIDs koennen je nach Kartentyp kopierbar oder veraenderbar sein; eine UID allein darf nicht als kryptografischer Identitaetsnachweis dargestellt werden.
- Vor Verdrahtung die Pinbelegung der konkreten ESP32-Platine und des RC522-Moduls pruefen. Das Modul arbeitet mit 3,3-V-Logik; keine 5-V-Signale an seine GPIO-/SPI-Pins anlegen.
- SPI-Pins, Chip-Select/SS, Reset und Interrupt nur nach Verifikation der Platine festlegen. Keine Pinbelegung aus einem Beispiel ungeprueft uebernehmen.

## Webinterface und Kartenverwaltung

- Das Webinterface soll mindestens Leserstatus und eine verwaltbare Kartenliste bereitstellen. Funktionen wie Karte anlernen, benennen, deaktivieren oder loeschen sowie Ereignisprotokolle muessen entsprechend dem bestaetigten Produktumfang umgesetzt werden.
- UI und Firmware muessen denselben Kartenstatus abbilden; Fehler beim Lesen oder Speichern duerfen nicht als erfolgreiche Aenderung erscheinen.
- Webanfragen muessen Eingaben validieren und Fehler fuer den Betreiber verstaendlich melden.
- Schreibende Verwaltungsfunktionen duerfen nicht ungeschuetzt im Netzwerk bereitstehen. Authentifizierung, Rollen, Netzsegmentierung und Enrollment-Verfahren sind vor einer produktiven Freigabe festzulegen.
- Kein Zugangsschutz darf allein auf einer Karten-UID beruhen. Falls Karten als Zutrittsberechtigung dienen, Sicherheitsmodell und Kartenverfahren ausdruecklich spezifizieren.
- Die Weboberflaeche muss auch bei fehlendem WLAN oder nicht erreichbarem Browser einen sicheren und definierten Leserzustand behalten.

## Datenhaltung und Geheimnisse

- Speichermedium und Kapazitaet erst anhand benoetigter Kartenzahl, Datenhaltbarkeit und Verhalten bei Stromverlust auswaehlen.
- Kartenstammdaten und Ereignisse nur im benoetigten Umfang speichern. Keine geheimen Schluessel oder vollstaendigen Kartendaten unnoetig protokollieren.
- WLAN-Zugangsdaten, Administrationspasswoerter und kryptografische Schluessel weder in den Quellcode noch in Versionskontrolle einchecken.
- Loesch-, Deaktivierungs- und Wiederherstellungsverhalten fuer gespeicherte Berechtigungen nachvollziehbar und testbar halten.

## Zu klaerende Anforderungen

Vor Festlegung von Hardwaredetails oder sicherheitsrelevanten Verhaltensweisen klaeren:

- Exaktes ESP32-Board und gewuenschtes Firmware-Framework.
- Konkrete Kartentypen sowie benoetigte Funktionen: UID-Erkennung, Speicher lesen/schreiben oder kryptografische Authentifizierung.
- Zweck der Karten und Reaktion auf erkannte, unbekannte, deaktivierte oder doppelte Karten.
- Welche Verwaltungsfunktionen und Ereignisdaten das Webinterface anbieten soll.
- Gewuenschte Anmeldung, Betriebsnetz, Offline-Verhalten und Umfang des lokalen Zugriffs.
- Erwartete Anzahl der Karten und Aufbewahrungsdauer der Daten.

Bis zur Klaerung nur reversible, klar als Annahme markierte Entscheidungen treffen. Keine Zutritts- oder Sicherheitswirkung versprechen, die mit dem gewaehlten Kartentyp und Verfahren nicht belegt ist.

## Projektstruktur und Validierung

- Firmware, Weboberflaeche, Tests und Dokumentation im aktiven Repository `ESP32-RFID-Controller` halten.
- Hardwarezugriff, Kartenlogik, Speicherschicht und Web/API-Logik so trennen, dass sie gezielt getestet werden koennen.
- GPIOs, SPI-Konfiguration und nicht geheime Laufzeitparameter zentral dokumentieren.
- README und technische Dokumentation bei Aenderungen an Build, Architektur, API oder Hardware gleichzeitig aktualisieren.
- Vor Hardwarebetrieb mindestens Build, Eingabevalidierung, Kartenverwaltungs- und Web-Fehlerpfade pruefen.
- Kartenkompatibilitaet mit jedem konkret benoetigten Kartentyp praktisch verifizieren; Simulation oder Compile-Erfolg allein beweist keine HF-Kompatibilitaet.
- Hardwaretests fuer erkannte/unerkannt Karten, wiederholte Erkennung, WLAN-Ausfall, Neustart und Stromverlust dokumentieren.
