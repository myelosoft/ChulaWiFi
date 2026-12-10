/*
 * ChulaWiFi - HttpGet
 * Connects to ChulaWiFi, then downloads a web page every 30 seconds.
 *
 * Engineered by Dr. Natthakorn Kasamsumran (NKR), ESID Research Laboratory,
 * Department of Electrical Engineering, Faculty of Engineering, Chulalongkorn University
 * For 2102541 IoT Fundamentals, 2102447 Electronics Engineering Laboratory,
 * 2102544 Advanced Embedded Systems and 2102643 Mechatronics for Electrical Engineering
 */
#include <ChulaWiFi.h>
#include <HTTPClient.h>

#define CU_ID        "6xxxxxxxxx"      // Student ID / Staff ID
#define CU_PASSWORD  "your_password"   // CUNet password

void setup() {
  Serial.begin(115200);
  delay(1000);
  ChulaWiFi.setDebug(Serial);
  ChulaWiFi.begin(CU_ID, CU_PASSWORD, CU_CHULAWIFI, 0);   // keep trying until connected
  ChulaWiFi.printInfo(Serial);
}

void loop() {
  ChulaWiFi.maintain();

  static uint32_t last = 0;
  if (ChulaWiFi.isConnected() && (last == 0 || millis() - last > 30000)) {
    last = millis();
    HTTPClient http;
    http.begin("http://example.com/");
    int code = http.GET();
    if (code > 0) {
      // read the body: getSize() is -1 when the server sends it in chunks
      String body = http.getString();
      Serial.printf("HTTP %d, %u bytes\n", code, (unsigned)body.length());
    } else {
      Serial.printf("HTTP error: %s\n", http.errorToString(code).c_str());
    }
    http.end();
  }
}
