/*
 * ChulaWiFi - connect an ESP32 to ChulaWiFi / eduroam (Chulalongkorn University)
 *
 * Engineered by Dr. Natthakorn Kasamsumran (NKR)
 * Embedded Systems and IC Design (ESID) Research Laboratory,
 * Department of Electrical Engineering, Faculty of Engineering, Chulalongkorn University
 */
#include "ChulaWiFi.h"
#include "sdkconfig.h"
#include "esp_wifi.h"
#include "cu_eap_tls/cu_eap_tls_select.h"
#if __has_include("esp_arduino_version.h")
#include "esp_arduino_version.h"
#endif

#if defined(ESP_IDF_VERSION_MAJOR) && ESP_IDF_VERSION_MAJOR >= 5
  // ---------- core 3.x / 4.x (ESP-IDF 5.x / 6.x) ----------
  #include "esp_eap_client.h"
  #define CU_SET_IDENTITY(p, l)    esp_eap_client_set_identity((const uint8_t *)(p), (l))
  #define CU_SET_USERNAME(p, l)    esp_eap_client_set_username((const uint8_t *)(p), (l))
  #define CU_SET_PASSWORD(p, l)    esp_eap_client_set_password((const uint8_t *)(p), (l))
  #define CU_NO_TIME_CHECK(b)      esp_eap_client_set_disable_time_check(b)
  #define CU_EAP_ENABLE()          esp_wifi_sta_enterprise_enable()
  #define CU_EAP_DISABLE()         esp_wifi_sta_enterprise_disable()
  // The internal TLS 1.0-1.2 client defines tlsv1_client_init(); the stock mbedTLS one
  // does not. A weak reference tells at run time which one is in the firmware.
  extern "C" void *tlsv1_client_init(void) __attribute__((weak));
  #define CU_LEGACY_TLS_OK (tlsv1_client_init != nullptr)
  #if !CU_EAP_TLS_BUNDLED && defined(CONFIG_ESP_WIFI_MBEDTLS_TLS_CLIENT)
    #warning "ChulaWiFi: no TLS 1.0 EAP client for this ESP32 core version. Use esp32 core 3.3.x or 4.0.x (Boards Manager)."
  #endif
#else
  // ---------- core 2.0.x (ESP-IDF 4.4) ----------
  #include "esp_wpa2.h"
  #define CU_SET_IDENTITY(p, l)    esp_wifi_sta_wpa2_ent_set_identity((const uint8_t *)(p), (l))
  #define CU_SET_USERNAME(p, l)    esp_wifi_sta_wpa2_ent_set_username((const uint8_t *)(p), (l))
  #define CU_SET_PASSWORD(p, l)    esp_wifi_sta_wpa2_ent_set_password((const uint8_t *)(p), (l))
  #define CU_NO_TIME_CHECK(b)      esp_wifi_sta_wpa2_ent_set_disable_time_check(b)
  #define CU_EAP_ENABLE()          esp_wifi_sta_wpa2_ent_enable()
  #define CU_EAP_DISABLE()         esp_wifi_sta_wpa2_ent_disable()
  #if defined(CONFIG_MBEDTLS_SSL_PROTO_TLS1)
    #define CU_LEGACY_TLS_OK 1
  #else
    #define CU_LEGACY_TLS_OK 0
  #endif
#endif

static const char *const CU_EDUROAM_REALM = "@eduroam.chula.ac.th";

ChulaWiFiClass ChulaWiFi;

bool ChulaWiFiClass::legacyTlsAvailable() {
  return CU_LEGACY_TLS_OK;
}

const char *ChulaWiFiClass::tlsInfo() {
#if CU_EAP_TLS_USE_IDF55
  return "TLS 1.0-1.2, bundled in ChulaWiFi (ESP-IDF 5.5 code)";
#elif CU_EAP_TLS_USE_IDF61
  return "TLS 1.0-1.2, bundled in ChulaWiFi (ESP-IDF 6.1 code)";
#else
  if (!legacyTlsAvailable()) return "NOT available (TLS 1.2+ only) - see ChulaWiFi README";
  #if defined(ESP_IDF_VERSION_MAJOR) && ESP_IDF_VERSION_MAJOR >= 5
  return "TLS 1.0-1.2, from the ESP32 core (rebuilt core)";
  #else
  return "TLS 1.0-1.2, from the ESP32 core 2.x";
  #endif
#endif
}

const char *ChulaWiFiClass::reasonText(uint8_t r) {
  switch (r) {
    case 0:   return "none";
    case 2:   return "AUTH_EXPIRE (EAP/TLS did not finish)";
    case 8:   return "ASSOC_LEAVE (disconnected by us)";
    case 15:  return "4WAY_HANDSHAKE_TIMEOUT";
    case 23:  return "802_1X_AUTH_FAILED (wrong ID or password?)";
    case 201: return "NO_AP_FOUND (no 2.4 GHz signal?)";
    case 202: return "AUTH_FAIL";
    case 204: return "HANDSHAKE_TIMEOUT (EAP/TLS did not finish)";
    default:  return "see wifi_err_reason_t";
  }
}

