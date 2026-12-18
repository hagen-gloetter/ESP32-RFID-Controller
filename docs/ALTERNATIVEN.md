# ESPHome und Tasmota

Beide Plattformen koennen grundsaetzlich mit einem RC522 betrieben werden. Die Unterstuetzung des Lesers ist aber nicht gleichbedeutend mit der hier implementierten Kartenverwaltung.

## ESPHome

ESPHome hat einen integrierten RC522-Treiber (`rc522_spi`) und kann erkannte UIDs ueber `on_tag` an Automationen weitergeben. Das passt besonders gut, wenn die Erkennung in Home Assistant eingebunden werden soll.

Die hier benoetigte eigenstaendige Kartenverwaltung mit Anlernmodus, persistenter Liste und Browser-CRUD entsteht dadurch nicht automatisch. Dafuer waeren zusaetzliche ESPHome-Automationen, eigene Komponenten oder eine Verwaltung ueber Home Assistant erforderlich.

Quelle: [ESPHome RC522 component](https://esphome.io/components/binary_sensor/rc522/)

## Tasmota

Tasmota dokumentiert einen MFRC522-Treiber fuer 13,56-MHz-RFID. Laut Tasmota-Dokumentation ist dieser **nicht in den vorgefertigten Standard-Binaries enthalten**. Ein eigener Build muss mindestens `USE_SPI` und `USE_RC522` aktivieren. Tasmota meldet erkannte Karten per Telemetrie; Regeln koennen auf UIDs reagieren.

Das ist passend fuer Tasmota-Installationen und Automationen, aber keine direkte Bereitstellung der hier gebauten Kartenlisten-Weboberflaeche. Die Pinbelegung aus der Tasmota-Anleitung ist zudem plattform- und boardabhaengig und darf nicht ungeprueft auf das ESP32-DevKit-Diagramm uebertragen werden.

Quellen:

- [Tasmota MFRC522 RFID reader](https://tasmota.github.io/docs/MFRC522/)
- [Tasmota Supported Peripherals](https://tasmota.github.io/docs/Supported-Peripherals/)

## Empfehlung fuer dieses Projekt

Fuer einen Standalone-ESP32 mit eigener Kartenliste und Verwaltungs-Weboberflaeche bleibt das aktuelle PlatformIO/Arduino-Projekt die passendste Grundlage. ESPHome ist die bessere Wahl, wenn Home Assistant die Kartenereignisse und Automationen verwalten soll. Tasmota ist moeglich, erfordert aber einen eigenen Build und die Anpassung der Verwaltungsfunktionen.
