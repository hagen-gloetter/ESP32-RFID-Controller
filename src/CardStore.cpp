#include "CardStore.h"

#include <algorithm>
#include <ArduinoJson.h>
#include <LittleFS.h>

#include "Config.h"

namespace {
constexpr char CardsPath[] = "/cards.json";
constexpr char TempPath[] = "/cards.tmp";
constexpr char BackupPath[] = "/cards.bak";
constexpr size_t MaxStoreBytes = 8192;
constexpr size_t JsonDocumentBytes = 8192;
}

bool CardStore::isValidUid(const String& uid) {
  if (uid.length() != 8 && uid.length() != 14 && uid.length() != 20) {
    return false;
  }
  for (size_t i = 0; i < uid.length(); ++i) {
    const char c = uid[i];
    if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F'))) {
      return false;
    }
  }
  return true;
}

bool CardStore::begin() {
  if (!LittleFS.begin(false)) {
    // A factory-fresh partition is unformatted; format it once instead of staying unavailable.
    Serial.println("Card storage mount failed; formatting filesystem");
    if (!LittleFS.begin(true)) {
      Serial.println("Card storage format failed");
      return false;
    }
  }

  if (!LittleFS.exists(CardsPath) && LittleFS.exists(BackupPath)) {
    if (!LittleFS.rename(BackupPath, CardsPath)) {
      Serial.println("Could not recover card storage backup");
      return false;
    }
  }

  if (!LittleFS.exists(CardsPath)) {
    return persist(cards_);
  }

  File file = LittleFS.open(CardsPath, "r");
  if (!file || file.size() > MaxStoreBytes) {
    Serial.println("Card storage file is missing or exceeds its size limit");
    return false;
  }

  DynamicJsonDocument document(JsonDocumentBytes);
  const DeserializationError error = deserializeJson(document, file);
  file.close();
  if (error) {
    Serial.printf("Card storage JSON is invalid: %s\n", error.c_str());
    return false;
  }
  if (!document["cards"].is<JsonArray>()) {
    Serial.println("Card storage JSON has no cards array");
    return false;
  }

  JsonArray records = document["cards"].as<JsonArray>();
  if (records.size() > Config::MaxCards) {
    Serial.println("Card storage contains more records than supported");
    return false;
  }

  std::vector<CardRecord> loaded;
  for (JsonObject record : records) {
    const char* uidValue = record["uid"];
    const char* nameValue = record["name"];
    if (uidValue == nullptr || nameValue == nullptr || !record["enabled"].is<bool>()) {
      Serial.println("Card storage contains an invalid record");
      return false;
    }

    String uid(uidValue);
    String name(nameValue);
    uid.toUpperCase();
    if (!isValidUid(uid) || name.length() > Config::MaxCardNameLength) {
      Serial.println("Card storage contains an invalid UID or card name");
      return false;
    }
    for (const CardRecord& existing : loaded) {
      if (existing.uid == uid) {
        Serial.println("Card storage contains a duplicate UID");
        return false;
      }
    }
    loaded.push_back({uid, name, record["enabled"].as<bool>()});
  }

  cards_ = loaded;
  LittleFS.remove(BackupPath);
  return true;
}

const std::vector<CardRecord>& CardStore::cards() const {
  return cards_;
}

const CardRecord* CardStore::find(const String& uid) const {
  for (const CardRecord& card : cards_) {
    if (card.uid == uid) {
      return &card;
    }
  }
  return nullptr;
}

StoreResult CardStore::saveCard(const String& uid, const String& name, bool enabled) {
  String normalizedUid(uid);
  normalizedUid.toUpperCase();
  if (!isValidUid(normalizedUid) || name.length() > Config::MaxCardNameLength) {
    return StoreResult::InvalidInput;
  }
  for (size_t i = 0; i < name.length(); ++i) {
    if (static_cast<uint8_t>(name[i]) < 0x20) {
      return StoreResult::InvalidInput;
    }
  }

  std::vector<CardRecord> updated = cards_;
  bool replaced = false;
  for (CardRecord& card : updated) {
    if (card.uid == normalizedUid) {
      card.name = name;
      card.enabled = enabled;
      replaced = true;
      break;
    }
  }
  if (!replaced) {
    if (updated.size() >= Config::MaxCards) {
      return StoreResult::LimitReached;
    }
    updated.push_back({normalizedUid, name, enabled});
  }

  if (!persist(updated)) {
    return StoreResult::StorageFailure;
  }
  cards_ = updated;
  return StoreResult::Success;
}

StoreResult CardStore::deleteCard(const String& uid) {
  std::vector<CardRecord> updated = cards_;
  const auto found = std::find_if(updated.begin(), updated.end(),
                                  [&uid](const CardRecord& card) {
                                    return card.uid == uid;
                                  });
  if (found == updated.end()) {
    return StoreResult::NotFound;
  }
  updated.erase(found);
  if (!persist(updated)) {
    return StoreResult::StorageFailure;
  }
  cards_ = updated;
  return StoreResult::Success;
}

bool CardStore::persist(const std::vector<CardRecord>& cards) const {
  DynamicJsonDocument document(JsonDocumentBytes);
  JsonArray records = document.createNestedArray("cards");
  for (const CardRecord& card : cards) {
    JsonObject record = records.createNestedObject();
    record["uid"] = card.uid;
    record["name"] = card.name;
    record["enabled"] = card.enabled;
  }
  if (document.overflowed() || measureJson(document) > MaxStoreBytes) {
    Serial.println("Card storage limit reached");
    return false;
  }

  LittleFS.remove(TempPath);
  File temp = LittleFS.open(TempPath, "w");
  if (!temp) {
    Serial.println("Could not create temporary card storage file");
    return false;
  }
  const size_t written = serializeJson(document, temp);
  temp.flush();
  temp.close();
  if (written != measureJson(document)) {
    LittleFS.remove(TempPath);
    Serial.println("Could not write complete card storage file");
    return false;
  }

  LittleFS.remove(BackupPath);
  const bool hadOriginal = LittleFS.exists(CardsPath);
  if (hadOriginal && !LittleFS.rename(CardsPath, BackupPath)) {
    LittleFS.remove(TempPath);
    Serial.println("Could not back up card storage file");
    return false;
  }
  if (!LittleFS.rename(TempPath, CardsPath)) {
    if (hadOriginal) {
      LittleFS.rename(BackupPath, CardsPath);
    }
    LittleFS.remove(TempPath);
    Serial.println("Could not replace card storage file");
    return false;
  }
  LittleFS.remove(BackupPath);
  return true;
}
