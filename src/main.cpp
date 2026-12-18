#include <Arduino.h>
#include <ArduinoJson.h>
#include <MFRC522.h>
#include <SPI.h>
#include <WebServer.h>
#include <WiFi.h>

#include "CardStore.h"
#include "Config.h"
#include "WebUi.h"

namespace {
WebServer server(80);
MFRC522 reader(Config::RfidSsPin, Config::RfidRstPin);
CardStore cardStore;
bool readerReady = false;
bool storageReady = false;
bool wifiConfigured = false;
bool webStarted = false;
bool enrollmentPending = false;
String lastScan = "none";
uint32_t lastWifiAttempt = 0;
uint32_t enrollmentStartedAt = 0;
uint32_t lastReaderCheck = 0;

const char* CollectedHeaders[] = {"Content-Type"};

bool probeReader() {
  const byte version = reader.PCD_ReadRegister(MFRC522::VersionReg);
  return version != 0x00 && version != 0xFF;
}

String cardUid() {
  String uid;
  uid.reserve(reader.uid.size * 2);
  for (byte i = 0; i < reader.uid.size; ++i) {
    if (reader.uid.uidByte[i] < 0x10) {
      uid += '0';
    }
    uid += String(reader.uid.uidByte[i], HEX);
  }
  uid.toUpperCase();
  return uid;
}

void sendJson(int status, const String& body) {
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("X-Content-Type-Options", "nosniff");
  server.send(status, "application/json; charset=utf-8", body);
}

void sendError(int status, const char* code, const char* message) {
  StaticJsonDocument<256> document;
  document["error"] = code;
  document["message"] = message;
  String body;
  serializeJson(document, body);
  sendJson(status, body);
}

bool requireAuthentication() {
  if (server.authenticate(ADMIN_USERNAME, ADMIN_PASSWORD)) {
    return true;
  }
  server.requestAuthentication(BASIC_AUTH, "ESP32 RFID Admin", "Authentication required");
  return false;
}

// Cross-site HTML forms cannot send application/json without a CORS preflight,
// which this server never approves. This blocks CSRF via cached Basic credentials.
bool requireJsonContentType() {
  if (server.header("Content-Type").startsWith("application/json")) {
    return true;
  }
  sendError(415, "unsupported_media_type", "Content-Type must be application/json");
  return false;
}

bool parseRequest(JsonDocument& document) {
  if (!requireJsonContentType()) {
    return false;
  }
  const String body = server.arg("plain");
  if (body.length() == 0 || body.length() > 512) {
    sendError(400, "invalid_body", "Request body is empty or too large");
    return false;
  }
  const DeserializationError error = deserializeJson(document, body);
  if (error) {
    sendError(400, "invalid_json", "Request body must contain valid JSON");
    return false;
  }
  return true;
}

bool getUid(JsonDocument& document, String& uid) {
  if (!document["uid"].is<const char*>()) {
    sendError(400, "invalid_uid", "A card UID is required");
    return false;
  }
  uid = document["uid"].as<String>();
  uid.toUpperCase();
  if (!CardStore::isValidUid(uid)) {
    sendError(400, "invalid_uid", "UID must contain 4, 7, or 10 bytes of hexadecimal data");
    return false;
  }
  return true;
}

void handleIndex() {
  if (!requireAuthentication()) {
    return;
  }
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("X-Content-Type-Options", "nosniff");
  server.sendHeader("X-Frame-Options", "DENY");
  server.sendHeader("Content-Security-Policy",
                    "default-src 'self'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; frame-ancestors 'none'");
  server.send_P(200, "text/html; charset=utf-8", IndexHtml);
}

void handleCards() {
  if (!requireAuthentication()) {
    return;
  }
  if (!storageReady) {
    sendError(503, "storage_unavailable", "Card storage is unavailable");
    return;
  }

  DynamicJsonDocument document(8192);
  JsonArray cards = document.createNestedArray("cards");
  for (const CardRecord& card : cardStore.cards()) {
    JsonObject item = cards.createNestedObject();
    item["uid"] = card.uid;
    item["name"] = card.name;
    item["enabled"] = card.enabled;
  }
  String body;
  serializeJson(document, body);
  sendJson(200, body);
}

void handleStatus() {
  if (!requireAuthentication()) {
    return;
  }
  StaticJsonDocument<256> document;
  document["readerReady"] = readerReady;
  document["storageReady"] = storageReady;
  document["wifiConnected"] = WiFi.status() == WL_CONNECTED;
  document["enrollmentPending"] = enrollmentPending;
  if (enrollmentPending) {
    const uint32_t elapsed = millis() - enrollmentStartedAt;
    const uint32_t remaining = elapsed < Config::EnrollmentTimeoutMs ? Config::EnrollmentTimeoutMs - elapsed : 0;
    document["enrollmentSecondsLeft"] = (remaining + 999) / 1000;
  }
  document["lastScan"] = lastScan;
  String body;
  serializeJson(document, body);
  sendJson(200, body);
}

void handleEnroll() {
  if (!requireAuthentication()) {
    return;
  }
  if (!requireJsonContentType()) {
    return;
  }
  if (!storageReady || !readerReady) {
    sendError(503, "reader_unavailable", "Reader or card storage is unavailable");
    return;
  }
  enrollmentPending = true;
  enrollmentStartedAt = millis();
  Serial.println("Enrollment mode started");
  sendJson(202, "{\"enrollmentPending\":true}");
}

void handleCancelEnrollment() {
  if (!requireAuthentication()) {
    return;
  }
  if (!requireJsonContentType()) {
    return;
  }
  enrollmentPending = false;
  sendJson(200, "{\"enrollmentPending\":false}");
}

void handleUpdateCard() {
  if (!requireAuthentication()) {
    return;
  }
  if (!storageReady) {
    sendError(503, "storage_unavailable", "Card storage is unavailable");
    return;
  }
  DynamicJsonDocument document(512);
  if (!parseRequest(document)) {
    return;
  }

  String uid;
  if (!getUid(document, uid)) {
    return;
  }
  if (!document["name"].is<const char*>() || !document["enabled"].is<bool>()) {
    sendError(400, "invalid_card", "Card name and enabled state are required");
    return;
  }
  const String name = document["name"].as<String>();
  if (name.length() > Config::MaxCardNameLength) {
    sendError(400, "invalid_name", "Card name must be 32 bytes or fewer");
    return;
  }
  const StoreResult result = cardStore.saveCard(uid, name, document["enabled"].as<bool>());
  if (result == StoreResult::InvalidInput) {
    sendError(400, "invalid_card", "Card data is invalid");
    return;
  }
  if (result == StoreResult::LimitReached) {
    sendError(409, "card_limit_reached", "The card limit has been reached");
    return;
  }
  if (result == StoreResult::StorageFailure) {
    sendError(500, "storage_write_failed", "Card data could not be written to storage");
    return;
  }
  sendJson(200, "{\"saved\":true}");
}

void handleDeleteCard() {
  if (!requireAuthentication()) {
    return;
  }
  if (!storageReady) {
    sendError(503, "storage_unavailable", "Card storage is unavailable");
    return;
  }
  StaticJsonDocument<256> document;
  if (!parseRequest(document)) {
    return;
  }

  String uid;
  if (!getUid(document, uid)) {
    return;
  }
  const StoreResult result = cardStore.deleteCard(uid);
  if (result == StoreResult::NotFound) {
    sendError(404, "card_not_found", "Card was not found");
    return;
  }
  if (result == StoreResult::StorageFailure) {
    sendError(500, "storage_write_failed", "Card could not be deleted from storage");
    return;
  }
  sendJson(200, "{\"deleted\":true}");
}

void configureWebServer() {
  server.collectHeaders(CollectedHeaders, sizeof(CollectedHeaders) / sizeof(CollectedHeaders[0]));
  server.on("/", HTTP_GET, handleIndex);
  server.on("/api/cards", HTTP_GET, handleCards);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/enroll", HTTP_POST, handleEnroll);
  server.on("/api/enroll/cancel", HTTP_POST, handleCancelEnrollment);
  server.on("/api/cards/update", HTTP_POST, handleUpdateCard);
  server.on("/api/cards/delete", HTTP_POST, handleDeleteCard);
  server.onNotFound([]() {
    if (!requireAuthentication()) {
      return;
    }
    sendError(404, "not_found", "Endpoint not found");
  });
}

void scanForCard() {
  if (!readerReady || !reader.PICC_IsNewCardPresent() || !reader.PICC_ReadCardSerial()) {
    return;
  }

  const String uid = cardUid();
  const CardRecord* registered = cardStore.find(uid);
  if (enrollmentPending && storageReady) {
    enrollmentPending = false;
    if (registered != nullptr) {
      lastScan = "already_registered";
    } else if (cardStore.saveCard(uid, "New card", false) == StoreResult::Success) {
      lastScan = "enrolled_disabled";
      Serial.println("A new card was enrolled in disabled state");
    } else {
      lastScan = "storage_error";
      Serial.println("Card enrollment failed while saving storage");
    }
  } else if (registered == nullptr) {
    lastScan = "unknown";
    Serial.println("Unknown RFID card detected");
  } else if (!registered->enabled) {
    lastScan = "disabled";
    Serial.println("Disabled RFID card detected");
  } else {
    lastScan = "recognized";
    Serial.println("Enabled RFID card detected");
  }

  reader.PICC_HaltA();
  reader.PCD_StopCrypto1();
}

void expireEnrollment() {
  if (!enrollmentPending) {
    return;
  }
  if (static_cast<uint32_t>(millis() - enrollmentStartedAt) >= Config::EnrollmentTimeoutMs) {
    enrollmentPending = false;
    lastScan = "enrollment_timeout";
    Serial.println("Enrollment mode timed out");
  }
}

// RC522 modules can stop responding after brown-outs or EMI; re-init restores them.
void checkReaderHealth() {
  const uint32_t now = millis();
  if (static_cast<uint32_t>(now - lastReaderCheck) < Config::ReaderHealthCheckIntervalMs) {
    return;
  }
  lastReaderCheck = now;
  if (probeReader()) {
    if (!readerReady) {
      Serial.println("RC522 reader detected");
    }
    readerReady = true;
    return;
  }
  if (readerReady) {
    Serial.println("RC522 reader stopped responding; reinitializing");
  }
  reader.PCD_Init();
  readerReady = probeReader();
}

void maintainWifi() {
  if (!wifiConfigured || WiFi.status() == WL_CONNECTED) {
    return;
  }
  const uint32_t now = millis();
  if (static_cast<uint32_t>(now - lastWifiAttempt) < Config::WifiRetryIntervalMs) {
    return;
  }
  lastWifiAttempt = now;
  WiFi.reconnect();
}

void startWebServerIfReady() {
  if (webStarted || WiFi.status() != WL_CONNECTED) {
    return;
  }
  if (strlen(ADMIN_USERNAME) == 0 || strlen(ADMIN_PASSWORD) == 0) {
    Serial.println("Web interface disabled: configure a non-empty administrator username and password");
    return;
  }
  server.begin();
  webStarted = true;
  Serial.printf("Web interface ready at http://%s/\n", WiFi.localIP().toString().c_str());
}
}

void setup() {
  Serial.begin(115200);
  SPI.begin(Config::SpiSckPin, Config::SpiMisoPin, Config::SpiMosiPin, Config::RfidSsPin);
  reader.PCD_Init();
  readerReady = probeReader();
  lastReaderCheck = millis();
  Serial.println(readerReady ? "RC522 reader initialized" : "RC522 reader not detected");

  storageReady = cardStore.begin();
  Serial.println(storageReady ? "Card storage ready" : "Card storage unavailable; management is disabled");

  configureWebServer();
  wifiConfigured = strlen(WIFI_SSID) > 0;
  if (wifiConfigured) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    lastWifiAttempt = millis();
  } else {
    Serial.println("WiFi is not configured; copy include/secrets.example.h to include/secrets.h");
  }
  if (strlen(ADMIN_USERNAME) == 0 || strlen(ADMIN_PASSWORD) == 0) {
    Serial.println("Web interface requires administrator credentials in include/secrets.h");
  }
}

void loop() {
  checkReaderHealth();
  scanForCard();
  expireEnrollment();
  maintainWifi();
  startWebServerIfReady();
  if (webStarted) {
    server.handleClient();
  }
  delay(5);
}
