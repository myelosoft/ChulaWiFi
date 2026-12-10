/*
 * ChulaWiFi - connect an ESP32 to ChulaWiFi / eduroam (Chulalongkorn University)
 *
 * Engineered by Dr. Natthakorn Kasamsumran (NKR)
 * Embedded Systems and IC Design (ESID) Research Laboratory,
 * Department of Electrical Engineering, Faculty of Engineering, Chulalongkorn University
 *
 * Made for the courses 2102541 IoT Fundamentals, 2102447 Electronics Engineering Laboratory,
 * 2102544 Advanced Embedded Systems and 2102643 Mechatronics for Electrical Engineering,
 * so that students can put their ESP32 boards on the campus Wi-Fi.
 *
 * Same settings as cu_wifi.sh (NetworkManager):
 *   WPA2-Enterprise, PEAP + MSCHAPv2, TLS 1.0 allowed, no CA certificate check.
 *
 * The ChulaWiFi RADIUS server needs TLS 1.0. The stock ESP32 core 3.x/4.x only does
 * TLS 1.2+, so this library carries the ESP-IDF internal TLS 1.0-1.2 client (src/cu_eap_tls)
 * and links it automatically. Works with the core from the Boards Manager as it is:
 *   - esp32 core 4.0.x (ESP-IDF 6.1)  : bundled TLS client
 *   - esp32 core 3.3.x (ESP-IDF 5.5)  : bundled TLS client
 *   - esp32 core 2.0.x (ESP-IDF 4.4)  : the core itself still has TLS 1.0
 * ChulaWiFi.legacyTlsAvailable() / printInfo() show what is in use.
 *
 * Tested on hardware (ESP32 dev board, ChulaWiFi and eduroam, December 2026):
 *   core 3.3.12 / ESP-IDF v5.5.5 : Basic, Eduroam, HttpGet (HTTP 200) - OK
 *   core 4.0.0  / ESP-IDF v6.1.1 : Basic, Eduroam, HttpGet (HTTP 200) - OK
 * Compile-tested: ESP32, ESP32-S3, ESP32-C3 (core 4.0.0); ESP32 (core 3.3.13).
 *
 * Version history
 *   2.0.2  Credits ("Engineered by"), course note, hardware test results; GitHub release.
 *   2.0.1  HttpGet example prints the real body size (getSize() is -1 for chunked replies).
 *   2.0.0  Bundles the TLS 1.0-1.2 EAP client: works with the stock core 3.3.x / 4.0.x,
 *          no rebuilt core needed. begin() retries and stops on a rejected login.
 *   1.x    Needed a rebuilt ESP32 core (build_cu_libs.sh) or the cu-eap-tls Tools menu.
 */
#pragma once
#include <Arduino.h>
#include <WiFi.h>

#define CHULAWIFI_VERSION "2.0.2"

enum cu_network_t {
  CU_CHULAWIFI = 0,   // SSID "ChulaWiFi", identity = Student ID / Staff ID
  CU_EDUROAM   = 1    // SSID "eduroam",   identity = ID@eduroam.chula.ac.th (added automatically)
};

class ChulaWiFiClass {
public:
  // Connect. Tries up to `attempts` times (0 = keep trying forever), each up to timeoutMs.
  // Stops early when the server rejects the ID/password. Returns true once an IP is assigned.
  bool begin(const char *id, const char *password,
             cu_network_t network = CU_CHULAWIFI, uint8_t attempts = 3, uint32_t timeoutMs = 45000);

  // One connection attempt with the stored ID/password.
  bool connect(uint32_t timeoutMs = 45000);

  // Call in loop(): reconnects when the link was lost (at most every retryMs).
  void maintain(uint32_t retryMs = 10000);

  void disconnect();
  bool isConnected() const { return WiFi.status() == WL_CONNECTED; }

  // true when the firmware contains a TLS 1.0-capable EAP client (needed by ChulaWiFi).
  static bool legacyTlsAvailable();
  // Where that TLS client comes from (text for humans).
  static const char *tlsInfo();

  // Last Wi-Fi disconnect reason (0 = none) and a readable text for it.
  uint8_t lastReason() const { return _lastReason; }
  static const char *reasonText(uint8_t reason);

  // Progress messages, e.g. ChulaWiFi.setDebug(Serial);
  void setDebug(Print &out) { _dbg = &out; }
  void printInfo(Print &out);

  const char *ssid() const { return _ssid; }
  const String &identity() const { return _identity; }

private:
  static void _onEvent(WiFiEvent_t event, WiFiEventInfo_t info);
  String _identity;
  String _password;
  const char *_ssid = "ChulaWiFi";
  Print *_dbg = nullptr;
  volatile uint8_t _lastReason = 0;
  bool _eventHooked = false;
  uint32_t _lastTry = 0;
  uint32_t _timeoutMs = 45000;
};

extern ChulaWiFiClass ChulaWiFi;
