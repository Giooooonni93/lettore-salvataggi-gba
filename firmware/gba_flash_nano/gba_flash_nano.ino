// Lettore e scrittore del salvataggio Flash delle cartucce Game Boy Advance
// Scheda: Arduino Nano ESP32 (3,3 V). Gli indirizzi AD0-AD15 escono da due 74HC595 in cascata.
// Nell'IDE: scheda "Arduino Nano ESP32", Pin Numbering "By Arduino pin (default)".
//
// Comandi dal computer (un carattere):
//   'P'  risponde "GBA-FLASH 1" (prova di collegamento)
//   'I'  2 byte: codice produttore e codice dispositivo della Flash
//   'R'  131072 byte: tutto il salvataggio (banco 0, poi banco 1)
//   'W'  riscrive i 128 KB in 32 settori da 4 KB. Per ogni settore:
//        la scheda manda '>', riceve 4096 byte, cancella, programma, verifica
//        e risponde 'K' (ok), 'E' (errore della Flash) o 'T' (dati non arrivati)

const uint8_t PIN_SER   = D2;  // 74HC595 U2 pin 14 (DS)
const uint8_t PIN_SRCLK = D3;  // U2 e U3 pin 11 (SH_CP)
const uint8_t PIN_RCLK  = D4;  // U2 e U3 pin 12 (ST_CP)
const uint8_t DQ[8] = {D5, D6, D7, D8, D9, D10, D11, D12}; // dati D0-D7, pin 22-29 cartuccia
const uint8_t PIN_CS2 = A0;    // pin 30: selezione Flash
const uint8_t PIN_RD  = A1;    // pin 4
const uint8_t PIN_WR  = A3;    // pin 3
// /CS della ROM (pin 5) non va al Nano: e' tenuto alto da R3 verso 3,3 V

const uint16_t SECTOR = 4096;
uint8_t buf[SECTOR];
uint32_t lastAddress = 0x10000;  // nessun indirizzo ancora caricato nei 595

// Carica l'indirizzo nei due 74HC595: 16 bit dal piu' alto (AD15) al piu' basso (AD0)
void setAddress(uint16_t a) {
  if (a == lastAddress) return;
  for (int8_t i = 15; i >= 0; i--) {
    digitalWrite(PIN_SER, (a >> i) & 1);
    delayMicroseconds(1);
    digitalWrite(PIN_SRCLK, HIGH);   // il bit entra nel registro
    delayMicroseconds(1);
    digitalWrite(PIN_SRCLK, LOW);
  }
  digitalWrite(PIN_RCLK, HIGH);      // i 16 bit passano insieme sulle uscite
  delayMicroseconds(1);
  digitalWrite(PIN_RCLK, LOW);
  lastAddress = a;
}

void dataInput() {
  for (uint8_t i = 0; i < 8; i++) pinMode(DQ[i], INPUT);
}

void dataOutput(uint8_t v) {
  for (uint8_t i = 0; i < 8; i++) {
    pinMode(DQ[i], OUTPUT);
    digitalWrite(DQ[i], (v >> i) & 1);
  }
}

uint8_t readByte(uint16_t a) {
  setAddress(a);
  digitalWrite(PIN_CS2, LOW);
  digitalWrite(PIN_RD, LOW);
  delayMicroseconds(1);
  uint8_t v = 0;
  for (uint8_t i = 0; i < 8; i++) if (digitalRead(DQ[i])) v |= 1 << i;
  digitalWrite(PIN_RD, HIGH);
  digitalWrite(PIN_CS2, HIGH);
  return v;
}

void writeByte(uint16_t a, uint8_t v) {
  setAddress(a);
  dataOutput(v);               // il bus dati e' un'uscita solo qui, con /RD alto
  digitalWrite(PIN_CS2, LOW);
  digitalWrite(PIN_WR, LOW);
  delayMicroseconds(1);
  digitalWrite(PIN_WR, HIGH);  // la Flash memorizza indirizzo e dato su questo fronte
  digitalWrite(PIN_CS2, HIGH);
  dataInput();
}

