# Lettore di salvataggi GBA

Un lettore e scrittore fai da te per i salvataggi delle cartucce Game Boy Advance con Flash da 128 KB, come Pokémon Rosso Fuoco. È un progetto didattico per una scuola superiore di elettronica e robotica: un Arduino Nano ESP32, due registri a scorrimento 74HC595 e una breadboard.

![Vista breadboard](hardware/vista_breadboard.svg)

> **Stato:** il codice supera le prove su una cartuccia simulata e compila per il Nano ESP32. Non è ancora stato provato su hardware reale: usate prima una cartuccia sacrificabile.

## Come funziona

Il computer manda un comando via USB. Il Nano lo traduce in impulsi sul bus della cartuccia: mette l'indirizzo sulle 16 linee AD0–AD15 (tramite i 74HC595), abbassa /CS2 e poi /RD per leggere o /WR per scrivere. Il gioco nella ROM non viene toccato.

## Cosa c'è qui

| Cartella | Contenuto |
| --- | --- |
| [`firmware/`](firmware) | `gba_flash_nano`, lo sketch principale, e `test_595`, il collaudo dei registri |
| [`pc/`](pc) | `gba_salvataggio.py`, il programma per Windows, macOS e Linux |
| [`hardware/`](hardware) | Schema, vista breadboard, lista componenti, tabella di montaggio |
| [`simulatore/`](simulatore) | Una cartuccia virtuale per provare il codice senza hardware |

## Sicurezza

1. **Solo 3,3 V.** Il Nano ESP32 va bene; Arduino Uno e Mega (5 V) possono danneggiare la Flash. Non usate mai il pin VBUS.
2. La cartuccia si inserisce e si toglie **con il cavo USB staccato**.
3. Nessuna scrittura senza due letture identiche, salvate su due supporti diversi.
4. La cartuccia a cui tenete si collega solo dopo che tutto ha funzionato su quella di prova.

## Preparazione

- **Arduino IDE:** installate il pacchetto "Arduino ESP32 Boards", scegliete la scheda "Arduino Nano ESP32" e la numerazione "By Arduino pin (default)".
- **Python 3.9 o successivo** con pyserial: `pip3 install pyserial`

## Fasi di lavoro

Si passa alla fase successiva solo dopo aver superato la precedente.

| Fase | Cosa si fa | Superata quando |
| --- | --- | --- |
| 0. Cablaggio | Montaggio secondo [`hardware/`](hardware), senza cartuccia | Il tester conferma ogni collegamento e nessun corto |
| 1. Registri | Sketch `test_595`, senza cartuccia | La linea alta scorre da AD0 ad AD15, cioè dal pin 6 al pin 21 |
| 2. Dialogo | Sketch `gba_flash_nano`, comando `id`, senza cartuccia | Non compare "La scheda non risponde" |
| 3. Chip | Comando `id`, con la cartuccia di prova | ID `C2h 09h` (Macronix) o `62h 13h` (Sanyo) |
| 4. Lettura | Comando `leggi` | "Due letture identiche" e 14 o 28 settori con firma |
| 5. Scrittura | Comando `scrivi`, prima con il file appena letto | "Verifica completa", e il gioco carica il salvataggio |
| 6. Cartuccia vera | Come le fasi 4 e 5, con due copie al sicuro | Il gioco carica il salvataggio |

```bash
python3 pc/gba_salvataggio.py PORTA id
python3 pc/gba_salvataggio.py PORTA leggi  copia.sav
python3 pc/gba_salvataggio.py PORTA scrivi nuovo.sav
```

`PORTA` è `/dev/cu.usbmodem…` su Mac, `COM3` o simile su Windows, `/dev/ttyACM0` su Linux. Prima di scrivere, il programma controlla il chip, salva una copia di sicurezza e chiede conferma.

### Se qualcosa non va

| Sintomo | Da controllare |
| --- | --- |
| Fase 1: ordine sbagliato | Q0 è il pin 15 del 74HC595, Q1–Q7 i pin 1–7; cascata dal pin 9 di U2 al pin 14 di U3 |
| Fase 1: nessuna linea alta | Pin 16 e 10 a 3,3 V, pin 8 e 13 a GND, fili su D2, D3, D4 |
| "La scheda non risponde" | Porta giusta, sketch caricato, Monitor seriale chiuso |
| ID `FFh FFh` con la cartuccia | Alimentazione, /CS2, /RD, cartuccia inserita fino in fondo |
| ID casuale o `00h 00h` | Ripetere la fase 1, poi controllare /WR e il bus dati |
| Due letture diverse | Cavetti ben spinti, contatti della cartuccia puliti con alcol isopropilico |

## Provare il codice senza hardware

```bash
python3 simulatore/prova.py
python3 hardware/verifica_montaggio.py
```

Il primo comando esegue gli sketch veri su una cartuccia simulata e segnala conflitti sul bus, dati flottanti e sequenze sbagliate. Il secondo controlla che la tabella di montaggio corrisponda allo schema. Lanciateli dopo ogni modifica, prima di caricare lo sketch.

## Cosa non mettere nel repository

Niente ROM di giochi e niente salvataggi: i file `.sav` e `.gba` sono già esclusi dal `.gitignore`.

## Fonti

- [Datasheet dell'Arduino Nano ESP32](https://docs.arduino.cc/hardware/nano-esp32/): disposizione dei pin
- [GBATEK](https://problemkaputt.de/gbatek.htm) di Martin Korth: riferimento per piedinatura e comandi della Flash, da confrontare con le tabelle prima del montaggio
- [pret/pokefirered](https://github.com/pret/pokefirered): formato dei settori di salvataggio
- [FlashGBX](https://github.com/lesserkuma/FlashGBX): programma open source per lettori di cartucce, utile come confronto

## Licenza

Codice con licenza [MIT](LICENSE). Testi, schemi e tabelle con licenza [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/deed.it).

Progetto non ufficiale, non collegato a Nintendo, Game Freak o The Pokémon Company.
