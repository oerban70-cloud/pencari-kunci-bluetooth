// PencariKunciBluetooth.ino — Tag pencari kunci Bluetooth (BLE)
//
// Cara kerja:
//   Tag kecil ini digantung di gantungan kunci. ESP32 jadi BLE server
//   dengan nama "PencariKunci". Dari HP, buka aplikasi pemindai BLE
//   (misalnya nRF Connect), sambung ke tag, lalu tulis perintah "CARI"
//   ke characteristic-nya. Tag langsung membunyikan buzzer berpola
//   bip-bip dan mengedipkan LED selama DURASI_BUNYI_MS, jadi kunci
//   ketemu walau terselip di bawah bantal atau sofa. Kirim perintah
//   "BERHENTI" (atau tunggu sampai durasi habis) untuk mematikan bunyi.
//   Jangkauan BLE di dalam ruangan sekitar 10 meter (tergantung dinding
//   dan perabot). Buzzer HANYA bunyi saat perintah diterima — di luar
//   itu tag diam, jadi baterai awet.
//
// Pin (ESP32 DevKit):
//   GPIO26 : buzzer aktif (HIGH = bunyi)
//   GPIO25 : LED via resistor 220 ohm ke GND
//
// Daya: baterai Li-ion 3,7 V + modul step-up 5 V ke pin VIN ESP32
// (atau powerbank 5 V lewat port USB saat pengujian di meja).
//
// Catatan: sketch ini memakai API BLE core ESP32 4.0.0 (header BLE.h,
// objek global BLE, callback berupa lambda) — API BLEDevice lama
// sudah tidak ada di core ini.

#include <BLE.h>

// ---------- pin ----------
const uint8_t PIN_BUZZER = 26;  // buzzer aktif, HIGH = bunyi
const uint8_t PIN_LED    = 25;  // LED via resistor 220 ohm ke GND

// ---------- konstanta (tanpa magic number) ----------
const char*    NAMA_BLE            = "PencariKunci";  // nama tag di pemindai BLE
const BLEUUID  UUID_LAYANAN        = BLEUUID("12345678-1234-1234-1234-1234567890ab");
const BLEUUID  UUID_PERINTAH       = BLEUUID("12345678-1234-1234-1234-1234567890ac");
const char*    PERINTAH_CARI       = "CARI";     // tulis ini -> buzzer bunyi
const char*    PERINTAH_BERHENTI   = "BERHENTI"; // tulis ini -> buzzer mati
const uint32_t DURASI_BUNYI_MS     = 30000;  // buzzer bunyi maks 30 detik per perintah
const uint32_t BEEP_NYALA_MS       = 300;    // durasi tiap bip (ms)
const uint32_t BEEP_MATI_MS        = 300;    // jeda antar bip (ms)
const uint32_t INTERVAL_SERIAL_MS  = 1000;   // jeda log status ke Serial (ms)

// ---------- state ----------
bool     sedangMencari      = false;  // buzzer sedang berbunyi
bool     bunyiNyala         = false;  // fase bip sedang ON
bool     perangkatTerhubung = false;  // HP sedang tersambung BLE
uint32_t mulaiMencariMs    = 0;      // awal bunyi (untuk batas durasi)
uint32_t terakhirGantiMs   = 0;      // awal fase bip/jeda terakhir
uint32_t terakhirSerialMs  = 0;      // log status terakhir

// Mulai membunyikan buzzer + LED berkedip
void mulaiMencari() {
  sedangMencari = true;
  bunyiNyala = true;
  mulaiMencariMs = millis();
  terakhirGantiMs = millis();
  digitalWrite(PIN_BUZZER, HIGH);
  digitalWrite(PIN_LED, HIGH);
  Serial.println("Perintah CARI diterima: buzzer bunyi!");
}

// Matikan buzzer + LED
void berhentiMencari() {
  sedangMencari = false;
  bunyiNyala = false;
  digitalWrite(PIN_BUZZER, LOW);
  digitalWrite(PIN_LED, LOW);
  Serial.println("Pencarian berhenti.");
}

// Pola bip-bip non-blocking: ganti fase tiap BEEP_NYALA_MS / BEEP_MATI_MS
void jalankanBunyi() {
  if (!sedangMencari) {
    return;
  }
  uint32_t sekarang = millis();
  if (sekarang - mulaiMencariMs >= DURASI_BUNYI_MS) {
    berhentiMencari();
    Serial.println("Durasi bunyi habis (30 detik).");
    return;
  }
  uint32_t durasiFase = bunyiNyala ? BEEP_NYALA_MS : BEEP_MATI_MS;
  if (sekarang - terakhirGantiMs >= durasiFase) {
    bunyiNyala = !bunyiNyala;
    terakhirGantiMs = sekarang;
    digitalWrite(PIN_BUZZER, bunyiNyala ? HIGH : LOW);
    digitalWrite(PIN_LED, bunyiNyala ? HIGH : LOW);
  }
}

// LED menyala tetap saat HP tersambung (tanda tag siap dicari)
void tampilkanStatusKoneksi() {
  if (sedangMencari) {
    return;  // LED dipakai pola bip saat mencari
  }
  digitalWrite(PIN_LED, perangkatTerhubung ? HIGH : LOW);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
  digitalWrite(PIN_LED, LOW);

  BLE.begin(NAMA_BLE);

  BLEServer server = BLE.createServer();
  server.onConnect([](BLEServer& s, const BLEConnInfo& conn) {
    perangkatTerhubung = true;
    Serial.println("HP tersambung.");
  });
  server.onDisconnect([](BLEServer& s, const BLEConnInfo& conn, uint8_t reason) {
    perangkatTerhubung = false;
    berhentiMencari();
    Serial.println("HP putus, advertising jalan lagi.");
  });
  server.advertiseOnDisconnect(true);

  BLEService layanan = server.createService(UUID_LAYANAN);
  BLECharacteristic perintah = layanan.createCharacteristic(
      UUID_PERINTAH, BLEProperty::Write, BLEPermission::WriteOpen);
  perintah.onWrite([](BLECharacteristic& chr, const BLEConnInfo& conn) {
    size_t panjang = 0;
    const uint8_t* data = chr.getValue(&panjang);
    String nilai = String((const char*)data, panjang);
    if (nilai == PERINTAH_CARI) {
      mulaiMencari();
    } else if (nilai == PERINTAH_BERHENTI) {
      berhentiMencari();
    } else {
      Serial.print("Perintah tidak dikenal: ");
      Serial.println(nilai);
    }
  });
  server.start();

  BLE.getAdvertising().addServiceUUID(UUID_LAYANAN);
  BLE.startAdvertising();
  Serial.println("Tag PencariKunci siap. Cari nama 'PencariKunci' di nRF Connect.");
}

void loop() {
  jalankanBunyi();
  tampilkanStatusKoneksi();

  if (millis() - terakhirSerialMs >= INTERVAL_SERIAL_MS) {
    terakhirSerialMs = millis();
    Serial.print("Status: ");
    Serial.print(sedangMencari ? "MENCARI" : "siaga");
    Serial.print(" | HP: ");
    Serial.println(perangkatTerhubung ? "tersambung" : "belum tersambung");
  }
}
