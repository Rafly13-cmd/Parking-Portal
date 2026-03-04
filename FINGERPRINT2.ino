#include <ESP32Servo.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>
#include <Adafruit_Fingerprint.h>
#include <EEPROM.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

int address = 0; // Alamat EEPROM
byte value; // Nilai byte dari EEPROM
int nilai = 0; // Variabel nilai
uint8_t id; // Variabel ID sidik jari

#define RX_PIN1 16
#define TX_PIN1 17
#define RX_PIN2 13
#define TX_PIN2 4

#define TRIGGER_PIN 26 // Pin trigger untuk sensor ultrasonik
#define ECHO_PIN 27    // Pin echo untuk sensor ultrasonik
#define TRIGGER_PIN_2 2 // Pin trigger untuk sensor ultrasonik
#define ECHO_PIN_2 15  

long duration; // Variabel untuk durasi gelombang ultrasonik
int distance;  // Variabel untuk jarak yang diukur

HardwareSerial mySerial1(1); 
HardwareSerial mySerial2(2);

Adafruit_Fingerprint finger1 = Adafruit_Fingerprint(&mySerial1);
Adafruit_Fingerprint finger2 = Adafruit_Fingerprint(&mySerial2);

const char *ssid = "KipliSlayer"; // Nama SSID WiFi
const char *password = "satu2345"; // Password WiFi

const char* serverUrl = "http://192.168.1.4:5000/checking";

LiquidCrystal_I2C lcd(0x27, 20, 4);

Servo myServo;
int servoPin = 25;


int buzzer = 32; // Pin untuk buzzer
int buttonEnroll = 18; // Pin untuk tombol enroll (pendaftaran)
int buttonDelete = 19; // Pin untuk tombol delete (penghapusan)

void setup() {
  Serial.begin(115200);

  pinMode(buzzer, OUTPUT); 
  pinMode(buttonEnroll, INPUT_PULLUP);
  pinMode(buttonDelete, INPUT_PULLUP);
  digitalWrite(buzzer, HIGH); 

  pinMode(TRIGGER_PIN, OUTPUT); // Sets the trigPin as an Output
  pinMode(ECHO_PIN, INPUT);

   pinMode(TRIGGER_PIN_2, OUTPUT); // Sets the trigPin as an Output
  pinMode(ECHO_PIN_2, INPUT);

  setupWiFi();
  setupFingerPrint();
  setupLCD();
  setupServo();
}

void setupFingerPrint() {
  mySerial1.begin(57600, SERIAL_8N1, RX_PIN1, TX_PIN1);
  mySerial2.begin(57600, SERIAL_8N1, RX_PIN2, TX_PIN2);

  finger1.begin(57600);
  if (finger1.verifyPassword()) {
    Serial.println("Found fingerprint sensor 1!");
  } else {
    Serial.println("Did not find fingerprint sensor 1 :(");
    while (1) { delay(1); }
  }
  finger2.begin(57600);
  if (finger2.verifyPassword()) {
    Serial.println("Found fingerprint sensor 2!");
  } else {
    Serial.println("Did not find fingerprint sensor 2 :(");
    while (1) { delay(1); }
  }

  // Menghitung jumlah template sidik jari yang tersimpan di sensor pertama
  finger1.getTemplateCount();
  Serial.print("Sensor 1 contains "); Serial.print(finger1.templateCount); Serial.println(" templates");

  // Menghitung jumlah template sidik jari yang tersimpan di sensor kedua
  finger2.getTemplateCount();
  Serial.print("Sensor 2 contains "); Serial.print(finger2.templateCount); Serial.println(" templates");

  EEPROM.begin(512); // Memulai EEPROM dengan ukuran 512 byte

}

void setupWiFi() {
  Serial.println();
  Serial.println("******************************************************");
  Serial.print("Connecting to ");
  Serial.println(ssid);

  WiFi.begin(ssid, password); // Memulai koneksi WiFi

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("WiFi connected");
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());
}