// Sequenza di sblocco + comando
void command(uint8_t c) {
  writeByte(0x5555, 0xAA);
  writeByte(0x2AAA, 0x55);
  writeByte(0x5555, c);
}

void selectBank(uint8_t b) {
  command(0xB0);
  writeByte(0x0000, b);
}

// Attende che la Flash abbia finito: rilegge finche' trova il valore atteso
bool waitFor(uint16_t a, uint8_t v, uint32_t ms) {
  uint32_t t0 = millis();
  while (readByte(a) != v) {
    if (millis() - t0 > ms) return false;
  }
  return true;
}

void readId() {
  command(0x90);               // entra in modalita' identificazione
  delay(20);
  uint8_t maker = readByte(0x0000);
  uint8_t device = readByte(0x0001);
  command(0xF0);               // esce dalla modalita' identificazione
  delay(20);
  Serial.write(maker);
  Serial.write(device);
}

void readAll() {
  for (uint8_t b = 0; b < 2; b++) {
    selectBank(b);
    for (uint32_t a = 0; a < 0x10000; a += 256) {
      for (uint16_t i = 0; i < 256; i++) buf[i] = readByte(a + i);
      Serial.write(buf, 256);  // spedisce a blocchi da 256 byte
    }
  }
  selectBank(0);
}

bool receive(uint8_t *p, uint16_t n, uint32_t ms) {
  uint32_t t0 = millis();
  uint16_t i = 0;
  while (i < n) {
    if (Serial.available()) { p[i++] = Serial.read(); t0 = millis(); }
    else if (millis() - t0 > ms) return false;
  }
  return true;
}

bool writeSector(uint8_t s) {
  uint8_t bank = s / 16;
  uint16_t base = (s % 16) * SECTOR;
  selectBank(bank);
  // cancellazione del settore da 4 KB: tutti i byte tornano FFh
  command(0x80);
  writeByte(0x5555, 0xAA);
  writeByte(0x2AAA, 0x55);
  writeByte(base, 0x30);
  if (!waitFor(base, 0xFF, 2000)) { command(0xF0); return false; }
  // programmazione byte per byte (i byte FFh sono gia' a posto)
  for (uint16_t i = 0; i < SECTOR; i++) {
    if (buf[i] == 0xFF) continue;
    command(0xA0);
    writeByte(base + i, buf[i]);
    if (!waitFor(base + i, buf[i], 50)) { command(0xF0); return false; }
  }
  // verifica
  for (uint16_t i = 0; i < SECTOR; i++) {
    if (readByte(base + i) != buf[i]) return false;
  }
  return true;
}

void writeAll() {
  for (uint8_t s = 0; s < 32; s++) {
    Serial.write('>');
    if (!receive(buf, SECTOR, 5000)) { Serial.write('T'); selectBank(0); return; }
    bool ok = writeSector(s);
    Serial.write(ok ? 'K' : 'E');
    if (!ok) { selectBank(0); return; }
  }
  selectBank(0);
}

void setup() {
  // Controlli a riposo (alti). Prima pinMode, poi digitalWrite: sull'ESP32 (core 3.x)
  // un digitalWrite fatto prima di pinMode viene ignorato.
  // /CS2 per ultimo: finche' R4 lo tiene alto, la Flash ignora /RD e /WR.
  pinMode(PIN_RD, OUTPUT);  digitalWrite(PIN_RD, HIGH);
  pinMode(PIN_WR, OUTPUT);  digitalWrite(PIN_WR, HIGH);
  pinMode(PIN_CS2, OUTPUT); digitalWrite(PIN_CS2, HIGH);
  pinMode(PIN_SER, OUTPUT);
  pinMode(PIN_SRCLK, OUTPUT); digitalWrite(PIN_SRCLK, LOW);
  pinMode(PIN_RCLK, OUTPUT);  digitalWrite(PIN_RCLK, LOW);
  dataInput();
  setAddress(0);
  Serial.begin(115200);
}

void loop() {
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c == 'P') Serial.print("GBA-FLASH 1");
  else if (c == 'I') readId();
  else if (c == 'R') readAll();
  else if (c == 'W') writeAll();
}
