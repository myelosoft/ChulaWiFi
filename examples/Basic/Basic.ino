/*
 * ChulaWiFi - Basic
 * Connects the ESP32 to ChulaWiFi and keeps the connection alive.
 *
 * 1. Put your Student ID / Staff ID and CUNet password below.
 * 2. Upload, then open the Serial Monitor at 115200 baud.
 *
 * Engineered by Dr. Natthakorn Kasamsumran (NKR), ESID Research Laboratory,
 * Department of Electrical Engineering, Faculty of Engineering, Chulalongkorn University
 * For 2102541 IoT Fundamentals, 2102447 Electronics Engineering Laboratory,
 * 2102544 Advanced Embedded Systems and 2102643 Mechatronics for Electrical Engineering
 */
#include <ChulaWiFi.h>

#define CU_ID        "6xxxxxxxxx"      // Student ID / Staff ID
#define CU_PASSWORD  "your_password"   // CUNet password

void setup() {
  Serial.begin(115200);
  delay(1000);
  ChulaWiFi.setDebug(Serial);          // show progress in the Serial Monitor

  if (ChulaWiFi.begin(CU_ID, CU_PASSWORD)) {
    ChulaWiFi.printInfo(Serial);
  } else {
    Serial.printf("Not connected: %s\n", ChulaWiFi.reasonText(ChulaWiFi.lastReason()));
  }
}

void loop() {
  ChulaWiFi.maintain();                // reconnects automatically if the link drops

  // --- your code here ---
}
