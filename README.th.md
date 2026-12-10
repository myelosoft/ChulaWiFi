# ChulaWiFi — ESP32 Arduino library

[English](README.md) | **ภาษาไทย**

ต่อ ESP32 เข้า **ChulaWiFi** หรือ **eduroam** ของจุฬาลงกรณ์มหาวิทยาลัย
(WPA2-Enterprise, PEAP + MSCHAPv2) โดยใช้ ESP32 core จาก Boards Manager ของ Arduino IDE ได้ทันที
ไม่ต้อง build core ใหม่ ไม่ต้องรันสคริปต์ แค่เพิ่ม library ใส่รหัส CUNet แล้วอัปโหลด

Engineered by **Dr. Natthakorn Kasamsumran (NKR)**
Embedded Systems and IC Design (ESID) Research Laboratory,
Department of Electrical Engineering, Faculty of Engineering, Chulalongkorn University

![ESP32 ต่อ ChulaWiFi ด้วย esp32 core 4.0.0](docs/images/serial-core-4.0.0-httpget.png)

## ที่มา

library นี้ทำขึ้นสำหรับรายวิชา **2102541 IoT Fundamentals,** **2102447 Electronics Engineering Laboratory,** **2102544 Advanced Embedded Systems** และ **2102643 Mechatronics for Electrical Engineering** ซึ่งนิสิตทุกคนต้องให้ ESP32 ต่อ Wi-Fi ของมหาวิทยาลัยได้

โน้ตบุ๊กต่อได้ปกติ แต่ ESP32 ที่ใช้ Arduino core รุ่นปัจจุบัน login ไม่ผ่านเลย
หลุดด้วย reason 2 (`AUTH_EXPIRE`) หรือ 204 (`HANDSHAKE_TIMEOUT`) วนไปเรื่อย ๆ

![ก่อนใช้ library: core เดิม login ไม่ผ่าน](docs/images/serial-before.png)

สาเหตุคือ RADIUS server ของมหาวิทยาลัยสร้าง PEAP tunnel ด้วย **TLS 1.0**
(บน Linux จึงต้องตั้ง `phase1-auth-flags 32` และ `SECLEVEL=0`)
แต่ ESP32 Arduino core 3.x และ 4.x ใช้ mbedTLS ทำ tunnel นี้ ซึ่ง mbedTLS 3 รองรับแค่ TLS 1.2 ขึ้นไป

## บทความ

เบื้องหลังการทำ library นี้ พร้อมผลทดสอบ บน Medium:

