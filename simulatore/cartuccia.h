// Modello della Flash da 128 KB di una cartuccia GBA (protocollo a comandi).
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>

extern int g_errori;
inline void errore(const char *testo) {
  if (g_errori++ < 10) fprintf(stderr, "ERRORE: %s\n", testo);
}

struct Flash {
  uint8_t mem[131072];
  uint8_t produttore = 0xC2, dispositivo = 0x09;  // Macronix MX29L010
  int banco = 0;
  int stato = 0;                 // passi della sequenza di sblocco gia' ricevuti
  bool modoId = false, attesaBanco = false, attesaDato = false, cancella = false;
  int occupata = 0;              // letture ancora da fare prima che l'operazione finisca
  uint8_t valoreOccupata = 0;
  long programmati = 0, cancellati = 0;

  uint8_t leggi(uint16_t a) {
    if (occupata > 0) { occupata--; return valoreOccupata; }
    if (modoId && a == 0) return produttore;
    if (modoId && a == 1) return dispositivo;
    return mem[banco * 65536 + a];
  }

  void scrivi(uint16_t a, uint8_t v) {
    if (occupata > 0) errore("scrittura mentre la Flash e' occupata");
    if (attesaBanco) {
      attesaBanco = false;
      if (a == 0) banco = v & 1; else errore("numero del banco scritto all'indirizzo sbagliato");
      return;
    }
    if (attesaDato) {
      attesaDato = false;
      uint8_t &cella = mem[banco * 65536 + a];
      if ((cella & v) != v) errore("byte programmato senza cancellare prima il settore");
      cella &= v;                // programmare puo' solo portare bit da 1 a 0
      programmati++; occupata = 3; valoreOccupata = v ^ 0x80;
      return;
    }
    if (stato == 0) { if (a == 0x5555 && v == 0xAA) stato = 1; return; }
    if (stato == 1) { stato = (a == 0x2AAA && v == 0x55) ? 2 : 0; return; }
    stato = 0;                   // sblocco completo: questo e' il comando
    if (cancella) {
      cancella = false;
      if (v == 0x30) {
        memset(mem + banco * 65536 + (a & 0xF000), 0xFF, 4096);
        cancellati++; occupata = 40; valoreOccupata = 0x00;
      }
      return;
    }
    if (a != 0x5555) return;
    if (v == 0x90) modoId = true;
    else if (v == 0xF0) modoId = false;
    else if (v == 0xB0) attesaBanco = true;
    else if (v == 0xA0) attesaDato = true;
    else if (v == 0x80) cancella = true;
  }
};
