#pragma once

#include <Arduino.h>

#if __has_include("secrets.h")
#include "secrets.h"
#endif

#ifndef RFID_SCK_PIN
#define RFID_SCK_PIN 18
#endif

#ifndef RFID_MISO_PIN
#define RFID_MISO_PIN 19
#endif

#ifndef RFID_MOSI_PIN
#define RFID_MOSI_PIN 23
#endif

#ifndef RFID_SS_PIN
#define RFID_SS_PIN 5
#endif

#ifndef RFID_RST_PIN
#define RFID_RST_PIN 22
#endif

#ifndef WIFI_SSID
#define WIFI_SSID ""
#endif

#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD ""
#endif

#ifndef ADMIN_USERNAME
#define ADMIN_USERNAME ""
#endif

#ifndef ADMIN_PASSWORD
#define ADMIN_PASSWORD ""
#endif

namespace Config {
constexpr uint8_t SpiSckPin = RFID_SCK_PIN;
constexpr uint8_t SpiMisoPin = RFID_MISO_PIN;
constexpr uint8_t SpiMosiPin = RFID_MOSI_PIN;
constexpr uint8_t RfidSsPin = RFID_SS_PIN;
constexpr uint8_t RfidRstPin = RFID_RST_PIN;
constexpr uint32_t WifiRetryIntervalMs = 15000;
constexpr uint32_t EnrollmentTimeoutMs = 30000;
constexpr uint32_t ReaderHealthCheckIntervalMs = 5000;
constexpr size_t MaxCards = 50;
constexpr size_t MaxCardNameLength = 32;
}
