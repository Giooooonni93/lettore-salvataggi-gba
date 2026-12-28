#!/usr/bin/env python3
"""Controlla che montaggio.csv realizzi lo schema elettrico, senza corti ne' fili mancanti.

Uso:  python3 hardware/verifica_montaggio.py
Da rilanciare ogni volta che si sposta un filo nella tabella.
"""
import csv
import sys
from pathlib import Path

NANO_SX = "D13 3V3 B0 A0 A1 A2 A3 A4 A5 A6 A7 VBUS B1 GND VIN".split()       # colonna d, righe 2-16
NANO_DX = "D12 D11 D10 D9 D8 D7 D6 D5 D4 D3 D2 GND2 RST D0 D1".split()       # colonna h, righe 2-16


def nodo(foro):
    """Fori collegati tra loro nella breadboard: meta' riga (a-e, f-j) oppure un binario."""
    if foro[0] in "+-":
        return foro
    return ("sx" if foro[0] in "abcde" else "dx") + foro[1:]


def pin():
    """Posizione di ogni pin dei componenti."""
    p = {f"Nano {n}": f"d{i + 2}" for i, n in enumerate(NANO_SX)}
    p.update({f"Nano {n}": f"h{i + 2}" for i, n in enumerate(NANO_DX)})
    for chip, riga, n in (("U2", 20, 16), ("U3", 30, 16), ("J1", 41, 32)):
        for i in range(n // 2):
            p[f"{chip} {i + 1}"] = f"e{riga + i}"
            p[f"{chip} {n - i}"] = f"f{riga + i}"
    return p


def schema():
    """Le reti dello schema elettrico."""
    q = [15, 1, 2, 3, 4, 5, 6, 7]  # pin di Q0...Q7 nel 74HC595
    reti = {
        "3,3 V": ["Nano 3V3", "U2 16", "U2 10", "U3 16", "U3 10", "J1 1"],
        "GND": ["Nano GND", "U2 8", "U2 13", "U3 8", "U3 13", "J1 32"],
        "DS": ["Nano D2", "U2 14"], "SH_CP": ["Nano D3", "U2 11", "U3 11"], "ST_CP": ["Nano D4", "U2 12", "U3 12"],
        "cascata": ["U2 9", "U3 14"], "/WR": ["Nano A3", "J1 3"], "/RD": ["Nano A1", "J1 4"],
        "/CS2": ["Nano A0", "J1 30"], "/CS ROM": ["J1 5"],
    }
    for k in range(8):
        reti[f"D{k}"] = [f"Nano D{5 + k}", f"J1 {22 + k}"]
        reti[f"AD{k}"] = [f"U2 {q[k]}", f"J1 {6 + k}"]
        reti[f"AD{8 + k}"] = [f"U3 {q[k]}", f"J1 {14 + k}"]
    return reti


def main():
    righe = list(csv.DictReader(open(Path(__file__).with_name("montaggio.csv"), encoding="utf-8")))
    padre = {}

    def radice(x):
        padre.setdefault(x, x)
        while padre[x] != x:
            x = padre[x]
        return x

    problemi, occupati = [], {f: n for n, f in pin().items()}
    for r in righe:
        for foro in (r["da"], r["a"]):
            if foro[0] in "+-":
                continue
            if foro in occupati:
                problemi.append(f"foro {foro} usato due volte: {occupati[foro]} e {r['sigla']}")
            occupati[foro] = r["sigla"]
        if r["gruppo"] not in ("resistenza", "condensatore"):
            padre[radice(nodo(r["da"]))] = radice(nodo(r["a"]))

    dove = {n: radice(nodo(f)) for n, f in pin().items()}
    reti, di_chi = schema(), {}
    for nome, membri in reti.items():
        gruppi = {dove[m] for m in membri}
        if len(gruppi) > 1:
            problemi.append(f"{nome}: non tutti collegati ({', '.join(membri)})")
        for g in gruppi:
            if g in di_chi:
                problemi.append(f"corto tra {di_chi[g]} e {nome}")
            di_chi[g] = nome
    usati = {m for membri in reti.values() for m in membri}
    for n in pin():
        if n not in usati and dove[n] in di_chi:
            problemi.append(f"{n} dovrebbe restare libero, invece e' su {di_chi[dove[n]]}")

    for sigla, rete in (("R1", "/WR"), ("R2", "/RD"), ("R3", "/CS ROM"), ("R4", "/CS2")):
        r = next((x for x in righe if x["sigla"] == sigla), None)
        if not r or {di_chi.get(radice(nodo(r[k]))) for k in ("da", "a")} != {rete, "3,3 V"}:
            problemi.append(f"{sigla} deve stare tra {rete} e 3,3 V")
    for sigla in ("C1", "C2", "C3"):
        r = next((x for x in righe if x["sigla"] == sigla), None)
        if not r or {di_chi.get(radice(nodo(r[k]))) for k in ("da", "a")} != {"3,3 V", "GND"}:
            problemi.append(f"{sigla} deve stare tra 3,3 V e GND")

    for p in problemi:
        print("PROBLEMA:", p)
    if not problemi:
        print(f"Montaggio corretto: {len(reti)} reti, nessun corto, pin liberi isolati.")
    sys.exit(1 if problemi else 0)


if __name__ == "__main__":
    main()
