# ChulaWiFi — ESP32 Arduino library

**English** | [ภาษาไทย](README.th.md)

Connect an ESP32 to **ChulaWiFi** or **eduroam** at Chulalongkorn University
(WPA2-Enterprise, PEAP + MSCHAPv2) with the ESP32 core from the Arduino Boards Manager.
No rebuilt core, no install scripts: add the library, fill in your CUNet ID and password, upload.

Engineered by **Dr. Natthakorn Kasamsumran (NKR)**
Embedded Systems and IC Design (ESID) Research Laboratory,
Department of Electrical Engineering, Faculty of Engineering, Chulalongkorn University

![ESP32 on ChulaWiFi with esp32 core 4.0.0](docs/images/serial-core-4.0.0-httpget.png)

## Why this library exists

The library was made for the courses **2102541 IoT Fundamentals,** **2102447 Electronics Engineering Laboratory,** **2102544 Advanced Embedded Systems** and **2102643 Mechatronics for Electrical Engineering**, where every student needs an ESP32 on the campus Wi-Fi.

A laptop connects fine, but an ESP32 with the current Arduino core never gets through the login:
it keeps disconnecting with reason 2 (`AUTH_EXPIRE`) or 204 (`HANDSHAKE_TIMEOUT`).

![Before: the stock core never finishes the login](docs/images/serial-before.png)

The university RADIUS server builds the PEAP tunnel with **TLS 1.0**. Linux needs
`phase1-auth-flags 32` and `SECLEVEL=0` for the same reason. The ESP32 Arduino core 3.x and 4.x
use mbedTLS for this tunnel, and mbedTLS 3 only speaks TLS 1.2 and newer.

## Articles

The full story behind the library, with test results, on Medium:

