// Esegue uno sketch sulla cartuccia simulata. Lo compila e lo avvia prova.py.
//   sim leggi-scrivi IMMAGINE FINALE PRODUTTORE DISPOSITIVO
//   sim 595
#include <csignal>
#include "Arduino.h"

int g_errori = 0;
Flash g_flash;
int g_modo[32], g_livello[32], g_prima[32];
bool g_configurato[32];
uint16_t g_registro = 0x1234, g_indirizzo = 0xBEEF;  // all'accensione i 595 sono a caso
uint8_t g_letto;
void (*g_suDelay)() = nullptr;
SerialeFinta Serial;

#include SKETCH

static const char *g_finale;

static void fine(int) {
  if (FILE *f = fopen(g_finale, "wb")) { fwrite(g_flash.mem, 1, sizeof g_flash.mem, f); fclose(f); }
  printf("errori=%d programmati=%ld cancellati=%ld\n", g_errori, g_flash.programmati, g_flash.cancellati);
  fflush(stdout);
  _exit(g_errori ? 1 : 0);
}

static void passo595() {
  static int bit = 0;
  if (g_indirizzo != 1u << bit) {
    printf("passo %d: atteso solo AD%d alto, uscite = %04X\n", bit, bit, g_indirizzo);
    _exit(1);
  }
  if (++bit == 16) _exit(g_errori ? 1 : 0);
}

int main(int argc, char **argv) {
  for (int &l : g_prima) l = 1;
  if (argc == 2) {
    g_suDelay = passo595;
  } else {
    FILE *f = fopen(argv[2], "rb");
    if (!f || fread(g_flash.mem, 1, sizeof g_flash.mem, f) != sizeof g_flash.mem) return 2;
    fclose(f);
    g_finale = argv[3];
    g_flash.produttore = strtol(argv[4], nullptr, 16);
    g_flash.dispositivo = strtol(argv[5], nullptr, 16);
    signal(SIGTERM, fine);
  }
  setup();
  for (;;) loop();
}
