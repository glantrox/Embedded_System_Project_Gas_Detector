# Setup Dashboard Blynk

Firmware sudah terhubung ke Blynk (Blynk IoT / blynk.cloud). Yang perlu disiapkan
di sisi dashboard hanya template, datastream, dan widget.

## 1. Isi credential

Semua nilai rahasia ada di `src/secrets.h` (sudah masuk `.gitignore`):

| Define | Diambil dari |
| --- | --- |
| `WIFI_SSID`, `WIFI_PASS` | WiFi 2.4 GHz (ESP32 tidak bisa 5 GHz) |
| `BLYNK_TEMPLATE_ID` | Blynk Console → Template → Info |
| `BLYNK_TEMPLATE_NAME` | Blynk Console → Template → Info |
| `BLYNK_AUTH_TOKEN` | Blynk Console → Devices → device kamu → Auth Token |

## 2. Buat Template

1. Buka <https://blynk.cloud> → **Templates** → **New Template**.
2. Nama: `Gas Safety Monitor`, Hardware: `ESP32`, Connection: `WiFi`.
3. Buka tab **Datastreams** dan buat datastream berikut.

## 3. Datastream

| Virtual Pin | Name | Data type | Min | Max | Units | Access |
| --- | --- | --- | --- | --- | --- | --- |
| V0 | Gas | Integer | 0 | 4095 | – | Read only |
| V1 | Temperature | Double | 0 | 100 | °C | Read only |
| V2 | Humidity | Double | 0 | 100 | % | Read only |
| V3 | Status | String | – | – | – | Read only |
| V4 | Fan | Integer | 0 | 1 | – | Read only |
| V5 | Manual Fan | Integer | 0 | 1 | – | Read & Write |

Catatan: V0 masih nilai ADC mentah (0–4095), bukan ppm. Threshold alarm ada di
`GAS_THRESHOLD` dalam `src/main.cpp`.

## 4. Widget dashboard

| Widget | Datastream | Keterangan |
| --- | --- | --- |
| Gauge | V0 | 0–4095 |
| Gauge | V1 | 0–100 °C |
| Gauge | V2 | 0–100 % |
| Labeled Value / Label | V3 | `SAFE`, `DANGER: GAS`, `DANGER: TEMP`, `DANGER: GAS + TEMP` |
| LED | V4 | nyala = fan/relay aktif |
| Switch | V5 | manual fan on/off |

Cara kerja V5: switch ON memaksa fan menyala. Saat alarm gas/suhu, fan tetap
menyala dan buzzer berbunyi walaupun switch OFF — keselamatan selalu menang.

## 5. Hubungkan device

1. Template → **Devices** → **New Device** → **From Template**.
2. Salin Auth Token ke `src/secrets.h`.
3. Flash: `pio run -t upload` (atau tombol Upload di VS Code).
4. Cek Serial Monitor 115200: harus muncul `WiFi connected` lalu `Blynk connected`.
5. Buka dashboard mobile: device akan online dalam beberapa detik.

## 6. Kalau bermasalah

- **`Blynk not connected, retrying in background`** → token/template ID salah,
  atau WiFi belum tersambung. Alat tetap jalan offline (alarm lokal aktif).
- **`Invalid auth token`** di Serial → token tidak cocok dengan template.
- **Data tidak masuk** → cek tipe datastream (Integer vs Double vs String) dan
  pastikan VPin-nya sama.
- **Kuota pesan habis (free plan)** → firmware kirim tiap 2 detik. Naikkan
  `timer.setInterval(2000L, sensorTask)` menjadi `10000L` kalau perlu hemat kuota.
