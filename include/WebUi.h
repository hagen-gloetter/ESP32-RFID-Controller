#pragma once

#include <Arduino.h>

static const char IndexHtml[] PROGMEM = R"HTML(
<!doctype html>
<html lang="de">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>ESP32 RFID-Verwaltung</title>
  <style>
    :root { color-scheme: light dark; font: 16px system-ui, sans-serif; }
    body { max-width: 900px; margin: 2rem auto; padding: 0 1rem; }
    header, .actions { display: flex; align-items: center; justify-content: space-between; gap: 1rem; }
    button, input { font: inherit; padding: .5rem; }
    button { cursor: pointer; }
    table { width: 100%; border-collapse: collapse; margin-top: 1rem; }
    th, td { padding: .6rem; text-align: left; border-bottom: 1px solid #8886; }
    input[type=text] { width: min(16rem, 90%); }
    #message { min-height: 1.5em; }
    .muted { opacity: .75; }
    @media (max-width: 600px) {
      header { align-items: flex-start; flex-direction: column; }
      table { font-size: .9rem; }
      th, td { padding: .4rem .2rem; }
    }
  </style>
</head>
<body>
  <header>
    <div>
      <h1>RFID-Karten</h1>
      <p id="status" class="muted">Leserstatus wird geladen ...</p>
    </div>
    <div class="actions">
      <button id="enroll">Karte anlernen</button>
      <button id="cancel" hidden>Anlernen abbrechen</button>
    </div>
  </header>
  <p id="message" role="status" aria-live="polite"></p>
  <p class="muted">Neue Karten werden aus Sicherheitsgruenden deaktiviert angelegt. Aktiviere sie erst nach dem Pruefen.</p>
  <table>
    <thead><tr><th>Name</th><th>UID</th><th>Aktiv</th><th>Aktion</th></tr></thead>
    <tbody id="cards"></tbody>
  </table>
  <script>
    const $ = (id) => document.getElementById(id);
    const message = (text) => { $("message").textContent = text; };
    async function api(path, options = {}) {
      const response = await fetch(path, {
        ...options,
        headers: { "Content-Type": "application/json", ...(options.headers || {}) }
      });
      const text = await response.text();
      let data = {};
      try { data = text ? JSON.parse(text) : {}; } catch { data = {}; }
      if (!response.ok) throw new Error(data.message || `HTTP ${response.status}`);
      return data;
    }
    async function refresh() {
      try {
        const [cards, status] = await Promise.all([api("/api/cards"), api("/api/status")]);
        $("status").textContent =
          `Leser: ${status.readerReady ? "bereit" : "nicht erkannt"} · ` +
          `WLAN: ${status.wifiConnected ? "verbunden" : "getrennt"} · ` +
          `Letzter Scan: ${status.lastScan}`;
        $("cancel").hidden = !status.enrollmentPending;
        const body = $("cards");
        body.replaceChildren();
        for (const card of cards.cards) {
          const row = document.createElement("tr");
          const nameCell = document.createElement("td");
          const name = document.createElement("input");
          name.type = "text";
          name.maxLength = 32;
          name.value = card.name;
          nameCell.append(name);
          const uidCell = document.createElement("td");
          uidCell.textContent = card.uid;
          const enabledCell = document.createElement("td");
          const enabled = document.createElement("input");
          enabled.type = "checkbox";
          enabled.checked = card.enabled;
          enabledCell.append(enabled);
          const actions = document.createElement("td");
          const save = document.createElement("button");
          save.textContent = "Speichern";
          save.addEventListener("click", async () => {
            try {
              await api("/api/cards/update", {
                method: "POST",
                body: JSON.stringify({ uid: card.uid, name: name.value, enabled: enabled.checked })
              });
              message(`Karte ${card.uid} gespeichert.`);
              await refresh();
            } catch (error) { message(error.message); }
          });
          const remove = document.createElement("button");
          remove.textContent = "Loeschen";
          remove.addEventListener("click", async () => {
            if (!confirm(`Karte ${card.uid} wirklich loeschen?`)) return;
            try {
              await api("/api/cards/delete", {
                method: "POST",
                body: JSON.stringify({ uid: card.uid })
              });
              message(`Karte ${card.uid} geloescht.`);
              await refresh();
            } catch (error) { message(error.message); }
          });
          actions.append(save, document.createTextNode(" "), remove);
          row.append(nameCell, uidCell, enabledCell, actions);
          body.append(row);
        }
      } catch (error) { message(`Fehler: ${error.message}`); }
    }
    $("enroll").addEventListener("click", async () => {
      try {
        await api("/api/enroll", { method: "POST", body: "{}" });
        message("Anlernmodus aktiv: Innerhalb von 30 Sekunden genau eine Karte an den Leser halten.");
        await refresh();
      } catch (error) { message(`Fehler: ${error.message}`); }
    });
    $("cancel").addEventListener("click", async () => {
      try {
        await api("/api/enroll/cancel", { method: "POST", body: "{}" });
        message("Anlernen abgebrochen.");
        await refresh();
      } catch (error) { message(`Fehler: ${error.message}`); }
    });
    refresh();
    setInterval(refresh, 5000);
  </script>
</body>
</html>
)HTML";
