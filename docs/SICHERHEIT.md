# Sicherheitsmodell und Grenzen

## Was die Firmware tut

- Schuetzt Weboberflaeche und API mit HTTP-Basic-Authentifizierung.
- Verlangt konfigurierte Zugangsdaten; ohne Benutzername oder Passwort startet der Webserver nicht.
- Legt neu angelernten Karten UID-Eintraege deaktiviert an; der Anlernmodus endet automatisch nach 30 Sekunden.
- Akzeptiert schreibende Requests nur mit `Content-Type: application/json` (CSRF-Schutz) und sendet Schutz-Header gegen Einbetten in fremde Seiten (`X-Frame-Options`, CSP `frame-ancestors`).
- Validiert UID-Format und Kartennamen vor dem Speichern.
- Schaltet keine Tueroeffner, Relais oder Motoren.

## Was sie nicht bietet

- HTTP ist unverschluesselt. Basic-Authentifizierung kodiert Zugangsdaten lediglich; sie schuetzt nicht gegen Mitlesen im Netzwerk.
- Es gibt keine kryptografische Karten-Authentifizierung, kein Rollenmodell und keine Audit-Historie.
- UID-Listen sind keine belastbare Zutrittskontrolle. UIDs koennen je nach Kartentyp kopiert oder emuliert werden.
- LittleFS-Daten werden nicht verschluesselt und die Firmware bietet keinen verschluesselten Export.

## Betriebsempfehlungen

- Nur in einem vertrauenswuerdigen, isolierten lokalen Netz einsetzen; keine Portweiterleitung aus dem Internet konfigurieren.
- Individuelle Zugangsdaten verwenden und `include/secrets.h` nicht committen.
- Fuer produktive Zutrittskontrolle eine geeignete kryptografische Kartenloesung, abgesicherte Transportverschluesselung und ein dokumentiertes Bedrohungsmodell voraussetzen.
- Aktivstatus im Webinterface nicht mit einer realen Zutrittsentscheidung verwechseln. Die Firmware gibt derzeit keine Freigabe an externe Hardware aus.
