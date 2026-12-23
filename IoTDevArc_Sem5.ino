#define BLYNK_TEMPLATE_ID "TMPL6omjWuVa2"
#define BLYNK_TEMPLATE_NAME "Mini Greenhouse"
#define BLYNK_AUTH_TOKEN "_4kwq2ro7uFhcNCPWmEsJldMy3--1fml"

#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// GANTI DENGAN WIFI 2.4GHz ATAU HOTSPOT HP KAMU
char ssid[] = "Lin's";
char pass[] = "21041978";

// KONFIGURASI PIN SESUAI WIRING
#define DHTPIN 4          // Pin DATA DHT22 -> D4
#define DHTTYPE DHT22     // Tipe sensor DHT22
#define RELAY_PIN 26      // Pin IN Relay -> D26

// Logika pemicu Relay 5V (umumnya aktif saat LOW)
// Jika kipas malah menyala saat status OFF, tukar LOW dan HIGH di bawah ini
#define RELAY_ON LOW
#define RELAY_OFF HIGH

// Batas suhu otomatis untuk menyalakan kipas (Celcius)
float batasSuhu = 32.0;

DHT dht(DHTPIN, DHTTYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2); // Jika LCD tidak muncul teks, coba ganti 0x27 ke 0x3F
BlynkTimer timer;

bool modeOtomatis = true;
bool statusKipas = false;

void aturKipas(bool nyala) {
  statusKipas = nyala;
  digitalWrite(RELAY_PIN, nyala ? RELAY_ON : RELAY_OFF);
  Blynk.virtualWrite(V2, nyala ? 1 : 0);
}

// Kontrol Manual Kipas dari Aplikasi Blynk (V2)
BLYNK_WRITE(V2) {
  int nilaiTombol = param.asInt();
  modeOtomatis = false; // Otomatis pindah ke manual saat tombol ditekan
  Blynk.virtualWrite(V3, 0);
  aturKipas(nilaiTombol == 1);
}

// Kontrol Mode Otomatis dari Aplikasi Blynk (V3)
BLYNK_WRITE(V3) {
  modeOtomatis = (param.asInt() == 1);
}

BLYNK_CONNECTED() {
  Blynk.virtualWrite(V3, modeOtomatis ? 1 : 0);
}

void bacaDanKirimData() {
  float kelembaban = dht.readHumidity();
  float suhu = dht.readTemperature();

  if (isnan(kelembaban) || isnan(suhu)) {
    Serial.println("Gagal membaca sensor DHT22!");
    lcd.setCursor(0, 0);
    lcd.print("Sensor Error!   ");
    return;
  }

  // Otomasi pendingin berdasarkan ambang batas suhu
  if (modeOtomatis) {
    if (suhu >= batasSuhu && !statusKipas) {
      aturKipas(true);
    } else if (suhu < (batasSuhu - 1.0) && statusKipas) {
      aturKipas(false);
    }
  }

  Serial.print("Suhu: "); Serial.print(suhu);
  Serial.print(" C | RH: "); Serial.print(kelembaban);
  Serial.print(" % | Kipas: "); Serial.println(statusKipas ? "ON" : "OFF");

  // Tampilan Layar LCD 16x2
  lcd.setCursor(0, 0);
  lcd.print("Suhu: ");
  lcd.print(suhu, 1);
  lcd.print((char)223);
  lcd.print("C    ");

  lcd.setCursor(0, 1);
  lcd.print("RH:");
  lcd.print(kelembaban, 0);
  lcd.print("%  ");
  lcd.print(statusKipas ? "FAN:ON " : "FAN:OFF");

  // Kirim data ke Blynk
  Blynk.virtualWrite(V0, suhu);
  Blynk.virtualWrite(V1, kelembaban);
}

void setup() {
  Serial.begin(115200);

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, RELAY_OFF);

  dht.begin();
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("Mini Greenhouse");
  lcd.setCursor(0, 1);
  lcd.print("Konek WiFi...");

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  lcd.clear();
  timer.setInterval(2000L, bacaDanKirimData);
}

void loop() {
  Blynk.run();
  timer.run();
}