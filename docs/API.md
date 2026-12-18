# Web-API

Alle Endpunkte einschliesslich der HTML-Seite verlangen HTTP-Basic-Authentifizierung. JSON-Antworten verwenden UTF-8. Alle `POST`-Requests muessen den Header `Content-Type: application/json` senden, sonst antwortet der Server mit `415`. Das verhindert, dass fremde Webseiten ueber den Browser des angemeldeten Administrators Aenderungen ausloesen (CSRF).

## Endpunkte

| Methode | Pfad | Zweck |
| --- | --- | --- |
| `GET` | `/api/status` | Leser-, Speicher-, WLAN- und Anlernstatus (inkl. `enrollmentSecondsLeft` waehrend des Anlernens) |
| `GET` | `/api/cards` | Kartenliste |
| `POST` | `/api/enroll` | Anlernmodus starten |
| `POST` | `/api/enroll/cancel` | Anlernmodus beenden |
| `POST` | `/api/cards/update` | Kartenname und Aktivstatus setzen |
| `POST` | `/api/cards/delete` | Karte loeschen |

## Beispiele

Kartenliste:

```json
{
  "cards": [
    { "uid": "04A1B2C3D4E5F6", "name": "Beispiel", "enabled": false }
  ]
}
```

Karte aktualisieren:

```json
{ "uid": "04A1B2C3D4E5F6", "name": "Beispiel", "enabled": true }
```

Karte loeschen:

```json
{ "uid": "04A1B2C3D4E5F6" }
```

UIDs muessen als Hex-String mit 4, 7 oder 10 Bytes (8, 14 oder 20 Zeichen) uebergeben werden. Eingaben werden normalisiert und validiert. Ein Fehler liefert einen HTTP-Status ungleich 2xx und ein Objekt der Form:

```json
{ "error": "invalid_uid", "message": "..." }
```

Es gibt keine API-Aktion fuer Tueroeffner, Relais oder Kartenblock-Schreibzugriff.