void setupLCD() {
  // Inisialisasi LCD
  lcd.init(); // Memulai LCD
  lcd.backlight(); // Menyalakan lampu latar LCD

  // Menampilkan pesan pada LCD
  lcd.setCursor(0, 0); // Mengatur cursor pada baris pertama kolom pertama
  lcd.print("Selamat Datang"); // Menampilkan pesan

  lcd.setCursor(0, 1); // Mengatur cursor pada baris kedua kolom pertama
  lcd.print("di FTI"); // Menampilkan pesan

  lcd.setCursor(0, 2); // Mengatur cursor pada baris ketiga kolom pertama
  lcd.print("Jumlah Slot Parkir"); // Menampilkan pesan

  lcd.setCursor(0, 3); // Mengatur cursor pada baris keempat kolom pertama
  lcd.print("100/100"); // Menampilkan pesan
}

void refreshLCD() {
  HTTPClient http;
  http.begin("http://192.168.1.4:5000/slot"); // Memulai koneksi HTTP ke URL server

  // Mengirim request GET
  int httpResponseCode = http.GET();

  // Memeriksa respon dari server
  if (httpResponseCode > 0) {
    String response = http.getString();
    
    Serial.print("HTTP Response code: ");
    Serial.println(httpResponseCode);
    Serial.print("Response: ");
    Serial.println(response);
    
    // Parse the JSON response
    StaticJsonDocument<200> responseDoc;
    DeserializationError error = deserializeJson(responseDoc, response);
    if (error) {
      Serial.print("Failed to parse response: ");
      Serial.println(error.c_str());
      return;
    }

    int code = responseDoc["code"];
    bool status = responseDoc["status"];
    int slot_parkir = responseDoc["slot_parkir"];

    Serial.print("Slot Parkir: ");
    Serial.println(slot_parkir);

    lcd.clear();
    lcd.setCursor(0, 0); // Mengatur cursor pada baris pertama kolom pertama
    lcd.print("Selamat Datang"); // Menampilkan pesan

    lcd.setCursor(0, 1); // Mengatur cursor pada baris kedua kolom pertama
    lcd.print("di FTI"); // Menampilkan pesan

    lcd.setCursor(0, 2); // Mengatur cursor pada baris ketiga kolom pertama
    lcd.print("Jumlah Slot Parkir"); // Menampilkan pesan

    lcd.setCursor(0, 3); // Mengatur cursor pada baris keempat kolom pertama
    lcd.print(String(slot_parkir) + "/100"); 
    
  } else {
    Serial.print("Error code: ");
    Serial.println(httpResponseCode);
  }

  
}

void setupServo(){
  ESP32PWM::allocateTimer(0);
	ESP32PWM::allocateTimer(1);
	ESP32PWM::allocateTimer(2);
	ESP32PWM::allocateTimer(3);
  myServo.setPeriodHertz(50);    // standard 50 hz servo
	myServo.attach(servoPin, 1000, 2000); // attaches the servo on pin 18 to the servo object
  myServo.write(0);
}

void loop() {
  // put your main code here, to run repeatedly:
  // Memeriksa sidik jari dengan sensor pertama
  checkFingerprintID(finger1, 1);
    delay(50); 
    // Memeriksa sidik jari dengan sensor kedua
    checkFingerprintID(finger2, 2);
    delay(50); 

  // Jika tombol enroll ditekan
  if (digitalRead(buttonEnroll) == LOW) {

    lcd.clear();
    lcd.setCursor(0, 1); 
    lcd.print("Sedang Mendaftar");

    lcd.setCursor(0, 2);
    lcd.print("Mohon menunggu ..."); 

    value = EEPROM.read(1); // Membaca nilai dari EEPROM
    id = value + 1; // Mengatur ID baru
    getFingerprintEnroll(finger1, id); // Enroll sidik jari pada sensor pertama
    getFingerprintEnroll(finger2, id); // Enroll sidik jari pada sensor kedua
    EEPROM.write(1, id); // Menyimpan ID ke EEPROM
    EEPROM.commit(); // Mengkomit perubahan EEPROM
    delay(1000);
    refreshLCD();
  }


  // Jika tombol delete ditekan
  if (digitalRead(buttonDelete) == LOW) {
    lcd.clear();
    lcd.setCursor(0, 1); 
    lcd.print("Sedang Menghapus");

    lcd.setCursor(0, 2);
    lcd.print("Mohon menunggu ..."); 
    value = EEPROM.read(1); // Membaca nilai dari EEPROM
    id = value; // Mengatur ID yang akan dihapus
    deleteFingerprint(finger1, id); // Menghapus sidik jari pada sensor pertama
    deleteFingerprint(finger2, id); // Menghapus sidik jari pada sensor kedua
    EEPROM.write(1, id - 1); // Menyimpan ID baru ke EEPROM
    EEPROM.commit(); // Mengkomit perubahan EEPROM
    delay(1000);
    refreshLCD();
  }
}

