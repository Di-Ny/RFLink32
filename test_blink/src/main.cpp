#include <Arduino.h>
#include <LittleFS.h>

// Test progressif pour identifier le problème de boot sur ESP32-C3

void setup() {
  Serial.begin(115200);
  delay(2000); // Wait for USB CDC

  Serial.println("=== ESP32-C3 RFLink Debug Test ===");
  Serial.println("Step 1: Serial OK");

  // Test LittleFS - c'est souvent le coupable
  Serial.print("Step 2: Mounting LittleFS... ");
  if (!LittleFS.begin(false)) {
    Serial.print("Mount failed, formatting... ");
    LittleFS.format();
    if (!LittleFS.begin(true)) {
      Serial.println("FORMAT FAILED!");
    } else {
      Serial.println("Format OK");
    }
  } else {
    Serial.println("OK");
  }

  Serial.println("Step 3: Setup complete!");
}

void loop() {
  Serial.println("Loop running...");
  delay(2000);
}
