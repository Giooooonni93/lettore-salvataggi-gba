#!/usr/bin/env python3
"""Prova gli sketch e il programma per il computer su una cartuccia simulata.

Uso:  python3 simulatore/prova.py

Servono un compilatore C++ (g++ o clang++) e pyserial. Funziona su Linux e macOS;
su Windows si usa dentro WSL. Non serve nessun salvataggio vero: le immagini sono
generate dal programma.
"""
import os
import pty
import random
import shutil
import signal
import subprocess
import sys
import tempfile
import tty
from pathlib import Path

QUI = Path(__file__).resolve().parent
RADICE = QUI.parent
SKETCH = RADICE / "firmware/gba_flash_nano/gba_flash_nano.ino"
SKETCH_595 = RADICE / "firmware/test_595/test_595.ino"
PROGRAMMA = RADICE / "pc/gba_salvataggio.py"
MACRONIX, SANYO, PICCOLA = ("C2", "09"), ("62", "13"), ("C2", "1C")
esiti = []


def controlla(nome, ok, dettagli=""):
    esiti.append(ok)
    print(("  OK      " if ok else "  FALLITO ") + nome)
    if not ok and dettagli:
        print("    " + dettagli.strip().replace("\n", "\n    "))


def compila(sketch, uscita):
    cxx = shutil.which("g++") or shutil.which("clang++") or sys.exit("Serve un compilatore C++ (g++ o clang++).")
    subprocess.run([cxx, "-std=c++17", "-O2", f"-I{QUI}", f'-DSKETCH="{sketch}"', str(QUI / "main.cpp"), "-o", str(uscita)], check=True)


def immagine(seme):
    """128 KB casuali con la firma dei salvataggi Pokemon nei primi 14 settori."""
    dati = bytearray(random.Random(seme).randbytes(131072))
    for s in range(14):
        dati[s * 4096 + 0xFF8:s * 4096 + 0xFFC] = b"\x25\x20\x01\x08"
    dati[0x1E000:] = b"\xff" * 0x2000  # zona mai scritta
    return bytes(dati)


def sessione(sim, cartella, contenuto, chip, comandi):
    """Avvia la cartuccia, esegue i comandi, restituisce (uscite, cartuccia finale, stato del bus)."""
    (cartella / "iniziale.bin").write_bytes(contenuto)
    padrone, schiavo = pty.openpty()
    tty.setraw(schiavo)
    proc = subprocess.Popen([str(sim), "leggi-scrivi", "iniziale.bin", "finale.bin", *chip], cwd=cartella,
                            pass_fds=[padrone], env={**os.environ, "SIM_FD": str(padrone)},
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    uscite = []
    for argomenti in comandi:
        r = subprocess.run([sys.executable, str(PROGRAMMA), os.ttyname(schiavo), *argomenti], cwd=cartella,
                           input="SI\n", capture_output=True, text=True, timeout=300)
        uscite.append(r.stdout + r.stderr)
    proc.send_signal(signal.SIGTERM)
    bus = proc.communicate(timeout=30)[0]
    os.close(padrone)
    os.close(schiavo)
    return uscite, (cartella / "finale.bin").read_bytes(), bus, proc.returncode == 0


def main():
    vecchia, nuova = immagine(1), immagine(2)
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        (tmp / "nuovo.sav").write_bytes(nuova)

        print("test_595")
        compila(SKETCH_595, tmp / "sim595")
        r = subprocess.run([str(tmp / "sim595"), "595"], capture_output=True, text=True, timeout=30)
        controlla("una sola linea alta alla volta, da AD0 ad AD15", r.returncode == 0, r.stdout + r.stderr)

        compila(SKETCH, tmp / "sim")
        for nome, chip in (("Macronix 128 KB", MACRONIX), ("Sanyo 128 KB", SANYO)):
            print(f"gba_flash_nano, Flash {nome}")
            u, finale, bus, pulito = sessione(tmp / "sim", tmp, vecchia, chip,
                                              [["id"], ["leggi", "copia.sav"], ["scrivi", "nuovo.sav"]])
            controlla("chip riconosciuto", nome.split()[0] in u[0], u[0])
            controlla("lettura doppia identica alla cartuccia",
                      "Due letture identiche" in u[1] and (tmp / "copia.sav").read_bytes() == vecchia, u[1])
            copie = list(tmp.glob("backup-*.sav"))
            controlla("copia di sicurezza prima di scrivere", len(copie) == 1 and copie[0].read_bytes() == vecchia, u[2])
            controlla("scrittura e verifica", "Verifica completa" in u[2] and finale == nuova, u[2])
            controlla("nessun errore sul bus", pulito, bus)
            for c in copie:
                c.unlink()

        print("gba_flash_nano, Flash da 64 KB (altri giochi)")
        u, finale, bus, _ = sessione(tmp / "sim", tmp, vecchia, PICCOLA, [["scrivi", "nuovo.sav"]])
        controlla("scrittura rifiutata, cartuccia intatta", "scrittura annullata" in u[0] and finale == vecchia, u[0])

        print("Controprova: indirizzo spedito al contrario")
        testo = SKETCH.read_text()
        giusto, sbagliato = "for (int8_t i = 15; i >= 0; i--)", "for (int8_t i = 0; i < 16; i++)"
        if giusto in testo:
            (tmp / "sbagliato.ino").write_text(testo.replace(giusto, sbagliato))
            compila(tmp / "sbagliato.ino", tmp / "sim_sbagliato")
            u, finale, bus, _ = sessione(tmp / "sim_sbagliato", tmp, vecchia, MACRONIX, [["scrivi", "nuovo.sav"]])
            controlla("l'errore viene scoperto prima di scrivere", "scrittura annullata" in u[0] and finale == vecchia, u[0])
        else:
            print("  saltata: setAddress e' stata riscritta")

    print(f"\n{sum(esiti)} prove superate su {len(esiti)}")
    sys.exit(0 if all(esiti) else 1)


if __name__ == "__main__":
    main()
