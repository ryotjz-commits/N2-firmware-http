# N2 IOT ESP32 Cloudflare HTTPS V1.2 - Wi-Fi Dashboard Responsiveness Fix

## Perubahan
- Cloudflare API tidak lagi menjalankan polling, telemetry, dan sinkronisasi jadwal berturut-turut dalam satu iterasi loop.
- Setelah Wi-Fi tersambung, firmware menunggu 5 detik agar DHCP/DNS stabil.
- Request awal dijadwalkan terpisah; maksimal satu transaksi HTTPS per pemanggilan `CloudflareManagerN2::update()`.
- Timeout koneksi HTTPS 1.2 detik dan timeout request 1.8 detik.
- Polling command setiap 4 detik, telemetry setiap 20 detik, jadwal setiap 60 detik.
- Dashboard browser refresh 2.5 detik dan mencegah request `/api/state` bertumpuk.
- Menambahkan log Serial untuk status AP, koneksi router, IP, RSSI, dan kegagalan koneksi.
- Mempertahankan AP lokal `N2 IOT` pada `192.168.4.1`.

## Build
Build belum diverifikasi di lingkungan lokal karena Arduino CLI/ESP32 core tidak tersedia. Gunakan GitHub Actions untuk compile.
