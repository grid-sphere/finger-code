#include <Adafruit_Fingerprint.h>
#include <SoftwareSerial.h>

// Define the pins based on your ESP8266 setup
#define RX_PIN D5 // Yellow wire
#define TX_PIN D6 // Green wire

SoftwareSerial mySerial(RX_PIN, TX_PIN);
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&mySerial);

void setup() {
  Serial.begin(115200);
  while (!Serial);
  delay(100);
  
  Serial.println("\n\n--- Fingerprint Template Extractor V3 ---");

  finger.begin(57600);
  
  if (finger.verifyPassword()) {
    Serial.println("Found fingerprint sensor!");
  } else {
    Serial.println("Did not find fingerprint sensor :(");
    while (1) { delay(1); }
  }

  // LET'S CHECK THE REAL COUNT!
  finger.getParameters();
  finger.getTemplateCount();
  Serial.print("TOTAL FINGERPRINTS SAVED IN SENSOR: ");
  Serial.println(finger.templateCount);

  if (finger.templateCount == 0) {
    Serial.println("Your sensor is completely empty! You need to enroll prints first.");
    while (1) { delay(1); }
  }

  Serial.println("\nStarting extraction in 3 seconds. Start your Python script now!");
  delay(3000);

  // Scan the first 10 slots
  for (int fingerID = 1; fingerID <= 10; fingerID++) {
    downloadFingerprintTemplate(fingerID);
    delay(200); // Give sensor breathing room
  }
  
  Serial.println("\n--- EXTRACTION COMPLETE ---");
}

void loop() {}

void printHex(int num) {
  if (num < 0x10) { Serial.print("0"); }
  Serial.print(num, HEX);
}

uint8_t downloadFingerprintTemplate(uint16_t id) {
  Serial.println("\n------------------------------------");
  Serial.print("Attempting to load ID #"); Serial.println(id);
  
  uint8_t p = finger.loadModel(id);
  if (p != FINGERPRINT_OK) {
    Serial.println("Empty or invalid ID. Skipping.");
    return p;
  }
  Serial.print("Template "); Serial.print(id); Serial.println(" loaded successfully.");

  // Clear serial buffer completely before asking for data
  while(mySerial.available()) { mySerial.read(); }
  delay(10); 

  p = finger.getModel();
  if (p != FINGERPRINT_OK) {
    Serial.println("Error requesting model transfer.");
    return p;
  }
  Serial.print("Transferring Template "); Serial.println(id);

  int numPackets = 512 / finger.packet_len; 
  int bytesPerPacket = finger.packet_len + 11; 
  int totalBytes = numPackets * bytesPerPacket;

  uint8_t bytesReceived[totalBytes]; 
  memset(bytesReceived, 0xff, totalBytes);

  uint32_t starttime = millis();
  int i = 0;
  
  // TIGHT LOOP: No delays, no yields. Capture the data instantly.
  while (i < totalBytes && (millis() - starttime) < 1000) {
      if (mySerial.available()) {
          bytesReceived[i++] = mySerial.read();
      }
  }
  
  if (i < totalBytes) {
    Serial.print("Error: Buffer drop. Received "); Serial.print(i);
    Serial.print(" of "); Serial.println(totalBytes);
    return FINGERPRINT_PACKETRECIEVEERR;
  }

  uint8_t fingerTemplate[512];
  int templateIdx = 0;
  
  for (int packet = 0; packet < numPackets; packet++) {
      int packetStartOffset = packet * bytesPerPacket;
      
      // Verify the packet header actually lines up to ensure no corruption
      if (bytesReceived[packetStartOffset] != 0xEF || bytesReceived[packetStartOffset + 1] != 0x01) {
         Serial.println("CRITICAL ERROR: Packet header misalignment detected! Data corrupted.");
         return FINGERPRINT_PACKETRECIEVEERR;
      }
      
      for (int j = 0; j < finger.packet_len; j++) {
          fingerTemplate[templateIdx++] = bytesReceived[packetStartOffset + 9 + j];
      }
  }

  Serial.print("=== TEMPLATE DATA FOR ID #"); Serial.print(id); Serial.println(" ===");
  for (int k = 0; k < 512; ++k) {
    Serial.print("0x"); 
    printHex(fingerTemplate[k]); 
    if ((k + 1) % 16 != 0) { Serial.print(", "); }
    if ((k + 1) % 16 == 0) { Serial.println(); }
  }
  Serial.println("=====================================");

  return FINGERPRINT_OK;
}