- ภาษาไทย: [ESP32 กับ ChulaWiFi ทำไมถึงเชื่อมต่อ WiFi ไม่ได้ แล้วเราแก้ไขได้อย่างไร?](https://nachod.medium.com/esp32-%E0%B8%81%E0%B8%B1%E0%B8%9A-chulawifi-%E0%B8%97%E0%B8%B3%E0%B9%84%E0%B8%A1%E0%B8%96%E0%B8%B6%E0%B8%87%E0%B9%80%E0%B8%8A%E0%B8%B7%E0%B9%88%E0%B8%AD%E0%B8%A1%E0%B8%95%E0%B9%88%E0%B8%AD-wifi-%E0%B9%84%E0%B8%A1%E0%B9%88%E0%B9%84%E0%B8%94%E0%B9%89-%E0%B9%81%E0%B8%A5%E0%B9%89%E0%B8%A7%E0%B9%80%E0%B8%A3%E0%B8%B2%E0%B9%81%E0%B8%81%E0%B9%89%E0%B9%84%E0%B8%82%E0%B9%84%E0%B8%94%E0%B9%89%E0%B8%AD%E0%B8%A2%E0%B9%88%E0%B8%B2%E0%B8%87%E0%B9%84%E0%B8%A3-f16dfbbe24d3)
- ภาษาอังกฤษ: [ESP32 and ChulaWiFi: Why won't it connect to Wi-Fi, and how can we fix it?](https://nachod.medium.com/esp32-and-chulawifi-why-wont-it-connect-to-wi-fi-and-how-can-we-fix-it-d450ad9f8599)
- บทความที่เกี่ยวข้อง: [เชื่อมต่อ ChulaWiFi และ eduroam บน Linux ง่าย ๆ ด้วยสคริปต์เดียว](https://nachod.medium.com/%E0%B9%80%E0%B8%8A%E0%B8%B7%E0%B9%88%E0%B8%AD%E0%B8%A1%E0%B8%95%E0%B9%88%E0%B8%AD-chulawifi-%E0%B9%81%E0%B8%A5%E0%B8%B0-eduroam-%E0%B8%9A%E0%B8%99-linux-%E0%B8%87%E0%B9%88%E0%B8%B2%E0%B8%A2-%E0%B9%86-%E0%B8%94%E0%B9%89%E0%B8%A7%E0%B8%A2%E0%B8%AA%E0%B8%84%E0%B8%A3%E0%B8%B4%E0%B8%9B%E0%B8%95%E0%B9%8C%E0%B9%80%E0%B8%94%E0%B8%B5%E0%B8%A2%E0%B8%A7-998eef253107)

## เริ่มใช้งาน

1. Arduino IDE → **Boards Manager** → ติดตั้ง **esp32 by Espressif Systems** เวอร์ชัน 4.0.x หรือ 3.3.x
2. ดาวน์โหลด `ChulaWiFi.zip` จาก [Releases](../../releases) (หรือ *Code → Download ZIP*)
3. **Sketch → Include Library → Add .ZIP Library…** → เลือกไฟล์ zip
4. **File → Examples → ChulaWiFi → Basic**
5. ใส่รหัสนิสิต/บุคลากร และรหัสผ่าน CUNet อัปโหลด แล้วเปิด Serial Monitor ที่ 115200 baud

ใน Serial Monitor ต้องเห็นบรรทัดนี้:

```
EAP TLS client     : TLS 1.0-1.2, bundled in ChulaWiFi (ESP-IDF 6.1 code)
```

## วิธีใช้

```cpp
#include <ChulaWiFi.h>

void setup() {
  Serial.begin(115200);
  ChulaWiFi.setDebug(Serial);                       // แสดงความคืบหน้า (ไม่ใส่ก็ได้)
  ChulaWiFi.begin("6xxxxxxxxx", "your_password");   // ChulaWiFi
}

void loop() {
  ChulaWiFi.maintain();                             // หลุดแล้วต่อใหม่ให้เอง
}
```

| คำสั่ง | ความหมาย |
|---|---|
| `begin(id, pass)` | ต่อ ChulaWiFi ลองสูงสุด 3 ครั้ง คืน `true` เมื่อได้ IP |
| `begin(id, pass, CU_EDUROAM)` | ต่อ eduroam (เติม `@eduroam.chula.ac.th` ให้เอง) |
| `begin(id, pass, CU_CHULAWIFI, 0)` | ลองต่อไปเรื่อย ๆ จนกว่าจะได้ |
| `maintain()` | ใส่ใน `loop()` เพื่อต่อใหม่อัตโนมัติ |
| `isConnected()` | ต่ออยู่หรือไม่ |
| `lastReason()`, `reasonText(r)` | สาเหตุที่หลุดล่าสุดและความหมาย |
| `printInfo(Serial)` | เวอร์ชัน core, TLS client, IP, gateway, DNS, RSSI |
| `legacyTlsAvailable()` | firmware มี TLS 1.0 สำหรับ EAP หรือไม่ |
| `disconnect()` | ตัดการเชื่อมต่อ |

ตัวอย่างที่มีให้: **Basic**, **Eduroam**, **HttpGet**

## เวอร์ชันที่ใช้ได้และผลทดสอบ

| ESP32 Arduino core | ESP-IDF | TLS 1.0 มาจาก | ทดสอบบนบอร์ดจริง |
|---|---|---|---|
| 4.0.0 | v6.1.1 | library นี้ | Basic, Eduroam, HttpGet: ผ่าน |
| 3.3.12 | v5.5.5 | library นี้ | Basic, Eduroam, HttpGet: ผ่าน |
| 3.3.13 | v5.5 | library นี้ | คอมไพล์ผ่าน |
| 2.0.x | v4.4 | ตัว core เอง | – |
| core ที่ build เองแบบเปิด internal TLS client | | ตัว core เอง (library ปิดส่วนของตัวเองให้) | – |
| เวอร์ชันอื่น | | ไม่มี: ขึ้น warning ตอนคอมไพล์ และ `printInfo` แสดง *NOT available* | – |

บอร์ดที่คอมไพล์ผ่าน: ESP32, ESP32-S3, ESP32-C3 (ESP32 ใช้ได้เฉพาะคลื่น 2.4 GHz)

| core 4.0.0, eduroam | core 3.3.12, ChulaWiFi |
|---|---|
| ![eduroam บน core 4.0.0](docs/images/serial-core-4.0.0-eduroam.png) | ![ChulaWiFi บน core 3.3.12](docs/images/serial-core-3.3.12-httpget.png) |

## หลักการทำงาน

![หลักการทำงาน](docs/images/how-it-works.png)

โฟลเดอร์ `src/cu_eap_tls/` มี **internal TLS client** (TLS 1.0–1.2) ของ wpa_supplicant ใน ESP-IDF
ซึ่งเป็นโค้ดเดียวกับที่ ESP-IDF ใช้เมื่อปิด `CONFIG_ESP_WIFI_MBEDTLS_TLS_CLIENT`
ตอน link Arduino จะใช้ object ของ library ก่อนไลบรารีของ core จึงใช้ตัวนี้แทน `tls_mbedtls.c.obj` ของ core
ส่วนอื่นของ supplicant ใน core (PEAP, MSCHAPv2, crypto) ใช้ตามเดิม

- มีโค้ดสองชุด สำหรับ ESP-IDF 5.5 (core 3.3.x) และ ESP-IDF 6.1 (core 4.0.x) คอมไพล์เฉพาะชุดที่ตรงกับ core ที่ติดตั้ง
- ค่าตั้งการคอมไพล์ทุกตัวนำมาจากค่าที่ core นั้นใช้ build จริง ต่างกันเพียงข้อเดียวคือเปิด internal TLS client
- firmware เล็กลงประมาณ 12 KB เมื่อเทียบกับ mbedTLS client
- ถ้าต้องการปิด ให้สร้างไฟล์ `build_opt.h` ในโฟลเดอร์ sketch แล้วใส่ `-DCU_EAP_TLS_DISABLE`

## แก้ปัญหา

| อาการ | สาเหตุ / วิธีแก้ |
|---|---|
| `EAP TLS client : NOT available` | เวอร์ชัน core ไม่รองรับ ให้ใช้ esp32 core 4.0.x หรือ 3.3.x |
| reason 23 | ID หรือรหัสผ่านผิด |
| reason 201 | ไม่เจอสัญญาณ (ESP32 ใช้ได้เฉพาะ 2.4 GHz) |
| reason 2 / 204 วนซ้ำ ทั้งที่ TLS ขึ้น *available* | เปิด issue พร้อมแนบ log จาก Serial Monitor |
| link error `multiple definition of tls_...` | ยังเปิดชุด *cu-eap-tls* เดิมอยู่ ให้ตั้ง *Tools → EAP TLS client* เป็น *Stock* หรือถอดออก |

## ข้อควรระวังด้านความปลอดภัย

- ไม่ตรวจใบรับรองของ server เหมือน `cu_wifi.sh` AP ปลอมจึงอาจดักรหัส CUNet ได้
- รหัสผ่านอยู่ใน sketch แบบ plain text อย่าเผยแพร่ sketch ที่ใส่รหัสจริง

## สำหรับผู้ดูแล: รองรับ core เวอร์ชันใหม่

`extras/gen_bundle.py` สร้างชุด source จาก ESP-IDF เวอร์ชันที่ core นั้นใช้
(ดูได้จาก `versions.txt` ในแพ็กเกจ `esp32-libs` ของ core)

```bash
git clone --depth 1 -b <idf-tag> https://github.com/espressif/esp-idf.git
python3 extras/gen_bundle.py esp-idf/components/wpa_supplicant idf62 "v6.2.x" src/cu_eap_tls
```

จากนั้นเพิ่มเงื่อนไขเวอร์ชันใน `src/cu_eap_tls/cu_eap_tls_select.h` และ `tlsInfo()` ใน `src/ChulaWiFi.cpp`

## License

- โค้ดและตัวอย่างของ ChulaWiFi: MIT License ดู [LICENSE](LICENSE)
- `src/cu_eap_tls/**/src/`: wpa_supplicant / hostapd สัญญาอนุญาตแบบ BSD ดู [`src/cu_eap_tls/LICENSE-wpa_supplicant.txt`](src/cu_eap_tls/LICENSE-wpa_supplicant.txt)
- `src/cu_eap_tls/**/esp_supplicant/`: Espressif Systems, Apache-2.0 (ระบุไว้ในแต่ละไฟล์)

ประวัติเวอร์ชัน: [CHANGELOG.md](CHANGELOG.md)
