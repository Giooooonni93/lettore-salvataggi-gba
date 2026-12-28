#!/usr/bin/env python3
"""Programma per il lettore di salvataggi GBA costruito con Arduino Nano ESP32.

Uso:
  python3 gba_salvataggio.py PORTA id
  python3 gba_salvataggio.py PORTA leggi  copia.sav
  python3 gba_salvataggio.py PORTA scrivi nuovo.sav

PORTA: su Mac /dev/cu.usbmodemXXXX, su Windows COM3 (o simile), su Linux /dev/ttyACM0.
Serve la libreria pyserial:  pip3 install pyserial
"""
import sys
import time
import serial

SIZE = 128 * 1024
SECTOR = 4096
CHIPS = {
    (0xC2, 0x09): "Macronix MX29L010, 128 KB",
    (0x62, 0x13): "Sanyo LE26FV10N1TS, 128 KB",
    (0xC2, 0x1C): "Macronix MX29L512, 64 KB",
    (0xBF, 0xD4): "SST 39VF512, 64 KB",
    (0x32, 0x1B): "Panasonic MN63F805MNP, 64 KB",
    (0x1F, 0x3D): "Atmel AT29LV512, 64 KB",
}


def connect(port):
    s = serial.Serial(port, 115200, timeout=2)
    time.sleep(2.5)  # attesa che la scheda sia pronta dopo l'apertura della porta
    s.reset_input_buffer()
    s.write(b"P")
    if s.read(11) != b"GBA-FLASH 1":
        sys.exit("La scheda non risponde: controlla la porta e che lo sketch sia caricato.")
    return s


def read_exact(s, n, timeout):
    data = bytearray()
    end = time.time() + timeout
    while len(data) < n and time.time() < end:
        data += s.read(n - len(data))
    return bytes(data)


def chip_id(s):
    s.write(b"I")
    r = read_exact(s, 2, 5)
    if len(r) < 2:
        sys.exit("Nessuna risposta alla lettura dell'ID.")
    name = CHIPS.get((r[0], r[1]))
    print(f"ID Flash: produttore {r[0]:02X}h, dispositivo {r[1]:02X}h -> {name or 'sconosciuto'}")
    if r in (b"\xff\xff", b"\x00\x00"):
        print("Nessun chip risponde: controlla alimentazione, /CS2, /RD e il bus dati.")
    return name


def read_save(s):
    s.write(b"R")
    t0 = time.time()
    data = read_exact(s, SIZE, 120)
    if len(data) != SIZE:
        sys.exit(f"Lettura interrotta: ricevuti {len(data)} byte su {SIZE}.")
    print(f"Letti {SIZE} byte in {time.time() - t0:.1f} s")
    return data


def gen3_sectors(data):
    """Quanti settori da 4 KB portano la firma dei salvataggi Pokemon di 3a generazione."""
    return sum(1 for i in range(28) if data[i * SECTOR + 0xFF8:i * SECTOR + 0xFFC] == b"\x25\x20\x01\x08")


def cmd_leggi(s, path):
    a = read_save(s)
    b = read_save(s)
    with open(path, "wb") as f:
        f.write(a)
    print(f"Salvato in {path}")
    if a != b:
        diff = sum(1 for x, y in zip(a, b) if x != y)
        print(f"ATTENZIONE: due letture diverse in {diff} byte. Controlla i collegamenti prima di scrivere.")
    else:
        print("Due letture identiche: OK")
    print(f"Settori con firma Pokemon Gen 3: {gen3_sectors(a)} su 28 (una cartuccia usata ne ha 14 o 28)")


def cmd_scrivi(s, path):
    data = open(path, "rb").read()
    if len(data) != SIZE:
        sys.exit(f"Il file deve essere di {SIZE} byte, questo ne ha {len(data)}.")
    name = chip_id(s)
    if not name or "128 KB" not in name:
        sys.exit("Serve una Flash da 128 KB riconosciuta: scrittura annullata.")
    backup = time.strftime("backup-%Y%m%d-%H%M%S.sav")
    print("Copia di sicurezza della cartuccia...")
    old = read_save(s)
    with open(backup, "wb") as f:
        f.write(old)
    print(f"Copia salvata in {backup}")
    if input(f"Scrivo {path} sulla cartuccia? Scrivi SI per confermare: ").strip().upper() != "SI":
        sys.exit("Annullato.")
    s.write(b"W")
    for sec in range(32):
        if read_exact(s, 1, 10) != b">":
            sys.exit(f"La scheda non e' pronta al settore {sec}.")
        s.write(data[sec * SECTOR:(sec + 1) * SECTOR])
        r = read_exact(s, 1, 60)
        if r != b"K":
            sys.exit(f"Errore al settore {sec} (risposta {r!r}). La copia di sicurezza e' in {backup}.")
        print(f"\rSettore {sec + 1}/32 scritto", end="", flush=True)
    print()
    if read_save(s) == data:
        print("Verifica completa: la cartuccia contiene esattamente il file. Fatto!")
    else:
        print(f"ATTENZIONE: la verifica finale non coincide. La copia di sicurezza e' in {backup}.")


def main():
    if len(sys.argv) < 3 or sys.argv[2] not in ("id", "leggi", "scrivi") or (sys.argv[2] != "id" and len(sys.argv) < 4):
        sys.exit(__doc__)
    s = connect(sys.argv[1])
    if sys.argv[2] == "id":
        chip_id(s)
    elif sys.argv[2] == "leggi":
        cmd_leggi(s, sys.argv[3])
    else:
        cmd_scrivi(s, sys.argv[3])


if __name__ == "__main__":
    main()
