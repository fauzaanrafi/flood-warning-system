/*
 * ============================================================
 *  SISTEM PERINGATAN BANJIR BERBASIS IoT
 *  Hardware : ESP32
 *  Sensor   : Ultrasonik HC-SR04 + Sensor Hujan
 *  Platform : Telegram Bot + ThingSpeak
 * ============================================================
 *
 *  SETUP:
 *  1. Salin config.example.h → config.h
 *  2. Isi kredensial di config.h
 *  3. Pastikan config.h ada di .gitignore
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include "config.h"

// ── Pin ────────────────────────────────────────────────────
#define TRIG_PIN           2
#define ECHO_PIN           4
#define RAIN_SENSOR_PIN    A0

// ── Threshold Sensor Jarak (cm) ────────────────────────────
#define JARAK_BAHAYA       5    // <= 5 cm  → BAHAYA
#define JARAK_SIAGA        10   // <= 10 cm → SIAGA
#define JARAK_WASPADA      15   // <= 15 cm → WASPADA
#define JARAK_AMAN         20   // >  20 cm → AMAN

// ── Threshold Sensor Hujan ─────────────────────────────────
#define RAIN_ADC_MAX       4095
#define RAIN_THRESHOLD     10   // nilai di bawah ini = tidak hujan

// ── Interval Kirim Data (ms) ───────────────────────────────
#define SEND_INTERVAL      15000   // ThingSpeak minimal 15 detik

// ── Pesan Telegram ─────────────────────────────────────────
const char* MSG_BAHAYA =
  "🚨 [BAHAYA] Banjir Terdeteksi! 🚨\n\n"
  "Ketinggian air sudah sangat tinggi dan berbahaya!\n\n"
  "Tindakan SEGERA:\n"
  "1. Evakuasi sekarang ke tempat lebih tinggi\n"
  "2. Matikan aliran listrik di rumah\n"
  "3. Hindari genangan air yang dalam\n"
  "4. Bawa dokumen penting & obat-obatan\n"
  "5. Ikuti arahan pihak berwenang\n\n"
  "⚠️ Jangan tunda — keselamatan utama!";

const char* MSG_SIAGA =
  "🟡 [SIAGA] Air Mulai Naik 🟡\n\n"
  "Ketinggian air mencapai level SIAGA.\n\n"
  "Langkah yang perlu dilakukan:\n"
  "1. Pindahkan barang berharga ke tempat lebih tinggi\n"
  "2. Siapkan tas darurat (makanan, air, obat)\n"
  "3. Pantau terus perkembangan air\n"
  "4. Bersiap untuk evakuasi sewaktu-waktu\n\n"
  "Tetap waspada! 🌊";

const char* MSG_WASPADA =
  "⚠️ [WASPADA] Ketinggian Air Meningkat ⚠️\n\n"
  "Air mulai naik, harap waspada.\n\n"
  "Yang perlu diperhatikan:\n"
  "1. Pantau kondisi air secara berkala\n"
  "2. Siapkan payung / jas hujan\n"
  "3. Periksa saluran air agar tidak tersumbat\n"
  "4. Informasikan ke anggota keluarga\n\n"
  "Stay alert! 👀";

const char* MSG_AMAN     = "✅ Kondisi aman. Ketinggian air kembali normal.";

const char* MSG_HUJAN_ON =
  "☔ Hujan Terdeteksi ☔\n\n"
  "Hujan sedang terjadi di area Anda.\n\n"
  "Tips:\n"
  "1. Bawa payung / jas hujan saat keluar\n"
  "2. Lindungi barang elektronik dari basah\n"
  "3. Periksa saluran air di sekitar rumah\n"
  "4. Waspadai potensi banjir jika hujan deras\n\n"
  "Stay safe! 🌧";

const char* MSG_HUJAN_OFF = "🌈 Hujan sudah reda. Langit mulai cerah!";

// ── State Tracking ─────────────────────────────────────────
typedef enum {
  LEVEL_AMAN = 0,
  LEVEL_WASPADA,
  LEVEL_SIAGA,
  LEVEL_BAHAYA
} FloodLevel;

FloodLevel currentFloodLevel = LEVEL_AMAN;
bool       rainDetected       = false;
unsigned long lastThingSpeakSend = 0;

// ============================================================
//  FUNGSI: URL Encode sederhana untuk pesan Telegram
// ============================================================
String urlEncode(const char* text) {
  String encoded = "";
  int len = strlen(text);
  for (int i = 0; i < len; i++) {
    char c = text[i];
    if (isAlphaNumeric(c) || c == '-' || c == '.' || c == '_' || c == '~') {
      encoded += c;
    } else {
      char buf[4];
      sprintf(buf, "%%%02X", (unsigned char)c);
      encoded += buf;
    }
  }
  return encoded;
}

// ============================================================
//  FUNGSI: Kirim Pesan ke Telegram
// ============================================================
void sendTelegram(const char* message) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[Telegram] WiFi tidak terhubung, pesan tidak terkirim.");
    return;
  }

  HTTPClient http;
  String url = "https://api.telegram.org/bot";
  url += BOT_TOKEN;
  url += "/sendMessage?chat_id=";
  url += CHAT_ID;
  url += "&text=";
  url += urlEncode(message);

  http.begin(url);
  int code = http.GET();

  if (code > 0) {
    Serial.printf("[Telegram] Terkirim. HTTP %d\n", code);
  } else {
    Serial.printf("[Telegram] Gagal. Error: %s\n", http.errorToString(code).c_str());
  }
  http.end();
}

// ============================================================
//  FUNGSI: Kirim Data ke ThingSpeak
// ============================================================
void sendThingSpeak(float distance, int rainValue) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[ThingSpeak] WiFi tidak terhubung.");
    return;
  }

  HTTPClient http;
  String url = "https://api.thingspeak.com/update?api_key=";
  url += THINGSPEAK_API_KEY;
  url += "&field1=" + String(distance, 1);
  url += "&field2=" + String(rainValue);

  http.begin(url);
  int code = http.GET();

  if (code > 0) {
    Serial.printf("[ThingSpeak] Data terkirim. HTTP %d\n", code);
  } else {
    Serial.printf("[ThingSpeak] Gagal. Error: %s\n", http.errorToString(code).c_str());
  }
  http.end();
}

// ============================================================
//  FUNGSI: Baca Jarak Ultrasonik (cm)
// ============================================================
float readDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000); // timeout 30ms
  if (duration == 0) {
    Serial.println("[Sensor] Timeout — sensor tidak merespons.");
    return -1;
  }
  return duration / 58.2;
}

// ============================================================
//  FUNGSI: Tentukan Level Banjir
// ============================================================
FloodLevel getFloodLevel(float distance) {
  if (distance < 0)             return currentFloodLevel; // baca gagal, pertahankan state
  if (distance <= JARAK_BAHAYA)  return LEVEL_BAHAYA;
  if (distance <= JARAK_SIAGA)   return LEVEL_SIAGA;
  if (distance <= JARAK_WASPADA) return LEVEL_WASPADA;
  return LEVEL_AMAN;
}

// ============================================================
//  FUNGSI: Handle perubahan level banjir & kirim notifikasi
// ============================================================
void handleFloodLevel(FloodLevel newLevel) {
  if (newLevel == currentFloodLevel) return; // tidak ada perubahan

  Serial.printf("[Banjir] Level berubah: %d → %d\n", currentFloodLevel, newLevel);

  switch (newLevel) {
    case LEVEL_BAHAYA:   sendTelegram(MSG_BAHAYA);   break;
    case LEVEL_SIAGA:    sendTelegram(MSG_SIAGA);    break;
    case LEVEL_WASPADA:  sendTelegram(MSG_WASPADA);  break;
    case LEVEL_AMAN:     sendTelegram(MSG_AMAN);     break;
  }

  currentFloodLevel = newLevel;
}

// ============================================================
//  SETUP
// ============================================================
void setup() {
  Serial.begin(115200);
  Serial.println("\n== Sistem Peringatan Banjir ==");

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(RAIN_SENSOR_PIN, INPUT);

  // Koneksi WiFi
  Serial.printf("Menghubungkan ke WiFi: %s\n", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int attempt = 0;
  while (WiFi.status() != WL_CONNECTED && attempt < 30) {
    delay(1000);
    Serial.print(".");
    attempt++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\nWiFi terhubung! IP: %s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("\nGagal terhubung ke WiFi. Cek kredensial di config.h");
  }
}

// ============================================================
//  LOOP UTAMA
// ============================================================
void loop() {
  // ── Baca Sensor Jarak ──────────────────────────────────
  float distance = readDistance();
  if (distance >= 0) {
    Serial.printf("[Sensor Jarak] %.1f cm\n", distance);
  }

  // ── Tentukan & Handle Level Banjir ────────────────────
  FloodLevel newLevel = getFloodLevel(distance);
  handleFloodLevel(newLevel);

  // ── Baca Sensor Hujan ──────────────────────────────────
  int rawRain  = analogRead(RAIN_SENSOR_PIN);
  int rainValue = RAIN_ADC_MAX - rawRain;  // semakin tinggi = semakin basah
  Serial.printf("[Sensor Hujan] Nilai: %d\n", rainValue);

  bool isRaining = (rainValue > RAIN_THRESHOLD);
  if (isRaining && !rainDetected) {
    sendTelegram(MSG_HUJAN_ON);
    rainDetected = true;
  } else if (!isRaining && rainDetected) {
    sendTelegram(MSG_HUJAN_OFF);
    rainDetected = false;
  }

  // ── Kirim ke ThingSpeak (rate-limited 15 detik) ───────
  unsigned long now = millis();
  if (now - lastThingSpeakSend >= SEND_INTERVAL) {
    sendThingSpeak(distance, rainValue);
    lastThingSpeakSend = now;
  }

  delay(1000);
}
