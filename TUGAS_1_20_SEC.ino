// ====== KONFIGURASI BLYNK ======
#define BLYNK_TEMPLATE_ID "TMPL65Zhez90C"
#define BLYNK_TEMPLATE_NAME "TUGAS 1 TESTING"
#define BLYNK_AUTH_TOKEN "m1WE-SS6JnbVjQDyO8szlTeaW81y3yft"

#include <WiFi.h>
#include <HTTPClient.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "DHT.h"

// ====== KONFIGURASI SENSOR ======
#define DHTPIN 15
#define DHTTYPE DHT11
#define PIRPIN 13
#define TRIG 12
#define ECHO 14

DHT dht(DHTPIN, DHTTYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2);  // Alamat umum LCD I2C 0x27

// ====== KONFIGURASI WIFI ======
const char* ssid = "AQUARENDRA";
const char* password = "@rendra123";

// ====== KONFIGURASI THINGSPEAK ======
String apiKey = "BHDES8F0OSIJJDW7";
const char* server = "http://api.thingspeak.com/update";


// ====== VARIABEL WAKTU ======
unsigned long lastLocalUpdate = 0;
unsigned long lastCloudUpdate = 0;

// ====== FUNGSI SETUP ======
void setup() {
  Serial.begin(115200);
  dht.begin();
  lcd.begin();
  lcd.backlight();

  pinMode(PIRPIN, INPUT);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);

  lcd.setCursor(0, 0);
  lcd.print("Menghubungkan...");
  Serial.print("Menyambung ke WiFi: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);
  int retry = 0;
  while (WiFi.status() != WL_CONNECTED && retry < 20) {
    delay(500);
    Serial.print(".");
    retry++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi Tersambung!");
    lcd.clear();
    lcd.print("WiFi Connected!");
  } else {
    Serial.println("\nWiFi gagal tersambung");
    lcd.clear();
    lcd.print("WiFi gagal!");
  }

  // Inisialisasi Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, password);
}

// ====== FUNGSI MEMBACA SENSOR ======
void bacaSensor(float &suhu, float &kelembapan, int &gerakan, float &jarak) {
  suhu = dht.readTemperature();
  kelembapan = dht.readHumidity();
  gerakan = digitalRead(PIRPIN);

  // Sensor Ultrasonik
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  long duration = pulseIn(ECHO, HIGH, 30000);
  jarak = duration * 0.034 / 2;
}

// ====== FUNGSI MENAMPILKAN KE LCD ======
void tampilkanKeLCD(float suhu, float kelembapan, float jarak, int gerakan) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("T:");
  lcd.print(suhu, 1);
  lcd.print("C ");
  lcd.print("H:");
  lcd.print(kelembapan, 0);
  lcd.print("%");

  lcd.setCursor(0, 1);
  lcd.print("J:");
  lcd.print(jarak, 0);
  lcd.print("cm ");
  if (gerakan == 1) lcd.print("G:ON");
  else lcd.print("G:OFF");
}

// ====== FUNGSI KIRIM DATA KE CLOUD ======
void kirimDataKeCloud(float suhu, float kelembapan, float jarak, int gerakan) {
  // === Kirim ke ThingSpeak ===
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    String url = String(server) + "?api_key=" + apiKey +
                 "&field1=" + String(suhu) +
                 "&field2=" + String(kelembapan) +
                 "&field3=" + String(jarak) +
                 "&field4=" + String(gerakan);
    http.begin(url);
    int httpCode = http.GET();
    http.end();

    if (httpCode > 0)
      Serial.println("Data terkirim ke ThingSpeak ✅");
    else
      Serial.println("Gagal kirim ThingSpeak ❌");
  }

  // === Kirim ke Blynk ===
  Blynk.virtualWrite(V0, suhu);
  Blynk.virtualWrite(V1, kelembapan);
  Blynk.virtualWrite(V2, jarak);
  Blynk.virtualWrite(V3, gerakan);
}

// ====== LOOP UTAMA ======
void loop() {
  Blynk.run();
  unsigned long now = millis();

  static float suhu, kelembapan, jarak;
  static int gerakan;

  // Baca sensor
  bacaSensor(suhu, kelembapan, gerakan, jarak);

  // Update ke LCD dan Serial setiap 3 detik
  if (now - lastLocalUpdate >= 3000) {
    tampilkanKeLCD(suhu, kelembapan, jarak, gerakan);
    Serial.println("===== Data Sensor =====");
    Serial.printf("Suhu: %.2f °C | Kelembapan: %.2f %%\n", suhu, kelembapan);
    Serial.printf("Gerakan: %s | Jarak: %.2f cm\n", gerakan ? "Terdeteksi" : "Tidak ada", jarak);
    Serial.println("=========================");
    lastLocalUpdate = now;
  }

  // Kirim ke Cloud setiap 20 detik
  if (now - lastCloudUpdate >= 20000) {
    kirimDataKeCloud(suhu, kelembapan, jarak, gerakan);
    lastCloudUpdate = now;
  }
}