int getDistance(int ultrasonic_id) {
  int distance = 0;
  if (ultrasonic_id == 1) {
    digitalWrite(TRIGGER_PIN, LOW);
    delayMicroseconds(2);
    // Sets the trigPin on HIGH state for 10 micro seconds
    digitalWrite(TRIGGER_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIGGER_PIN, LOW);
  
    // Reads the echoPin, returns the sound wave travel time in microseconds
    duration = pulseIn(ECHO_PIN, HIGH);
  } else {
    digitalWrite(TRIGGER_PIN_2, LOW);
    delayMicroseconds(2);
    // Sets the trigPin on HIGH state for 10 micro seconds
    digitalWrite(TRIGGER_PIN_2, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIGGER_PIN_2, LOW);
  
    // Reads the echoPin, returns the sound wave travel time in microseconds
    duration = pulseIn(ECHO_PIN_2, HIGH);
  }
  
  
  // Calculate the distance
  distance = duration * 0.034/2;
  
  // Convert to inches
  
  // Prints the distance in the Serial Monitor
  Serial.print("Distance (cm): ");
  Serial.println(distance);

  return distance;
}

uint8_t checkFingerprintID(Adafruit_Fingerprint &sensor, int sensor_id) {
  uint8_t p = sensor.getImage(); // Mengambil gambar sidik jari
  switch (p) {
    case FINGERPRINT_OK:
      Serial.println("Image taken");
      break;
    case FINGERPRINT_NOFINGER:
      return p;
    case FINGERPRINT_PACKETRECIEVEERR:
      Serial.println("Communication error");
      return p;
    case FINGERPRINT_IMAGEFAIL:
      Serial.println("Imaging error");
      return p;
    default:
      Serial.println("Unknown error");
      return p;
  }

  p = sensor.image2Tz(); // Mengkonversi gambar ke template
  switch (p) {
    case FINGERPRINT_OK:
      Serial.println("Image converted");
      break;
    case FINGERPRINT_IMAGEMESS:
      Serial.println("Image too messy");
      return p;
    case FINGERPRINT_PACKETRECIEVEERR:
      Serial.println("Communication error");
      return p;
    case FINGERPRINT_FEATUREFAIL:
      Serial.println("Could not find fingerprint features");
      return p;
    case FINGERPRINT_INVALIDIMAGE:
      Serial.println("Could not find fingerprint features");
      return p;
    default:
      Serial.println("Unknown error");
      return p;
  }

  p = sensor.fingerSearch(); // Mencari template yang cocok
  if (p == FINGERPRINT_OK) {
    // Buzzer menyala saat sidik jari cocok
    digitalWrite(buzzer, HIGH);
    delay(100);
    digitalWrite(buzzer, LOW);
    delay(100);
    digitalWrite(buzzer, HIGH);
    delay(100);
    digitalWrite(buzzer, LOW);
  

    Serial.println("Found a print match");
    Serial.print("FINGERPRINT_ID: ");
    Serial.println(sensor.fingerID);

    checkFinger(sensor.fingerID, sensor_id);

  } else if (p == FINGERPRINT_PACKETRECIEVEERR) {
    Serial.println("Communication error");
    return p;
  } else if (p == FINGERPRINT_NOTFOUND) {
    // Buzzer menyala saat tidak ada sidik jari yang cocok
    digitalWrite(buzzer, HIGH);
    delay(1000);
    digitalWrite(buzzer, LOW);

    Serial.println("Did not find a match");
    return p;
  } else {
    Serial.println("Unknown error");
    return p;
  }

  Serial.print("Found ID #"); Serial.print(sensor.fingerID);
  Serial.print(" with confidence of "); Serial.println(sensor.confidence);

  return sensor.fingerID;
}

