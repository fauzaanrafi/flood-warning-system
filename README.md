# 🌊 Sistem Peringatan Banjir Berbasis IoT

Sistem peringatan dini banjir real-time menggunakan ESP32, sensor ultrasonik, dan sensor hujan — dengan notifikasi otomatis via **Telegram Bot** dan monitoring data melalui **ThingSpeak**.

---

## 📋 Deskripsi

Project ini dikembangkan sebagai solusi peringatan banjir yang terjangkau dan dapat diterapkan di lingkungan perumahan atau daerah rawan banjir. Sistem membaca ketinggian air secara real-time dan mengirimkan notifikasi ke grup/personal Telegram sesuai level bahaya yang terdeteksi.

---

## ⚙️ Fitur

- **Multi-level Alert** — 4 level peringatan: Waspada / Siaga / Bahaya / Aman
- **Deteksi Hujan** — notifikasi saat hujan mulai turun dan reda
- **Telegram Notification** — pesan otomatis langsung ke HP
- **IoT Dashboard** — data real-time dikirim ke ThingSpeak (grafik ketinggian air & curah hujan)
- **Rate Limiting** — pengiriman data ThingSpeak setiap 15 detik agar tidak melampaui batas API

---

## 🔧 Komponen Hardware

| Komponen | Keterangan |
|---|---|
| ESP32 | Mikrokontroler utama dengan WiFi built-in |
| HC-SR04 | Sensor ultrasonik untuk membaca ketinggian air |
| Sensor Hujan (YL-83) | Mendeteksi keberadaan hujan |
| Kabel jumper | Penghubung antar komponen |
| Power supply 5V | Untuk ESP32 |

---

## 📐 Wiring Diagram

```
HC-SR04          ESP32
VCC      →   3.3V / 5V
GND      →   GND
TRIG     →   GPIO 2
ECHO     →   GPIO 4

Sensor Hujan     ESP32
VCC      →   3.3V
GND      →   GND
AO       →   A0 (GPIO 36)
```

---

## 🚦 Level Peringatan

| Level | Kondisi (Jarak Sensor) | Aksi |
|---|---|---|
| ✅ **AMAN** | > 20 cm | Notifikasi pemulihan |
| ⚠️ **WASPADA** | 15 – 20 cm | Notifikasi waspada dini |
| 🟡 **SIAGA** | 5 – 10 cm | Notifikasi siaga |
| 🚨 **BAHAYA** | ≤ 5 cm | Notifikasi bahaya segera |

> Catatan: Jarak diukur dari sensor ke permukaan air. Makin kecil jarak = air makin tinggi.

---

## 🛠️ Setup & Instalasi

### 1. Clone Repository

```bash
git clone https://github.com/username/flood-warning-system.git
cd flood-warning-system
```

### 2. Buat File Konfigurasi

```bash
cp config.example.h config.h
```

Lalu edit `config.h` dan isi dengan data Anda:

```cpp
#define WIFI_SSID     "nama_wifi_anda"
#define WIFI_PASSWORD "password_wifi_anda"
#define BOT_TOKEN     "token_dari_botfather"
#define CHAT_ID       "chat_id_tujuan"
#define THINGSPEAK_API_KEY "api_key_thingspeak"
```

### 3. Cara Mendapatkan Telegram Bot Token

1. Buka Telegram → cari **@BotFather**
2. Ketik `/newbot` dan ikuti instruksi
3. Salin token yang diberikan ke `config.h`
4. Untuk mendapatkan Chat ID, cari **@userinfobot** dan kirim pesan

### 4. Upload ke ESP32

1. Buka Arduino IDE
2. Pilih Board: **ESP32 Dev Module**
3. Install library yang dibutuhkan:
   - `WiFi.h` (bawaan ESP32)
   - `HTTPClient.h` (bawaan ESP32)
4. Buka file `flood_warning.ino`
5. Upload ke board

---

## 📊 Dashboard ThingSpeak

Data sensor dikirim ke ThingSpeak setiap 15 detik:

- **Field 1** — Ketinggian air (cm) dari sensor ultrasonik
- **Field 2** — Nilai curah hujan dari sensor hujan

🔗 [Lihat Channel ThingSpeak](https://thingspeak.mathworks.com/channels/2588734)

---

## 📁 Struktur File

```
flood-warning-system/
├── flood_warning.ino     # Kode utama ESP32
├── config.example.h      # Template konfigurasi (salin → config.h)
├── .gitignore            # config.h dikecualikan dari Git
└── README.md             # Dokumentasi ini
```

---

## 🔒 Keamanan

File `config.h` (berisi WiFi password, bot token, API key) **tidak akan ter-upload ke GitHub** karena sudah tercantum di `.gitignore`. Pastikan Anda hanya meng-commit `config.example.h` sebagai template kosong.

---

## 🛣️ Pengembangan Selanjutnya

- [ ] Tampilan LCD untuk monitoring lokal
- [ ] Penyimpanan data lokal ke SD Card
- [ ] Web dashboard mandiri (tanpa ThingSpeak)
- [ ] Notifikasi WhatsApp via Twilio
- [ ] Integrasi dengan sirene/buzzer alarm fisik

---

## 📄 Lisensi

MIT License — bebas digunakan dan dikembangkan dengan tetap mencantumkan kredit.
