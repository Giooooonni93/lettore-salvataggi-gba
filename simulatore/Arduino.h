// Finto Arduino Nano ESP32 collegato a due 74HC595 e a una cartuccia simulata.
// Ogni pinMode/digitalWrite aggiorna il bus e segnala gli errori elettrici.
#pragma once
#include <chrono>
#include <cstdlib>
#include <poll.h>
#include <string>
#include <unistd.h>
#include "cartuccia.h"

#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1

enum { D0, D1, D2, D3, D4, D5, D6, D7, D8, D9, D10, D11, D12, D13, A0 = 17, A1, A2, A3, A4, A5, A6, A7 };

// Collegamenti del progetto
const int SER = D2, SRCLK = D3, RCLK = D4, CS2 = A0, RD = A1, WR = A3;
const int DATI[8] = {D5, D6, D7, D8, D9, D10, D11, D12};

extern Flash g_flash;
extern int g_modo[32], g_livello[32], g_prima[32];
extern bool g_configurato[32];     // pinMode gia' chiamato almeno una volta
extern uint16_t g_registro, g_indirizzo;  // 74HC595: bit in ingresso e uscite
extern uint8_t g_letto;
extern void (*g_suDelay)();

// Un pin non ancora in uscita e' tenuto alto dalla resistenza di pull-up
inline int livello(int p) { return g_modo[p] == OUTPUT ? g_livello[p] : 1; }
inline bool scende(int p) { return g_prima[p] == 1 && livello(p) == 0; }
inline bool sale(int p) { return g_prima[p] == 0 && livello(p) == 1; }

inline void aggiorna() {
  bool sel = !livello(CS2);
  int uscite = 0;
  for (int p : DATI) uscite += g_modo[p] == OUTPUT;

  if (sale(SRCLK)) g_registro = (uint16_t)(g_registro << 1 | livello(SER));
  if (sale(RCLK)) {
    if (sel) errore("indirizzo cambiato con /CS2 basso");
    g_indirizzo = g_registro;
  }
  if (sel && !livello(RD) && !livello(WR)) errore("/RD e /WR bassi insieme");
  if (sel && !livello(RD) && uscite) errore("conflitto sul bus dati durante una lettura");
  if (sel && scende(WR) && uscite != 8) errore("bus dati flottante durante una scrittura");
  if (sel && scende(RD)) g_letto = g_flash.leggi(g_indirizzo);
  if (sel && sale(WR)) {
    uint8_t v = 0;
    for (int i = 0; i < 8; i++) v |= livello(DATI[i]) << i;
    g_flash.scrivi(g_indirizzo, v);
  }
  for (int p = 0; p < 32; p++) g_prima[p] = livello(p);
}

inline void pinMode(int p, int m) { g_modo[p] = m; g_configurato[p] = true; aggiorna(); }

inline void digitalWrite(int p, int v) {
  // Come il core ESP32 3.x: senza un pinMode precedente la scrittura e' ignorata
  if (!g_configurato[p]) { errore("digitalWrite prima di pinMode: ignorato"); return; }
  g_livello[p] = v ? 1 : 0;
  aggiorna();
}

inline int digitalRead(int p) {
  for (int i = 0; i < 8; i++)
    if (DATI[i] == p) {
      if (livello(CS2) || livello(RD)) { errore("lettura con /CS2 o /RD alto"); return 1; }
      return g_letto >> i & 1;
    }
  return livello(p);
}

inline uint32_t millis() {
  using namespace std::chrono;
  static auto t0 = steady_clock::now();
  return duration_cast<milliseconds>(steady_clock::now() - t0).count();
}
inline void delay(uint32_t) { if (g_suDelay) g_suDelay(); }
inline void delayMicroseconds(uint32_t) {}

// Porta seriale: collegata al programma Python tramite uno pseudo-terminale
struct SerialeFinta {
  int fd = -1, testa = 0, coda = 0;
  uint8_t buf[65536];
  void begin(long) { if (const char *s = getenv("SIM_FD")) fd = atoi(s); }
  int available() {
    pollfd p{fd, POLLIN, 0};
    while (poll(&p, 1, 0) > 0 && (p.revents & POLLIN)) {
      uint8_t t[4096];
      int n = ::read(fd, t, sizeof t);
      if (n <= 0) break;
      for (int i = 0; i < n; i++) buf[coda++ & 65535] = t[i];
    }
    if (coda == testa) usleep(50);
    return coda - testa;
  }
  int read() { return buf[testa++ & 65535]; }
  void write(const uint8_t *b, size_t n) {
    while (fd >= 0 && n) {
      int k = ::write(fd, b, n);
      if (k > 0) { b += k; n -= k; } else usleep(10);
    }
  }
  void write(uint8_t b) { write(&b, 1); }
  void print(const char *s) { write((const uint8_t *)s, strlen(s)); }
  void print(int v) { print(std::to_string(v).c_str()); }
  void println(int v) { print(v); print("\r\n"); }
  void println(const char *s) { print(s); print("\r\n"); }
};
extern SerialeFinta Serial;
