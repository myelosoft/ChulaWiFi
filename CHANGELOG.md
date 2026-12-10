# Changelog / ประวัติเวอร์ชัน

## 2.0.2 (2026-12-10)
- Credits: "Engineered by Dr. Natthakorn Kasamsumran (NKR)", ESID Research Laboratory,
  Department of Electrical Engineering, Faculty of Engineering, Chulalongkorn University.
- Course note: 2102541 IoT Fundamentals, 2102447 Electronics Engineering Laboratory,
  2102544 Advanced Embedded Systems and 2102643 Mechatronics for Electrical Engineering.
- Hardware test results in the code and README:
  esp32 core 4.0.0 (ESP-IDF v6.1.1) and 3.3.12 (ESP-IDF v5.5.5), examples Basic, Eduroam and HttpGet, all OK.
- README in English and Thai; first GitHub release.

## 2.0.1 (2026-12-10)
- HttpGet example prints the real body size. `HTTPClient::getSize()` is -1 when the server
  sends the body in chunks; the example now reads the body and counts it.
- HttpGet prints the error text when the request fails.

## 2.0.0 (2026-12-09)
- Bundles the ESP-IDF internal TLS 1.0-1.2 EAP client (`src/cu_eap_tls`).
  Works with the stock esp32 core 3.3.x and 4.0.x from the Boards Manager; no rebuilt core needed.
- `begin()` retries (default 3 attempts, 0 = forever) and stops at once on a rejected login (reason 23).
- `tlsInfo()` and `printInfo()` show where the TLS client comes from.
- New example Eduroam.

## 1.x
- Needed a rebuilt ESP32 core (`build_cu_libs.sh`) or the *cu-eap-tls* Tools menu option.