uint8_t deleteFingerprint(Adafruit_Fingerprint &sensor, uint8_t id) {
  uint8_t p = -1;

  p = sensor.deleteModel(id); // Menghapus model sidik jari

  if (p == FINGERPRINT_OK) {
    Serial.println("Akses Diterima");
    // Buzzer menyala saat sidik jari berhasil dihapus
    digitalWrite(buzzer, HIGH);
    delay(100);
    digitalWrite(buzzer, LOW);
    delay(100);
    digitalWrite(buzzer, HIGH);
    delay(100);
    digitalWrite(buzzer, LOW);

    Serial.println("Deleted!");
    Serial.print("DELETED_ID: ");
    Serial.println(id);
  } else if (p == FINGERPRINT_PACKETRECIEVEERR) {
    Serial.println("Communication error");
  } else if (p == FINGERPRINT_BADLOCATION) {
    Serial.println("Could not delete in that location");
  } else if (p == FINGERPRINT_FLASHERR) {
    Serial.println("Error writing to flash");
  } else {
    Serial.print("Unknown error: 0x"); Serial.println(p, HEX);
  }

  return p;
}

uint8_t getFingerprintEnroll(Adafruit_Fingerprint &sensor, uint8_t id) {
  int p = -1;
  digitalWrite(buzzer, HIGH); // Menyalakan buzzer
  delay(100);
  digitalWrite(buzzer, LOW); // Mematikan buzzer
  delay(100);
  Serial.print("Waiting for valid finger to enroll as #"); Serial.println(id);
  while (p != FINGERPRINT_OK) {
    p = sensor.getImage(); // Mengambil gambar sidik jari
    switch (p) {
      case FINGERPRINT_OK:
        Serial.println("Image taken");
        break;
      case FINGERPRINT_NOFINGER:
        Serial.println(".");
        break;
      case FINGERPRINT_PACKETRECIEVEERR:
        Serial.println("Communication error");
        break;
      case FINGERPRINT_IMAGEFAIL:
        Serial.println("Imaging error");
        break;
      default:
        Serial.println("Unknown error");
        break;
    }
  }

  p = sensor.image2Tz(1); // Mengkonversi gambar ke template
  switch (p) {
    case FINGERPRINT_OK:
      Serial.println("Image converted");
      break;
    case FINGERPRINT_IMAGEMESS:
      Serial.println("Image too messy");
      return p;
    case FINGERPRINT_PACKETRECIEVEERR:
      Serial.println("Communication error");
      return p;
    case FINGERPRINT_FEATUREFAIL:
      Serial.println("Could not find fingerprint features");
      return p;
    case FINGERPRINT_INVALIDIMAGE:
      Serial.println("Could not find fingerprint features");
      return p;
    default:
      Serial.println("Unknown error");
      return p;
  }

  Serial.println("Remove finger");
  delay(2000);
  p = 0;
  while (p != FINGERPRINT_NOFINGER) {
    p = sensor.getImage(); // Menunggu jari dilepas
  }
  Serial.print("ID "); Serial.println(id);
  p = -1;
  digitalWrite(buzzer, HIGH); // Mematikan buzzer
  delay(100);
  digitalWrite(buzzer, LOW); // Menyalakan buzzer
  delay(100);

  Serial.println("Place same finger again");
  while (p != FINGERPRINT_OK) {
    p = sensor.getImage(); // Mengambil gambar sidik jari
    switch (p) {
      case FINGERPRINT_OK:
        Serial.println("Image taken");
        break;
      case FINGERPRINT_NOFINGER:
        Serial.print(".");
        break;
      case FINGERPRINT_PACKETRECIEVEERR:
        Serial.println("Communication error");
        break;
      case FINGERPRINT_IMAGEFAIL:
        Serial.println("Imaging error");
        break;
      default:
        Serial.println("Unknown error");
        break;
    }
  }

  p = sensor.image2Tz(2); // Mengkonversi gambar ke template
  switch (p) {
    case FINGERPRINT_OK:
      Serial.println("Image converted");
      break;
    case FINGERPRINT_IMAGEMESS:
      Serial.println("Image too messy");
      return p;
    case FINGERPRINT_PACKETRECIEVEERR:
      Serial.println("Communication error");
      return p;
    case FINGERPRINT_FEATUREFAIL:
      Serial.println("Could not find fingerprint features");
      return p;
    case FINGERPRINT_INVALIDIMAGE:
      Serial.println("Could not find fingerprint features");
      return p;
    default:
      Serial.println("Unknown error");
      return p;
  }

  Serial.print("Creating model for #"); Serial.println(id);

  p = sensor.createModel(); // Membuat model sidik jari
  if (p == FINGERPRINT_OK) {
    Serial.println("Prints matched!");
  } else if (p == FINGERPRINT_PACKETRECIEVEERR) {
    Serial.println("Communication error");
    return p;
  } else if (p == FINGERPRINT_ENROLLMISMATCH) {
    Serial.println("Fingerprints did not match");
    return p;
  } else {
    Serial.println("Unknown error");
    return p;
  }

  Serial.print("ID "); Serial.println(id);
  p = sensor.storeModel(id); // Menyimpan model sidik jari
  if (p == FINGERPRINT_OK) {
    // Buzzer menyala saat sidik jari berhasil disimpan
    digitalWrite(buzzer, HIGH);
    delay(100);
    digitalWrite(buzzer, LOW);
    delay(100);
    digitalWrite(buzzer, HIGH);
    delay(100);
    digitalWrite(buzzer, LOW);

    Serial.println("Stored!");
    Serial.print("ENROLLED_ID: ");
    Serial.println(id);
  } else if (p == FINGERPRINT_PACKETRECIEVEERR) {
    Serial.println("Communication error");
    return p;
  } else if (p == FINGERPRINT_BADLOCATION) {
    Serial.println("Could not store in that location");
    return p;
  } else if (p == FINGERPRINT_FLASHERR) {
    Serial.println("Error writing to flash");
    return p;
  } else {
    Serial.println("Unknown error");
    return p;
  }

  return true;
}

