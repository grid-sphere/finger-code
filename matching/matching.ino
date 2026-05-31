#include <Adafruit_Fingerprint.h>
#include <SoftwareSerial.h>

// Define the pins based on your setup
#define RX_PIN D5 // Yellow wire (Sensor TX)
#define TX_PIN D6 // Green wire (Sensor RX)

SoftwareSerial mySerial(RX_PIN, TX_PIN);
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&mySerial);

void setup() {
  Serial.begin(115200);
  while (!Serial);  // Wait for Serial Monitor
  delay(100);
  
  Serial.println("\n\nFingerprint Matching Test");

  // Set the data rate for the sensor serial port
  finger.begin(57600);
  
  if (finger.verifyPassword()) {
    Serial.println("Found fingerprint sensor!");
  } else {
    Serial.println("Did not find fingerprint sensor :(");
    while (1) { delay(1); } // Halt program if sensor is not found
  }

  // Print sensor parameters (with the packet_len fix!)
  finger.getParameters();
  Serial.print(F("Capacity: ")); Serial.println(finger.capacity);
  Serial.print(F("Packet len: ")); Serial.println(finger.packet_len);

  Serial.println("\n------------------------------------");
  Serial.println("Waiting for a valid finger to match...");
}

void loop() {
  getFingerprintID();
  delay(50); // Add a small delay so we don't spam the sensor too fast
}

// Core matching function
uint8_t getFingerprintID() {
  // Step 1: Take an image
  uint8_t p = finger.getImage();
  if (p != FINGERPRINT_OK) return p; // If no finger is detected, just return and keep waiting

  // Step 2: Convert the image
  p = finger.image2Tz();
  if (p != FINGERPRINT_OK) {
    Serial.println("Image too messy to convert.");
    return p;
  }

  // Step 3: Search the sensor's database for a match
  p = finger.fingerSearch();
  if (p == FINGERPRINT_OK) {
    Serial.println("\n--- MATCH FOUND! ---");
  } else if (p == FINGERPRINT_NOTFOUND) {
    Serial.println("\nDid not find a match in the database.");
    return p;
  } else {
    Serial.println("\nError searching database.");
    return p;
  }

  // Step 4: If a match is found, print the ID and the confidence score
  Serial.print("Matched ID #"); Serial.println(finger.fingerID);
  Serial.print("Confidence score: "); Serial.println(finger.confidence);
  Serial.println("------------------------------------");

  return finger.fingerID;
}