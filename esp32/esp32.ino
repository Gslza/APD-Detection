/*
  KENDALI 3 RELAY ESP32 DARI DETEKSI APD (pyserial / USB)

  Pemetaan:
    Relay 1 -> Boot   -> GPIO 23
    Relay 2 -> Helmet -> GPIO 22
    Relay 3 -> Vest   -> GPIO 21

  Protokol serial (115200 baud, diakhiri newline):
    Python -> ESP32 : "101\n"   (1 = ON, 0 = OFF; urutan Relay 1,2,3)
    ESP32  -> Python: "ACK:101" jika perintah valid
                      "ERR:format" jika perintah tidak valid
    "?"              : ESP32 membalas status saat ini "ACK:xyz"

  Catatan: simpan file ini di folder bernama "esp32_relay" (nama folder
  harus sama dengan nama file .ino).
*/

// ---------------- KONFIGURASI ----------------
const uint8_t JUMLAH_RELAY = 3;
const int RELAY_PIN[JUMLAH_RELAY] = {23, 22, 21};

// true  = modul relay active-low  (relay menyala saat pin LOW)
// false = modul relay active-high (relay menyala saat pin HIGH)
// Kebanyakan modul relay 3.3V/5V murah adalah ACTIVE-LOW.
const bool ACTIVE_LOW = true;

const unsigned long BAUDRATE = 115200;
// ---------------------------------------------

bool relayState[JUMLAH_RELAY] = {false, false, false};
String buffer = "";

// Tulis status ke pin sesuai jenis modul relay
void setRelay(uint8_t i, bool on) {
  relayState[i] = on;
  digitalWrite(RELAY_PIN[i], (on != ACTIVE_LOW) ? HIGH : LOW);
}

String statusString() {
  String s = "";
  for (uint8_t i = 0; i < JUMLAH_RELAY; i++) {
    s += relayState[i] ? '1' : '0';
  }
  return s;
}

void prosesPerintah(String cmd) {
  cmd.trim();

  // Cek status
  if (cmd == "?") {
    Serial.println("ACK:" + statusString());
    return;
  }

  // Validasi: harus 3 karakter dan hanya '0' atau '1'
  bool valid = (cmd.length() == JUMLAH_RELAY);
  for (uint8_t i = 0; valid && i < JUMLAH_RELAY; i++) {
    if (cmd[i] != '0' && cmd[i] != '1') valid = false;
  }

  if (!valid) {
    Serial.println("ERR:format");
    return;
  }

  for (uint8_t i = 0; i < JUMLAH_RELAY; i++) {
    setRelay(i, cmd[i] == '1');
  }

  Serial.println("ACK:" + statusString());
}

void setup() {
  Serial.begin(BAUDRATE);

  for (uint8_t i = 0; i < JUMLAH_RELAY; i++) {
    // Set level OFF lebih dulu SEBELUM pinMode(OUTPUT)
    // supaya relay tidak berkedip saat ESP32 baru menyala.
    digitalWrite(RELAY_PIN[i], ACTIVE_LOW ? HIGH : LOW);
    pinMode(RELAY_PIN[i], OUTPUT);
    setRelay(i, false);  // semua relay mati saat awal
  }

  Serial.println("READY");
}

void loop() {
  // Baca serial tanpa memblokir program
  while (Serial.available()) {
    char c = Serial.read();

    if (c == '\n' || c == '\r') {
      if (buffer.length() > 0) {
        prosesPerintah(buffer);
        buffer = "";
      }
    } else if (buffer.length() < 16) {
      buffer += c;
    }
  }
}