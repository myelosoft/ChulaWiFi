/*
 * ChulaWiFi - Eduroam
 * Same as Basic, but for the "eduroam" network.
 * "@eduroam.chula.ac.th" is added to the ID automatically.
 *
 * Engineered by Dr. Natthakorn Kasamsumran (NKR), ESID Research Laboratory,
 * Department of Electrical Engineering, Faculty of Engineering, Chulalongkorn University
 * For 2102541 IoT Fundamentals and 2102544 Advanced Embedded Systems
 */
#include <ChulaWiFi.h>

#define CU_ID        "6xxxxxxxxx"      // Student ID / Staff ID
#define CU_PASSWORD  "your_password"   // CUNet password

void setup() {
  Serial.begin(115200);
  delay(1000);
  ChulaWiFi.setDebug(Serial);

  // attempts = 0 -> keep trying until connected
  ChulaWiFi.begin(CU_ID, CU_PASSWORD, CU_EDUROAM, 0);
  ChulaWiFi.printInfo(Serial);
}

void loop() {
  ChulaWiFi.maintain();
}
