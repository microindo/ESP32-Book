# 📘 ESP32 IoT Smart Door Lock — Buku Panduan

Daftar Isi:
- [Bab 1: Pendahuluan](#bab-1-pendahuluan)
- [Bab 2: Komponen & Alat](#bab-2-komponen--alat)
- [Bab 3: Skema Rangkaian](#bab-3-skema-rangkaian)
- [Bab 4: Prinsip Kerja](#bab-4-prinsip-kerja)
- [Bab 5: Penjelasan Code](#bab-5-penjelasan-code)
- [Bab 6: Instalasi & Upload](#bab-6-instalasi--upload)
- [Bab 7: Penggunaan](#bab-7-penggunaan)
- [Bab 8: Troubleshooting](#bab-8-troubleshooting)
- [Bab 9: Pengembangan](#bab-9-pengembangan)
- [Lampiran](#lampiran)

---

## Bab 1: Pendahuluan

Proyek **IoT Smart Door Lock** adalah sistem kunci pintu otomatis yang dapat dikendalikan dari jarak jauh melalui internet menggunakan **ESP32**. Pengguna dapat membuka dan mengunci pintu melalui aplikasi Blynk di smartphone.

### Fitur
- Buka/tutup kunci dari smartphone (jarak jauh)
- Status kunci real-time
- Kontrol manual dengan push button
- Indikator LED
- Terhubung via WiFi

### Cara Kerja Singkat
ESP32 terhubung ke WiFi dan Blynk Cloud. Saat tombol virtual di aplikasi Blynk ditekan, ESP32 menerima perintah dan menggerakkan **servo motor** untuk memutar mekanisme kunci. Status kunci dikirim kembali ke aplikasi.

---

## Bab 2: Komponen & Alat

### Komponen Utama
| No | Komponen              | Spesifikasi      | Jumlah |
|----|-----------------------|------------------|--------|
| 1  | ESP32 Board           | DOIT ESP32 DEVKIT| 1      |
| 2  | Servo Motor           | MG995 / SG90     | 1      |
| 3  | Push Button           | Tactile switch   | 1      |
| 4  | Resistor              | 10kΩ (pull-down) | 1      |
| 5  | LED                   | 5mm (warna bebas)| 1      |
| 6  | Resistor              | 220Ω             | 1      |
| 7  | Breadboard            | -                | 1      |
| 8  | Kabel Jumper          | Male-to-Male     | ~10    |
| 9  | Power Supply          | 5V USB / Baterai | 1      |

### Alat
- Kabel Micro USB
- Smartphone (Android/iOS)
- Aplikasi **Blynk IoT** (unduh dari Play Store / App Store)

### Software
- Arduino IDE (dengan board ESP32 terinstal)
- Library: `Blynk`, `ESP32Servo`, `WiFi`

---

## Bab 3: Skema Rangkaian

```
                    ESP32 Dev Board
  +-------------------------------------------+
  |                                           |
  |   GPIO13  ---[220Ω]---(+) LED (-)--- GND  |
  |                                           |
  |   GPIO15  ---(+) Button (-)--- GND        |
  |              |                             |
  |             [10kΩ]                         |
  |               |                            |
  |              GND                           |
  |                                           |
  |   GPIO12  --- Servo Signal (Orange)       |
  |   5V      --- Servo VCC (Red)             |
  |   GND     --- Servo GND (Brown)           |
  |                                           |
  +-------------------------------------------+
```

### Wiring Detail

| ESP32 | Komponen       | Keterangan            |
|-------|----------------|-----------------------|
| GPIO13| LED (+) via 220Ω| Indikator status     |
| GND   | LED (-)        | Katoda LED           |
| GPIO15| Push Button    | Kontrol manual       |
| GND   | Button (via 10kΩ)| Pull-down resistor |
| GPIO12| Servo Signal   | Kabel orange/putih   |
| 5V    | Servo VCC      | Kabel merah          |
| GND   | Servo GND      | Kabel coklat/hitam   |

---

## Bab 4: Prinsip Kerja

### Alur Sistem

```
[Smartphone] → Blynk Cloud → WiFi → ESP32 → Servo Motor → Kunci Pintar
                                 ↓
                            [Push Button] (manual override)
                                 ↓
                              [LED] (indikator status)
```

1. **ESP32** menyambung ke WiFi dan Blynk server.
2. Pengguna menekan tombol virtual di **Blynk app** → data dikirim ke ESP32.
3. ESP32 membaca perintah → menggerakkan **servo** ke posisi `OPEN` (90°) atau `LOCK` (0°).
4. **LED** menyala saat pintu terbuka, mati saat terkunci.
5. **Push button** sebagai cadangan kontrol manual.

### State Machine

```
       [LOCKED] ──── perintah buka ────> [OPEN]
          ↑                                  │
          │                                  │
          └─── perintah kunci / timeout ─────┘
```

---

## Bab 5: Penjelasan Code

### 5.1 Include Library & Konfigurasi

```cpp
#define BLYNK_PRINT Serial
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <ESP32Servo.h>
```

- `WiFi.h` — menghubungkan ESP32 ke jaringan WiFi.
- `BlynkSimpleEsp32.h` — komunikasi dengan Blynk Cloud.
- `ESP32Servo.h` — mengontrol servo motor.

### 5.2 Kredensial & Konstanta

```cpp
char auth[] = "YOUR_BLYNK_AUTH_TOKEN";
char ssid[] = "Nama_WiFi";
char pass[] = "Password_WiFi";

const int ledPin = 13;
const int btnPin = 15;
const int servoPin = 12;
const int lockAngle = 0;
const int unlockAngle = 90;
```

- `auth` — token autentikasi dari aplikasi Blynk.
- `ssid` / `pass` — kredensial WiFi.
- `lockAngle` / `unlockAngle` — posisi servo dalam derajat.

### 5.3 Variabel Global

```cpp
Servo doorLock;
bool isLocked = true;
bool lastBtnState = HIGH;
```

- `doorLock` — objek servo.
- `isLocked` — status kunci saat ini.
- `lastBtnState` — untuk debouncing tombol.

### 5.4 Setup

```cpp
void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  pinMode(btnPin, INPUT_PULLUP);
  doorLock.attach(servoPin);
  doorLock.write(lockAngle);
  Blynk.begin(auth, ssid, pass);
}
```

1. Inisialisasi serial monitor.
2. Set pin LED sebagai **OUTPUT**.
3. Set pin button sebagai **INPUT_PULLUP** (mengaktifkan resistor internal).
4. Attach servo ke pin dan set ke posisi terkunci.
5. Hubungkan ke Blynk.

### 5.5 Blynk Virtual Pin Handler

```cpp
BLYNK_WRITE(V0) {
  int value = param.asInt();
  if (value == 1) {
    unlockDoor();
  } else {
    lockDoor();
  }
}
```

Fungsi ini dipanggil saat tombol virtual **V0** di aplikasi Blynk diubah:
- `param.asInt()` membaca nilai dari widget Button di Blynk.
- Nilai `1` → buka kunci.
- Nilai `0` → kunci.

### 5.6 Kontrol Manual (Push Button)

```cpp
void handleManualButton() {
  bool btnState = digitalRead(btnPin);
  if (btnState == LOW && lastBtnState == HIGH) {
    delay(50);
    if (digitalRead(btnPin) == LOW) {
      if (isLocked) {
        unlockDoor();
      } else {
        lockDoor();
      }
    }
  }
  lastBtnState = btnState;
}
```

- Membaca kondisi tombol.
- **Debouncing** dengan delay 50ms.
- Setiap kali tombol ditekan, toggle status kunci.

### 5.7 Kontrol Servo & Indikator

```cpp
void unlockDoor() {
  doorLock.write(unlockAngle);
  digitalWrite(ledPin, HIGH);
  isLocked = false;
  Blynk.virtualWrite(V1, 1);
  Serial.println("Pintu Terbuka");
}

void lockDoor() {
  doorLock.write(lockAngle);
  digitalWrite(ledPin, LOW);
  isLocked = true;
  Blynk.virtualWrite(V1, 0);
  Serial.println("Pintu Terkunci");
}
```

- `doorLock.write(angle)` — memutar servo ke sudut tertentu.
- LED ON saat terbuka, OFF saat terkunci.
- `Blynk.virtualWrite(V1, ...)` — mengirim status ke widget **V1** di Blynk.

### 5.8 Loop Utama

```cpp
void loop() {
  Blynk.run();
  handleManualButton();
}
```

- `Blynk.run()` — menjaga koneksi ke Blynk dan memproses perintah.
- `handleManualButton()` — mengecek tombol manual setiap siklus.

---

## Bab 6: Instalasi & Upload

### 6.1 Persiapan Arduino IDE

1. Install **Arduino IDE** dari [arduino.cc](https://www.arduino.cc/en/software).
2. Tambahkan board ESP32:
   - Buka **File > Preferences**
   - Isi **Additional Boards Manager URLs**:
     ```
     https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
     ```
   - Buka **Tools > Board > Boards Manager**
   - Cari "ESP32" → Install

### 6.2 Install Library

Buka **Sketch > Include Library > Manage Libraries**, cari dan install:

| Library          | Pencarian        |
|------------------|------------------|
| Blynk            | `Blynk` by Volodymyr Shymanskyy |
| ESP32Servo       | `ESP32Servo` by Kevin Harrington |

### 6.3 Setup Blynk App

1. Download **Blynk IoT** dari Play Store / App Store.
2. Buat akun dan **New Template**:
   - Name: `Smart Door Lock`
   - Hardware: `ESP32`
   - Connection: `WiFi`
3. Tambahkan widget **Button**:
   - Pin: `V0`
   - Mode: `Switch`
   - Label ON: `BUKA` / OFF: `KUNCI`
4. Tambahkan widget **LED** (opsional):
   - Pin: `V1`
   - Warna hijau untuk status terbuka
5. Kirim **Auth Token** ke email (atau salin dari template).

### 6.4 Upload Code

1. Buka `smart_door_lock.ino` di Arduino IDE.
2. Ganti `auth[]`, `ssid[]`, `pass[]` dengan milikmu.
3. Pilih **Tools > Board > ESP32 Dev Module**.
4. Pilih port yang sesuai.
5. Klik **Upload**.

---

## Bab 7: Penggunaan

### Kontrol via Blynk
1. Buka aplikasi Blynk.
2. Tekan tombol **BUKA** → servo bergerak 90°, LED menyala.
3. Tekan **KUNCI** → servo kembali ke 0°, LED mati.

### Kontrol Manual
- Tekan push button **satu kali** untuk toggle buka/kunci.

### Monitoring
- Buka **Serial Monitor** (baud 115200) untuk melihat log:
  ```
  Pintu Terbuka
  Pintu Terkunci
  ```

---

## Bab 8: Troubleshooting

| Masalah                   | Solusi                                      |
|---------------------------|---------------------------------------------|
| ESP32 tidak connect WiFi  | Periksa SSID & password                     |
| Blynk tidak terhubung     | Pastikan Auth Token benar                   |
| Servo tidak bergerak      | Cek kabel power servo (butuh 5V eksternal?) |
| LED tidak menyala         | Periksa orientasi kaki LED (+/-)            |
| Push button tidak respon  | Cek pull-down resistor 10kΩ                 |
| Upload gagal              | Tekan dan tahan **BOOT** saat upload        |
| Servo bergetar            | Power tidak stabil, gunakan kapasitor 470µF |

---

## Bab 9: Pengembangan

Proyek ini bisa dikembangkan lebih lanjut:

### 9.1 Tambahan Fitur
| Fitur                    | Cara                                |
|--------------------------|-------------------------------------|
| Keypad RFID              | Tambahkan RFID-RC522 untuk akses kartu |
| Fingerprint              | Sensor AS608 untuk sidik jari       |
| Buzzer alarm             | Indikator suara saat dibuka paksa   |
| OTA Update               | Update firmware via WiFi            |
| Log akses ke Google Sheets| Catat waktu buka/kunci             |

### 9.2 Keamanan
- Gunakan **HTTPS** untuk komunikasi.
- Tambahkan **password lokal** sebagai lapisan kedua.
- Gunakan **deep sleep** untuk hemat baterai.

### 9.3 Integrasi
- **Google Home / Alexa** untuk kontrol suara.
- **Telegram Bot** untuk notifikasi.
- **IFTTT** untuk automasi.

---

## Lampiran

### A. Kode Lengkap

File: [smart_door_lock.ino](./smart_door_lock.ino)

### B. Daftar Library

```ini
Blynk >= 1.3.0
ESP32Servo >= 3.0.0
WiFi (built-in ESP32)
```

### C. Referensi

- [ESP32 Arduino Documentation](https://docs.espressif.com/projects/arduino-esp32/)
- [Blynk IoT Documentation](https://docs.blynk.io/)
- [Servo Motor Tutorial](https://docs.arduino.cc/tutorials/generic/secrets-of-arduino-servo/)

---

> **Selamat!** Kamu telah menyelesaikan buku panduan IoT Smart Door Lock. Mulai dari dasar hingga pengembangan lanjutan. Selamat mencoba!
