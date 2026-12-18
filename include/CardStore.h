#pragma once

#include <Arduino.h>
#include <vector>

struct CardRecord {
  String uid;
  String name;
  bool enabled;
};

enum class StoreResult {
  Success,
  InvalidInput,
  LimitReached,
  NotFound,
  StorageFailure
};

class CardStore {
 public:
  static bool isValidUid(const String& uid);

  bool begin();
  const std::vector<CardRecord>& cards() const;
  const CardRecord* find(const String& uid) const;
  StoreResult saveCard(const String& uid, const String& name, bool enabled);
  StoreResult deleteCard(const String& uid);

 private:
  bool persist(const std::vector<CardRecord>& cards) const;
  std::vector<CardRecord> cards_;
};
