# N2 IOT — ESP32 DevKit V1

Firmware N2 IOT untuk ESP32 DevKit V1 dengan dashboard lokal, kontrol langsung melalui HTTP, kontrol jarak jauh melalui Cloudflare Worker + D1, timer, jadwal harian, tombol fisik, dan 4 relay ACTIVE LOW.

## Arsitektur

- **Di rumah:** APK Android berkomunikasi langsung dengan ESP32 melalui HTTP pada alamat lokalnya.
- **Di luar rumah:** APK mengirim perintah ke Cloudflare Worker melalui HTTPS. ESP32 mengambil antrean perintah setiap 2 detik, menjalankannya, lalu mengirim ACK.
- **Status:** ESP32 mengirim status relay/timer/jadwal ke Worker setiap 10 detik.
- **Tidak memakai Blynk atau MQTT.**

## Hardware dan kondisi aman

- Relay aktif-LOW: `LOW = ON`, `HIGH = OFF`.
- Saat boot semua pin relay dipersiapkan HIGH dan dipaksa OFF sebelum jaringan dimulai.
- Pin relay: GPIO 23, 22, 21, 19.
- Tombol: GPIO 32, 33, 25, 26 (INPUT_PULLUP, aktif LOW).
- AP konfigurasi selalu aktif: SSID `N2 IOT`, password `12345678`, dashboard `http://192.168.4.1`.
- Zona waktu NTP: WIB (UTC+7).

## Konfigurasi ESP32

1. Sambungkan HP ke Wi-Fi AP `N2 IOT`.
2. Buka `http://192.168.4.1`.
3. Isi Wi-Fi router (opsional untuk kontrol lokal saja; wajib agar ESP32 dapat mengakses Worker).
4. Pada bagian Cloudflare, isi Worker URL, Device ID, dan **Device Token** dari proses provisioning.
5. Simpan konfigurasi Cloudflare. Device Token tidak sama dengan App Token APK.
6. Jika memakai kontrol melalui router rumah, lihat IP ESP32 pada status Wi-Fi dan masukkan alamat itu ke konfigurasi perangkat di APK. Jika HP tersambung langsung ke AP ESP32, gunakan `http://192.168.4.1`.

## Fitur

- Kontrol empat relay melalui tombol fisik, dashboard lokal, APK lokal, atau antrean Cloudflare.
- Timer per channel dengan target ON/OFF, durasi 1–604800 detik, dan pembatalan.
- Jadwal harian per channel, termasuk rentang melewati tengah malam.
- Status relay, timer, dan jadwal dilaporkan ke Worker.
- ID perintah yang telah dieksekusi disimpan untuk mencegah timer dimulai ulang saat Worker mengirim ulang perintah setelah ACK hilang.
- Pengaturan Wi-Fi, scan jaringan, nama channel, restart, dan reset tetap tersedia. Wi-Fi tersimpan dicoba otomatis satu kali saat boot; setelah pernah berhasil, firmware akan mencoba reconnect otomatis bila router terputus.

## Build

Buka `N2_IOT.ino` dengan Arduino IDE menggunakan folder `src` tetap utuh. Library tambahan: **ArduinoJson**. Board: ESP32 Dev Module / `esp32:esp32:esp32`. Gunakan ESP32 Arduino core 3.3.10 atau lebih baru agar `useBuiltinCACertBundle()` tersedia.

GitHub Actions tersedia pada `.github/workflows/build.yml`; workflow memasang Arduino CLI, ESP32 core, dan ArduinoJson lalu menghasilkan artifact firmware.

## Catatan keamanan penting

- Worker URL memakai HTTPS. Implementasi menggunakan `WiFiClientSecure::useBuiltinCACertBundle()` untuk memverifikasi rantai sertifikat TLS terhadap root CA bundle ESP32.
- Dashboard lokal HTTP tidak memakai login. Batasi akses ke jaringan Wi-Fi tepercaya dan jangan membagikan password AP.
- Jangan memasukkan Admin Token Worker ke ESP32 atau APK. Device Token hanya untuk ESP32; App Token hanya untuk APK.

## Diagnostik

Jika kontrol luar rumah tidak berjalan, pastikan ESP32 berhasil tersambung ke router, Worker URL/Device ID/Device Token benar, D1 sudah dimigrasikan, dan status Worker diperbarui. Kontrol lokal tetap dapat digunakan saat internet atau Worker tidak tersedia selama HP berada di jaringan lokal ESP32.
