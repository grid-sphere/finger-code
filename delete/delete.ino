#include <Adafruit_Fingerprint.h>

// ================= ESP32 UART2 PINS =================
// Sensor TX -> ESP32 RX2 (GPIO16)
// Sensor RX -> ESP32 TX2 (GPIO17)

HardwareSerial mySerial(2);

Adafruit_Fingerprint finger = Adafruit_Fingerprint(&mySerial);

void setup() {

  Serial.begin(115200);
  delay(1000);

  Serial.println("\n\n--- ESP32 Fingerprint Memory Wipe Tool ---");

  // ================= START SENSOR =================
  mySerial.begin(57600, SERIAL_8N1, 16, 17);

  finger.begin(57600);

  // ================= VERIFY SENSOR =================
  if (finger.verifyPassword()) {

    Serial.println("✅ Fingerprint sensor detected!");

  } else {

    Serial.println("❌ Fingerprint sensor NOT found!");
    Serial.println("Check wiring.");

    while (1) {
      delay(1);
    }
  }

  Serial.println("\n------------------------------------------------");
  Serial.println("WARNING: This will permanently delete ALL saved");
  Serial.println("fingerprints from sensor memory.");
  Serial.println("------------------------------------------------");

  Serial.println("\nType Y and press ENTER in Serial Monitor...");
}

void loop() {

  // Wait for Serial input
  if (Serial.available()) {

    char incomingChar = Serial.read();

    // Confirm erase
    if (incomingChar == 'Y' || incomingChar == 'y') {

      Serial.println("\n🗑️ Wiping fingerprint database...");

      uint8_t result = finger.emptyDatabase();

      if (result == FINGERPRINT_OK) {

        Serial.println("✅ SUCCESS: All fingerprints deleted!");

      } else {

        Serial.println("❌ ERROR: Failed to erase memory.");
        Serial.print("Error code: ");
        Serial.println(result);
      }

      Serial.println("\nSystem halted.");

      while (1) {
        delay(1);
      }
    }
  }
}