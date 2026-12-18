# Betrieb und Fehlerbehebung

## Konfiguration und Flashen

1. PlatformIO installieren.
2. `include\secrets.example.h` nach `include\secrets.h` kopieren.
3. SSID, WLAN-Passwort und individuelle Administratorzugangsdaten in der lokalen Datei setzen. Kein leeres oder wiederverwendetes Passwort verwenden.
4. Board, GPIOs und seriellen Port fuer die eigene Hardware kontrollieren.
5. `pio run` ausfuehren, anschliessend mit `pio run --target upload` flashen.
6. Mit `pio device monitor` und 115200 Baud die Startmeldungen lesen.

Die lokale `secrets.h` ist von Git ausgeschlossen. Vor einem Commit trotzdem kontrollieren, dass keine Zugangsdaten anderweitig eingecheckt wurden.

## Karten verwalten

- Im Browser `http://<IP-Adresse-des-ESP32>/` aufrufen und mit den konfigurierten HTTP-Basic-Zugangsdaten anmelden.
- **Karte anlernen** waehlen und innerhalb des Anlernmodus eine Karte vor den Leser halten.
- Neue Karten erscheinen deaktiviert. Name und Aktivstatus speichern, nachdem die Karte physisch geprueft wurde.
- Aktivierte, deaktivierte und unbekannte Karten werden unterschieden. Es wird keine Tueroeffneraktion ausgeloest.
- Der Anlernmodus endet nach einer gelesenen Karte, automatisch nach 30 Sekunden oder ueber **Anlernen abbrechen**.

## Statusmeldungen

| Meldung | Bedeutung |
| --- | --- |
| `recognized` | UID ist registriert und aktiviert |
| `disabled` | UID ist registriert, aber deaktiviert |
| `unknown` | UID ist nicht registriert |
| `enrolled_disabled` | Neue UID wurde deaktiviert gespeichert |
| `already_registered` | UID war bereits vorhanden; es wurde kein Duplikat angelegt |
| `storage_error` | Speichern der neuen Karte ist fehlgeschlagen |
| `enrollment_timeout` | Anlernmodus nach 30 Sekunden ohne Karte beendet |

## Fehlerbehebung

| Symptom | Pruefen |
| --- | --- |
| `RC522 reader not detected` | 3,3-V-Versorgung, gemeinsame Masse, SPI-Pins und SS/RST-Zuordnung. Die Firmware prueft den Leser alle 5 Sekunden und initialisiert ihn bei Ausfall neu |
| `Card storage mount failed; formatting filesystem` | Beim ersten Start normal (unformatierte Partition). Tritt die Meldung spaeter auf, war das Dateisystem beschaedigt; vorhandene Kartendaten sind dann verloren |
| `Card storage unavailable` | LittleFS-Partition und Dateisystem; nicht formatieren, wenn vorhandene Daten erhalten bleiben sollen |
| Keine IP-Adresse / Web nicht erreichbar | Zugangsdaten, WLAN-Abdeckung, Client-Isolation im Access Point und serielle Meldungen |
| Webinterface deaktiviert | `ADMIN_USERNAME` und `ADMIN_PASSWORD` in der lokalen `secrets.h` muessen beide gesetzt sein |
| Karte wird nicht erkannt | Kartentyp und Frequenz pruefen; der RC522 unterstuetzt keine beliebigen RFID-Karten |
| Aenderung wird nicht gespeichert | Kartenlimit (50), Kartenname (max. 32 UTF-8-Bytes) und LittleFS-Speicher pruefen |

## Neustart und Daten

Karteneintraege liegen in LittleFS unter `/cards.json`; eine temporaere Datei wird fuer den Austausch verwendet. Sie bleiben bei einem normalen Neustart erhalten. Ein Flash-Vorgang, der die Dateisystempartition loescht, kann die Daten entfernen. Vor Firmware- oder Partitionsaenderungen daher wichtige Daten sichern; die aktuelle Firmware bietet noch keine Export-/Importfunktion.