- English: [ESP32 and ChulaWiFi: Why won't it connect to Wi-Fi, and how can we fix it?](https://nachod.medium.com/esp32-and-chulawifi-why-wont-it-connect-to-wi-fi-and-how-can-we-fix-it-d450ad9f8599)
- Thai: [ESP32 กับ ChulaWiFi ทำไมถึงเชื่อมต่อ WiFi ไม่ได้ แล้วเราแก้ไขได้อย่างไร?](https://nachod.medium.com/esp32-%E0%B8%81%E0%B8%B1%E0%B8%9A-chulawifi-%E0%B8%97%E0%B8%B3%E0%B9%84%E0%B8%A1%E0%B8%96%E0%B8%B6%E0%B8%87%E0%B9%80%E0%B8%8A%E0%B8%B7%E0%B9%88%E0%B8%AD%E0%B8%A1%E0%B8%95%E0%B9%88%E0%B8%AD-wifi-%E0%B9%84%E0%B8%A1%E0%B9%88%E0%B9%84%E0%B8%94%E0%B9%89-%E0%B9%81%E0%B8%A5%E0%B9%89%E0%B8%A7%E0%B9%80%E0%B8%A3%E0%B8%B2%E0%B9%81%E0%B8%81%E0%B9%89%E0%B9%84%E0%B8%82%E0%B9%84%E0%B8%94%E0%B9%89%E0%B8%AD%E0%B8%A2%E0%B9%88%E0%B8%B2%E0%B8%87%E0%B9%84%E0%B8%A3-f16dfbbe24d3)
- Related, Thai: [เชื่อมต่อ ChulaWiFi และ eduroam บน Linux ง่าย ๆ ด้วยสคริปต์เดียว](https://nachod.medium.com/%E0%B9%80%E0%B8%8A%E0%B8%B7%E0%B9%88%E0%B8%AD%E0%B8%A1%E0%B8%95%E0%B9%88%E0%B8%AD-chulawifi-%E0%B9%81%E0%B8%A5%E0%B8%B0-eduroam-%E0%B8%9A%E0%B8%99-linux-%E0%B8%87%E0%B9%88%E0%B8%B2%E0%B8%A2-%E0%B9%86-%E0%B8%94%E0%B9%89%E0%B8%A7%E0%B8%A2%E0%B8%AA%E0%B8%84%E0%B8%A3%E0%B8%B4%E0%B8%9B%E0%B8%95%E0%B9%8C%E0%B9%80%E0%B8%94%E0%B8%B5%E0%B8%A2%E0%B8%A7-998eef253107) (connecting a Linux computer with one script)

## Quick start

1. Arduino IDE → **Boards Manager** → install **esp32 by Espressif Systems** 4.0.x or 3.3.x
2. Download `ChulaWiFi.zip` from [Releases](../../releases) (or *Code → Download ZIP*)
3. **Sketch → Include Library → Add .ZIP Library…** → choose the zip
4. **File → Examples → ChulaWiFi → Basic**
5. Put in your Student ID / Staff ID and CUNet password, upload, open the Serial Monitor at 115200 baud

The Serial Monitor must show:

```
EAP TLS client     : TLS 1.0-1.2, bundled in ChulaWiFi (ESP-IDF 6.1 code)
```

## Usage

```cpp
#include <ChulaWiFi.h>

void setup() {
  Serial.begin(115200);
  ChulaWiFi.setDebug(Serial);                       // optional: progress messages
  ChulaWiFi.begin("6xxxxxxxxx", "your_password");   // ChulaWiFi
}

void loop() {
  ChulaWiFi.maintain();                             // reconnects when the link drops
}
```

| Call | What it does |
|---|---|
| `begin(id, pass)` | Connect to ChulaWiFi, up to 3 attempts. `true` once an IP is assigned |
| `begin(id, pass, CU_EDUROAM)` | Connect to eduroam (`@eduroam.chula.ac.th` is added for you) |
| `begin(id, pass, CU_CHULAWIFI, 0)` | Keep trying until connected |
| `maintain()` | Put in `loop()` for automatic reconnect |
| `isConnected()` | Connected or not |
| `lastReason()`, `reasonText(r)` | Last disconnect reason and its meaning |
| `printInfo(Serial)` | Core version, TLS client, IP, gateway, DNS, RSSI |
| `legacyTlsAvailable()` | Whether the firmware has a TLS 1.0 EAP client |
| `disconnect()` | Disconnect |

Examples: **Basic**, **Eduroam**, **HttpGet**.

## Compatibility and test results

| ESP32 Arduino core | ESP-IDF | TLS 1.0 client from | Tested on hardware |
|---|---|---|---|
| 4.0.0 | v6.1.1 | this library | Basic, Eduroam, HttpGet: OK |
| 3.3.12 | v5.5.5 | this library | Basic, Eduroam, HttpGet: OK |
| 3.3.13 | v5.5 | this library | compiles |
| 2.0.x | v4.4 | the core itself | – |
| self-built core with the internal TLS client | | the core itself (library steps aside) | – |
| other versions | | none: compile warning, `printInfo` shows *NOT available* | – |

Compile-tested boards: ESP32, ESP32-S3, ESP32-C3. The ESP32 radio is 2.4 GHz only.

| Core 4.0.0, eduroam | Core 3.3.12, ChulaWiFi |
|---|---|
| ![eduroam on core 4.0.0](docs/images/serial-core-4.0.0-eduroam.png) | ![ChulaWiFi on core 3.3.12](docs/images/serial-core-3.3.12-httpget.png) |

## How it works

![How it works](docs/images/how-it-works.png)

`src/cu_eap_tls/` holds the ESP-IDF wpa_supplicant **internal TLS client** (TLS 1.0–1.2):
the same code ESP-IDF builds when `CONFIG_ESP_WIFI_MBEDTLS_TLS_CLIENT` is off.
The Arduino build links library object files before the core libraries, so these objects take
the place of the core's `tls_mbedtls.c.obj`. The rest of the core's supplicant (PEAP, MSCHAPv2,
crypto) is used unchanged.

- Two copies are included, for ESP-IDF 5.5 (core 3.3.x) and ESP-IDF 6.1 (core 4.0.x).
  Only the copy that matches the installed core is compiled.
- Every compile setting is taken from that core's own build configuration, with one change:
  the internal TLS client is on.
- The firmware gets about 12 KB smaller than with the mbedTLS client.
- To turn the bundled client off, put `-DCU_EAP_TLS_DISABLE` in a `build_opt.h` file in the sketch folder.

## Troubleshooting

| Symptom | Cause / fix |
|---|---|
| `EAP TLS client : NOT available` | Unsupported core version: use esp32 core 4.0.x or 3.3.x |
| reason 23 | Wrong ID or password |
| reason 201 | No signal (the ESP32 is 2.4 GHz only) |
| reason 2 / 204 again and again, but TLS shows *available* | Please open an issue with the Serial Monitor log |
| link error `multiple definition of tls_...` | An older ChulaWiFi setup (the *cu-eap-tls* Tools menu) is still on: set *Tools → EAP TLS client* to *Stock* or remove it |

## Security notes

- Like `cu_wifi.sh`, the server certificate is not checked, so a fake access point could capture the CUNet password.
- The password is stored in the sketch as plain text. Do not publish sketches that contain a real password.

## For maintainers: a new core version

`extras/gen_bundle.py` creates the source set from the ESP-IDF version a core uses
(see `versions.txt` in that core's `esp32-libs` package):

```bash
git clone --depth 1 -b <idf-tag> https://github.com/espressif/esp-idf.git
python3 extras/gen_bundle.py esp-idf/components/wpa_supplicant idf62 "v6.2.x" src/cu_eap_tls
```

Then add the version case to `src/cu_eap_tls/cu_eap_tls_select.h` and `tlsInfo()` in `src/ChulaWiFi.cpp`.

## License

- ChulaWiFi code and examples: MIT License, see [LICENSE](LICENSE)
- `src/cu_eap_tls/**/src/`: wpa_supplicant / hostapd, BSD license, see [`src/cu_eap_tls/LICENSE-wpa_supplicant.txt`](src/cu_eap_tls/LICENSE-wpa_supplicant.txt)
- `src/cu_eap_tls/**/esp_supplicant/`: Espressif Systems, Apache-2.0 (stated in each file)

Version history: [CHANGELOG.md](CHANGELOG.md)