void ChulaWiFiClass::_onEvent(WiFiEvent_t event, WiFiEventInfo_t info) {
  if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
    ChulaWiFi._lastReason = info.wifi_sta_disconnected.reason;
    if (ChulaWiFi._dbg) {
      ChulaWiFi._dbg->printf("\n[ChulaWiFi] disconnected, reason %u %s\n",
                             (unsigned)ChulaWiFi._lastReason, reasonText(ChulaWiFi._lastReason));
    }
  } else if (event == ARDUINO_EVENT_WIFI_STA_CONNECTED) {
    if (ChulaWiFi._dbg) ChulaWiFi._dbg->println("\n[ChulaWiFi] login OK, waiting for an IP address");
  }
}

bool ChulaWiFiClass::begin(const char *id, const char *password, cu_network_t network,
                           uint8_t attempts, uint32_t timeoutMs) {
  _identity = id ? id : "";
  _identity.trim();
  _password = password ? password : "";
  _timeoutMs = timeoutMs;

  if (network == CU_EDUROAM) {
    _ssid = "eduroam";
    if (_identity.indexOf('@') < 0) _identity += CU_EDUROAM_REALM;
  } else {
    _ssid = "ChulaWiFi";
  }

  if (!_eventHooked) {
    WiFi.onEvent(_onEvent);
    _eventHooked = true;
  }

  if (_dbg) {
    _dbg->printf("[ChulaWiFi] library %s, EAP TLS: %s\n", CHULAWIFI_VERSION, tlsInfo());
    if (!legacyTlsAvailable()) {
      _dbg->println("[ChulaWiFi] This ESP32 core cannot do TLS 1.0, so ChulaWiFi will not log in.");
      _dbg->println("[ChulaWiFi] Install esp32 core 3.3.x or 4.0.x in the Boards Manager.");
    }
  }

  for (uint8_t n = 1; attempts == 0 || n <= attempts; n++) {
    if (connect(timeoutMs)) return true;
    if (_lastReason == 23) {
      if (_dbg) _dbg->println("[ChulaWiFi] The server rejected the login: check the ID and password.");
      return false;
    }
    if (attempts == 0 || n < attempts) {
      if (_dbg) _dbg->println("[ChulaWiFi] retry in 5 s");
      delay(5000);
    }
  }
  return false;
}

bool ChulaWiFiClass::connect(uint32_t timeoutMs) {
  if (_identity.length() == 0 || _password.length() == 0) {
    if (_dbg) _dbg->println("[ChulaWiFi] ID or password is empty");
    return false;
  }

  WiFi.disconnect(true);          // stop and clear any previous attempt
  delay(300);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);           // keep the radio awake during the EAP exchange

  if (_dbg) _dbg->printf("[ChulaWiFi] connecting to %s as %s ", _ssid, _identity.c_str());

  // PEAP: outer identity + inner MSCHAPv2 user/password, no CA check (same as cu_wifi.sh)
  CU_SET_IDENTITY(_identity.c_str(), _identity.length());
  CU_SET_USERNAME(_identity.c_str(), _identity.length());
  CU_SET_PASSWORD(_password.c_str(), _password.length());
  CU_NO_TIME_CHECK(true);
  CU_EAP_ENABLE();

  WiFi.begin(_ssid);              // no passphrase -> uses the enterprise settings above

  _lastReason = 0;
  _lastTry = millis();
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - start > timeoutMs) {
      if (_dbg) _dbg->println("\n[ChulaWiFi] timeout");
      return false;
    }
    if (_lastReason == 23) return false;   // login rejected, waiting does not help
    delay(500);
    if (_dbg) _dbg->print('.');
  }
  if (_dbg) _dbg->printf("\n[ChulaWiFi] connected, IP %s\n", WiFi.localIP().toString().c_str());
  return true;
}

void ChulaWiFiClass::maintain(uint32_t retryMs) {
  if (isConnected() || _identity.length() == 0) return;
  if (millis() - _lastTry < retryMs) return;
  if (_dbg) _dbg->println("[ChulaWiFi] link lost, reconnecting");
  connect(_timeoutMs);
  _lastTry = millis();
}

void ChulaWiFiClass::disconnect() {
  WiFi.disconnect(true);
  CU_EAP_DISABLE();
}

void ChulaWiFiClass::printInfo(Print &out) {
  out.printf("ChulaWiFi library  : %s\n", CHULAWIFI_VERSION);
#ifdef ESP_ARDUINO_VERSION_STR
  out.printf("ESP32 Arduino core : %s\n", ESP_ARDUINO_VERSION_STR);
#endif
  out.printf("ESP-IDF            : %s\n", esp_get_idf_version());
  out.printf("EAP TLS client     : %s\n", tlsInfo());
  out.printf("SSID / identity    : %s / %s\n", _ssid, _identity.c_str());
  if (isConnected()) {
    out.printf("IP / gateway       : %s / %s\n", WiFi.localIP().toString().c_str(),
               WiFi.gatewayIP().toString().c_str());
    out.printf("DNS                : %s\n", WiFi.dnsIP().toString().c_str());
    out.printf("RSSI               : %d dBm\n", (int)WiFi.RSSI());
  }
  out.printf("MAC                : %s\n", WiFi.macAddress().c_str());
}