void checkFinger(uint8_t finger, int sensor) {
    HTTPClient http;
    http.begin(serverUrl); // Memulai koneksi HTTP ke URL server
    http.addHeader("Content-Type", "application/json"); // Menambahkan header konten tipe JSON
    StaticJsonDocument<200> doc;
    doc["data_sd"] = String(finger); // Menambahkan ID sidik jari ke dokumen JSON
    doc["sensor"] = sensor;
    // Serialisasi JSON menjadi string
    String requestBody;
    serializeJson(doc, requestBody);
    Serial.print("Sending POST request: ");
    Serial.println(requestBody);
    // Mengirim request POST
    int httpResponseCode = http.POST(requestBody);
    // Memeriksa respon dari server
    if (httpResponseCode > 0) {
      String response = http.getString();

      Serial.print("HTTP Response code: ");
      Serial.println(httpResponseCode);
      Serial.print("Response: ");
      Serial.println(response);
      
      
      // Parse the JSON response
      StaticJsonDocument<200> responseDoc;
      DeserializationError error = deserializeJson(responseDoc, response);
      if (error) {
        Serial.print("Failed to parse response: ");
        Serial.println(error.c_str());
        return;
      }

      int slot_parkir = responseDoc["data"]["slot_parkir"];
      String name = responseDoc["data"]["name"];
      int nim_nip = responseDoc["data"]["nim_nip"];
      int distance = 0;

    lcd.clear();

    lcd.setCursor(0, 0); 
    if(sensor==1){
      lcd.print("Selamat Datang");
    } else {
      lcd.print("Selamat Jalan");
    }

    lcd.setCursor(0, 1); 
    lcd.print(name);

    lcd.setCursor(0, 2); 
    lcd.print(String(nim_nip));

    bool open = false;

    while(true){

      distance = getDistance(sensor);
      Serial.print("Distance: ");
      Serial.print(distance);
      Serial.println(" cm");

      // Jika ada objek di depan sensor (misalnya dalam jarak 30 cm)
      if (distance < 50) {
        // Menggerakkan servo untuk membuka palang
        palangOpen();
        open = true;
      } else {
        // Menggerakkan servo untuk menutup palang
        if(open){
          break;
        }
      }
    }

    delay(2000);
    palangClosed();

    lcd.clear();

    lcd.setCursor(0, 0); 
    lcd.print("Selamat Datang");

    lcd.setCursor(0, 1); 
    lcd.print("di FTI");

    lcd.setCursor(0, 2);
    lcd.print("Jumlah Slot Parkir"); 

    lcd.setCursor(0, 3); 
    lcd.print(String(slot_parkir) + "/100"); 

  } else {
    Serial.print("Error on sending POST: ");
    Serial.println(httpResponseCode);
  }

  // Menutup koneksi
  http.end();
}

void palangOpen(){
  int pos = 0;
  myServo.write(180);    
}

void palangClosed(){
  int pos = 0;
  myServo.write(0);   
}
