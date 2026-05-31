#include <Adafruit_Fingerprint.h>
#include <SoftwareSerial.h>

#define RX_PIN D5 
#define TX_PIN D6 

SoftwareSerial mySerial(RX_PIN, TX_PIN);
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&mySerial);

uint8_t id;

void setup() {
  Serial.begin(115200);
  while (!Serial);  
  delay(100);
  
  Serial.println("\n\n--- Auto-Enroll & Export System ---");

  finger.begin(57600);
  
  if (finger.verifyPassword()) {
    Serial.println("Found fingerprint sensor!");
  } else {
    Serial.println("Did not find fingerprint sensor :(");
    while (1) { delay(1); } 
  }

  finger.getParameters();
}

uint8_t readnumber(void) {
  uint8_t num = 0;
  while (num == 0) {
    while (! Serial.available());
    num = Serial.parseInt();
  }
  return num;
}

void loop() {
  Serial.println("\nReady to enroll a fingerprint!");
  Serial.println("Please type the ID # (from 1 to 127) you want to save this finger as...");
  
  id = readnumber();
  if (id == 0) return;
  
  Serial.print("Enrolling ID #");
  Serial.println(id);
  
  getFingerprintEnroll();
}

uint8_t getFingerprintEnroll() {
  int p = -1;
  Serial.print("Waiting for valid finger to enroll as #"); Serial.println(id);
  
  // Step 1: Image 1
  while (p != FINGERPRINT_OK) {
    p = finger.getImage();
    switch (p) {
      case FINGERPRINT_OK: Serial.println("Image taken"); break;
      case FINGERPRINT_NOFINGER: Serial.print("."); delay(200); break;
      case FINGERPRINT_PACKETRECIEVEERR: Serial.println("Communication error"); break;
      case FINGERPRINT_IMAGEFAIL: Serial.println("Imaging error"); break;
      default: Serial.println("Unknown error"); break;
    }
  }

  p = finger.image2Tz(1);
  if (p != FINGERPRINT_OK) { Serial.println("Failed to convert image."); return p; }
  
  Serial.println("Remove finger");
  delay(2000);
  p = 0;
  while (p != FINGERPRINT_NOFINGER) { p = finger.getImage(); }
  
  Serial.print("ID "); Serial.println(id);
  p = -1;
  Serial.println("Place same finger again");
  
  // Step 2: Image 2
  while (p != FINGERPRINT_OK) {
    p = finger.getImage();
    switch (p) {
      case FINGERPRINT_OK: Serial.println("Image taken"); break;
      case FINGERPRINT_NOFINGER: Serial.print("."); delay(200); break;
      default: Serial.println("Error taking image"); break;
    }
  }

  p = finger.image2Tz(2);
  if (p != FINGERPRINT_OK) { Serial.println("Failed to convert second image."); return p; }
  
  // Step 3 & 4: Create and Store
  Serial.println("Creating model...");
  p = finger.createModel();
  if (p != FINGERPRINT_OK) { Serial.println("Fingerprints did not match"); return p; }   
  
  Serial.print("ID "); Serial.println(id);
  p = finger.storeModel(id);
  if (p == FINGERPRINT_OK) {
    Serial.println("Stored successfully!");
    
    // --- NEW: AUTO EXPORT IMMEDIATELY AFTER SAVING ---
    delay(100);
    downloadFingerprintTemplate(id);
    
  } else {
    Serial.println("Failed to store");
    return p;
  }
  
  return true;
}

// --- V3 EXTRACTION LOGIC ---
void printHex(int num) {
  if (num < 0x10) { Serial.print("0"); }
  Serial.print(num, HEX);
}

uint8_t downloadFingerprintTemplate(uint16_t export_id) {
  Serial.println("\n--- AUTO-EXPORTING TO SYSTEM ---");
  
  uint8_t p = finger.loadModel(export_id);
  if (p != FINGERPRINT_OK) return p;

  while(mySerial.available()) { mySerial.read(); }
  delay(10); 

  p = finger.getModel();
  if (p != FINGERPRINT_OK) return p;

  int numPackets = 512 / finger.packet_len; 
  int bytesPerPacket = finger.packet_len + 11; 
  int totalBytes = numPackets * bytesPerPacket;

  uint8_t bytesReceived[totalBytes]; 
  memset(bytesReceived, 0xff, totalBytes);

  uint32_t starttime = millis();
  int i = 0;
  
  while (i < totalBytes && (millis() - starttime) < 1000) {
      if (mySerial.available()) {
          bytesReceived[i++] = mySerial.read();
      }
  }
  
  if (i < totalBytes) {
    Serial.println("Export Failed: Buffer drop.");
    return FINGERPRINT_PACKETRECIEVEERR;
  }

  uint8_t fingerTemplate[512];
  int templateIdx = 0;
  
  for (int packet = 0; packet < numPackets; packet++) {
      int packetStartOffset = packet * bytesPerPacket;
      if (bytesReceived[packetStartOffset] != 0xEF || bytesReceived[packetStartOffset + 1] != 0x01) {
         Serial.println("Export Failed: Header misalignment.");
         return FINGERPRINT_PACKETRECIEVEERR;
      }
      for (int j = 0; j < finger.packet_len; j++) {
          fingerTemplate[templateIdx++] = bytesReceived[packetStartOffset + 9 + j];
      }
  }

  Serial.print("=== TEMPLATE DATA FOR ID #"); Serial.print(export_id); Serial.println(" ===");
  for (int k = 0; k < 512; ++k) {
    Serial.print("0x"); 
    printHex(fingerTemplate[k]); 
    if ((k + 1) % 16 != 0) { Serial.print(", "); }
    if ((k + 1) % 16 == 0) { Serial.println(); }
  }
  Serial.println("=====================================");

  return FINGERPRINT_OK;
}