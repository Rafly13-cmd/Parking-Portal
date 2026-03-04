#include <Adafruit_Fingerprint.h>
#include <EEPROM.h>

#define EEPROM_SIZE 512
#define BUZZER_PIN 32
#define BUTTON_PIN 19
#define RX_PIN1 16
#define TX_PIN1 17
#define RX_PIN2 4
#define TX_PIN2 13

HardwareSerial mySerial1(1); 
HardwareSerial mySerial2(2);

Adafruit_Fingerprint finger1 = Adafruit_Fingerprint(&mySerial1);
Adafruit_Fingerprint finger2 = Adafruit_Fingerprint(&mySerial2);

void setup() {
  Serial.begin(115200);
  EEPROM.begin(EEPROM_SIZE);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  mySerial1.begin(57600, SERIAL_8N1, RX_PIN1, TX_PIN1);
  mySerial2.begin(57600, SERIAL_8N1, RX_PIN2, TX_PIN2);

  finger1.begin(57600);
  if (finger1.verifyPassword()) {
    Serial.println("Found fingerprint sensor 1!");
  } else {
    Serial.println("Did not find fingerprint sensor 1 :(");
    while (1) { delay(1); }
  }

  // Memulai sensor sidik jari kedua
  finger2.begin(57600);
  delay(5);
  if (finger2.verifyPassword()) {
    Serial.println("Found fingerprint sensor 2!");
  } else {
    Serial.println("Did not find fingerprint sensor 2 :(");
    while (1) { delay(1); }
  }


  // Panggil fungsi reset di setup untuk menghapus semua model sidik jari
  resetAllFingerprints();
}

void loop() {
  // Fungsi loop kosong atau tambahkan kode lainnya di sini
}

void resetAllFingerprints() {
  for (uint8_t id = 1; id <= 255; id++) { // Asumsi ID maksimum adalah 200
    uint8_t p = finger1.deleteModel(id);
    finger2.deleteModel(id);
    if (p == FINGERPRINT_OK) {
      Serial.print("Deleted ID ");
      Serial.println(id);
    } else if (p == FINGERPRINT_PACKETRECIEVEERR) {
      Serial.println("Communication error");
    } else if (p == FINGERPRINT_BADLOCATION) {
      Serial.println("Could not delete in that location");
    } else if (p == FINGERPRINT_FLASHERR) {
      Serial.println("Error writing to flash");
    } else {
      Serial.print("Unknown error: 0x");
      Serial.println(p, HEX);
    }
  }
  Serial.println("All fingerprints deleted.");
}
