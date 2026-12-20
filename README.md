# N2 IOT — ESP32 HTTPS Cloudflare firmware

Firmware ESP32 DevKit V1 untuk N2 IOT. Komunikasi jarak jauh hanya menggunakan HTTPS ke Cloudflare Worker + D1. Blynk dan MQTT tidak digunakan.

## Identitas dan endpoint
- Device ID: `Esp32-rumah-01` (harus sama persis dengan baris `devices.device_id` di D1)
- Worker: `https://n2-iot-api.ryo-tjz.workers.dev`
- Header autentikasi: `X-Device-Key`
- API key mentah disimpan pada Preferences ESP32 (`cf_key`) dan tidak disimpan di source code.

## Hardware dipertahankan
- 4 relay ACTIVE HIGH: GPIO 23, 22, 21, 19.
- 4 tombol INPUT_PULLUP: GPIO 32, 33, 25, 26.
- AP konfigurasi: SSID `N2 IOT`, password `12345678`, dashboard `http://192.168.4.1`.
- Zona waktu WIB (UTC+7) melalui NTP.
- Nama channel, status relay, timer lokal, jadwal lokal dan kredensial Wi-Fi tetap tersimpan di Preferences.

## Konfigurasi pertama
1. Flash firmware ke ESP32.
2. Hubungkan ponsel ke Wi-Fi AP `N2 IOT` (password `12345678`).
3. Buka `http://192.168.4.1`.
4. Simpan SSID/password router pada menu Wi-Fi, lalu tekan Hubungkan.
5. Pada Pengaturan Sistem → Cloudflare HTTPS API, masukkan **raw Device API Key** yang sama dengan key yang dipakai saat membuat SHA-256 `api_key_hash` untuk device `Esp32-rumah-01` di D1.
6. Tekan Simpan API Key. Setelah Wi-Fi tersambung, firmware mulai menghubungi Worker otomatis.

Jangan memasukkan SHA-256 hash ke ESP32. ESP32 harus menerima raw key; Worker yang menghitung SHA-256 untuk mencocokkan dengan D1.

## Kontrak API yang dipakai firmware
Semua request memakai `X-Device-Key`:
- `GET /api/devices/Esp32-rumah-01/commands/next` setiap sekitar 1,5 detik.
- `POST /api/devices/Esp32-rumah-01/commands/ack` setelah perintah relay dijalankan.
- `POST /api/devices/Esp32-rumah-01/telemetry` setiap 15 detik, berisi empat channel aktual.
- `GET /api/devices/Esp32-rumah-01/automation/schedules` setiap 30 detik; perubahan jadwal dari D1 diterapkan ke jadwal lokal ESP32.

Timer yang dibuat melalui endpoint Worker `automation/timer` menjadi command tertunda di D1; saat waktunya tiba, command diambil lewat `commands/next`, diterapkan, lalu di-ACK. Timer yang dibuat dari dashboard lokal ESP32 tetap merupakan timer lokal.

## Build
GitHub Actions memasang ArduinoJson dan mengompilasi sketch `N2_IOT.ino` untuk `esp32:esp32:esp32`. Buka Actions → Build N2 IOT → unduh artifact `N2_IOT-firmware` setelah workflow selesai.

Library tambahan: ArduinoJson. Library WiFi, WebServer, Preferences, HTTPClient dan WiFiClientSecure berasal dari ESP32 Arduino core.

## Catatan penting
- Firmware mengirim telemetry berkala; status relay di D1 diperbarui maksimal sekitar 15 detik setelah perubahan lokal/remote.
- HTTPS memakai `WiFiClientSecure::setInsecure()` pada build ini. Trafik tetap terenkripsi, tetapi sertifikat server belum divalidasi. Untuk deployment produksi, ganti dengan CA root Cloudflare yang sesuai.
- Worker `commands/next` menandai command sebagai `sent` sebelum ACK. Jika koneksi terputus setelah command diambil dan sebelum ACK, Worker V2 saat ini tidak mengembalikan command `sent` ke antrean. Ini perlu ditangani pada Worker berikutnya dengan lease/timeout agar command tidak tertinggal.
- Worker V2 schedule API hanya menyediakan pembacaan/penyimpanan jadwal. Firmware melakukan pembacaan dan menerapkan jadwal; jadwal yang dibuat dari dashboard lokal ESP32 tidak otomatis diunggah ke D1.
- Jadwal memerlukan sinkronisasi NTP. Timer lokal berbasis `millis()` tidak mempertahankan sisa waktu akurat setelah listrik padam/reboot.
