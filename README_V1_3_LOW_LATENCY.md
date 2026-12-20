# N2 IOT ESP32 Cloudflare HTTPS V1.3 – Low Latency

Perubahan dari V1.2:
- Interval polling command diturunkan dari 4000 ms menjadi 800 ms.
- Tujuan: mengurangi waktu tunggu rata-rata perintah dari APK ke ESP32.
- Telemetry tetap 20 detik dan sinkronisasi jadwal tetap 60 detik.
- Tetap maksimal satu siklus update Cloudflare per pemanggilan update; saat command ditemukan, ACK dikirim setelah relay diterapkan.

Catatan: request HTTPS tetap sinkron dan membuat koneksi TLS per request. Karena itu latensi aktual bergantung Wi-Fi, DNS, TLS, Worker, dan D1. Jika jaringan sedang lambat atau request timeout, loop masih dapat tertahan hingga timeout yang dikonfigurasi. Build Arduino perlu diverifikasi di GitHub Actions.
