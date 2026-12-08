# Pencari Kunci Bluetooth — ESP32 + Buzzer + LED

Kunci hilang di dalam rumah, dicari setengah jam tidak ketemu? Tag kecil
ini digantung di gantungan kunci. Dari HP kamu kirim perintah "CARI" lewat
Bluetooth, tag langsung membunyikan buzzer nyaring dan mengedipkan LED
sampai kuncimu ketemu — walau terselip di bawah bantal atau sofa.

Video penjelasan (60 detik):
link menyusul setelah upload

## Komponen

| Bagian | Keterangan |
|---|---|
| ESP32 DevKit | Otak tag, jadi BLE server bernama "PencariKunci" |
| Buzzer aktif | Bunyi saat perintah CARI diterima (GPIO26, aktif HIGH) |
| LED hijau + resistor 220 ohm | Berkedip bersama buzzer (GPIO25) |
| Baterai Li-ion 3,7 V | Catu tag |
| Modul step-up 5 V (MT3608) | Naikkan 3,7 V ke 5 V untuk pin VIN ESP32 |
| HP Android + aplikasi nRF Connect | Mengirim perintah CARI / BERHENTI via BLE |

## Wiring

| Dari | Ke |
|---|---|
| Buzzer (+) | ESP32 GPIO26 (aktif HIGH) |
| Buzzer (-) | GND |
| LED hijau (anoda) | ESP32 GPIO25 via resistor 220 ohm |
| LED hijau (katoda) | GND |
| Baterai Li-ion (+) | Modul step-up IN+ |
| Baterai Li-ion (-) | Modul step-up GND |
| Step-up OUT 5 V | ESP32 VIN 5 V |
| Step-up GND | GND |
| Semua GND | Digabung |

Skema lengkap: [schematic.png](schematic.png)

## Cara kerja

1. Pasang tag di gantungan kunci dan nyalakan. ESP32 mengiklankan diri
   sebagai BLE server bernama "PencariKunci".
2. Di HP, buka aplikasi pemindai BLE (misalnya nRF Connect), cari nama
   "PencariKunci", lalu sambung.
3. Tulis perintah `CARI` ke characteristic perintah
   (UUID `12345678-1234-1234-1234-1234567890ac`). Tag langsung membunyikan
   buzzer berpola bip-bip dan mengedipkan LED hijau.
4. Ikuti bunyinya sampai kunci ketemu. Buzzer berhenti sendiri setelah
   30 detik, atau kirim perintah `BERHENTI` untuk mematikannya lebih cepat.
5. Saat HP tersambung, LED menyala tetap sebagai tanda tag siap dicari.
   Saat HP putus, tag mengiklankan diri lagi secara otomatis.
6. Buzzer HANYA bunyi saat perintah diterima — di luar itu tag diam,
   jadi baterai awet. Jangkauan BLE di dalam ruangan sekitar 10 meter
   (tergantung dinding dan perabot).

## Konfigurasi (di awal sketch)

- `NAMA_BLE` ("PencariKunci") — nama tag yang muncul di pemindai BLE.
- `UUID_LAYANAN` / `UUID_PERINTAH` — UUID service dan characteristic.
- `PERINTAH_CARI` ("CARI") / `PERINTAH_BERHENTI` ("BERHENTI") — teks
  perintah yang ditulis HP ke characteristic.
- `DURASI_BUNYI_MS` (30000) — buzzer bunyi maksimal 30 detik per perintah.
- `BEEP_NYALA_MS` (300) / `BEEP_MATI_MS` (300) — pola bip-bip.

## Library yang dibutuhkan

Tidak ada library eksternal — sketch hanya memakai library BLE bawaan
core ESP32 4.0.0 (header `BLE.h`, API BLE v4.0). Perhatian: API BLE lama
(`BLEDevice.h`) sudah tidak ada di core 4.0.0; sketch ini memakai API
barunya (objek global `BLE`, callback berupa lambda).

## Compile

```sh
arduino-cli compile --fqbn esp32:esp32:esp32 PencariKunciBluetooth
```

Terverifikasi 8 Des 2026: sketch 1.124.665 byte (85% flash),
RAM 42.392 byte (12%), ESP32 core 4.0.0. Flash terpakai besar karena
stack Bluetooth Low Energy bawaan core.

## Lisensi

MIT — lihat [LICENSE](LICENSE).
