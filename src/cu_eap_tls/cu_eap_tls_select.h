/*
 * ChulaWiFi - legacy EAP TLS client selector
 *
 * Engineered by Dr. Natthakorn Kasamsumran (NKR)
 * Embedded Systems and IC Design (ESID) Research Laboratory,
 * Department of Electrical Engineering, Faculty of Engineering, Chulalongkorn University
 *
 * The ESP32 Arduino core 3.x/4.x (Boards Manager) does EAP-PEAP with the mbedTLS client,
 * which only speaks TLS 1.2+. The ChulaWiFi RADIUS server needs TLS 1.0.
 * This folder holds the ESP-IDF wpa_supplicant *internal* TLS client (TLS 1.0-1.2),
 * the same code ESP-IDF uses when CONFIG_ESP_WIFI_MBEDTLS_TLS_CLIENT is off. Because the
 * Arduino build links library object files before the core libraries, these objects
 * take the place of the stock tls_mbedtls.c.obj. Nothing in the core is modified.
 *
 * Exactly one copy is compiled: the one that matches the installed core's ESP-IDF.
 * Define CU_EAP_TLS_DISABLE (e.g. in build_opt.h) to turn the bundle off.
 */
#pragma once
#include "sdkconfig.h"
#if __has_include("esp_idf_version.h")
#include "esp_idf_version.h"
#endif

#define CU_EAP_TLS_USE_IDF55 0
#define CU_EAP_TLS_USE_IDF61 0

#if defined(CONFIG_ESP_WIFI_ENTERPRISE_SUPPORT) && defined(CONFIG_ESP_WIFI_MBEDTLS_TLS_CLIENT) \
    && !defined(CONFIG_ESP_WIFI_EAP_TLS1_3) && !defined(CU_EAP_TLS_DISABLE) && defined(ESP_IDF_VERSION_MAJOR)
  #if ESP_IDF_VERSION_MAJOR == 5 && ESP_IDF_VERSION_MINOR == 5
    #undef  CU_EAP_TLS_USE_IDF55
    #define CU_EAP_TLS_USE_IDF55 1        /* Arduino-ESP32 core 3.3.x */
  #elif ESP_IDF_VERSION_MAJOR == 6 && ESP_IDF_VERSION_MINOR == 1
    #undef  CU_EAP_TLS_USE_IDF61
    #define CU_EAP_TLS_USE_IDF61 1        /* Arduino-ESP32 core 4.0.x */
  #endif
#endif

#define CU_EAP_TLS_BUNDLED (CU_EAP_TLS_USE_IDF55 || CU_EAP_TLS_USE_IDF61)
