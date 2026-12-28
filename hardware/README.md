# Hardware

- [`schema_elettrico.svg`](schema_elettrico.svg): lo schema
- [`vista_breadboard.svg`](vista_breadboard.svg): dove va ogni filo
- [`adattatore_slot.svg`](adattatore_slot.svg): piedinatura dell'adattatore
- [`componenti.csv`](componenti.csv) e [`montaggio.csv`](montaggio.csv): le tabelle di questa pagina, da aprire con un foglio di calcolo
- [`verifica_montaggio.py`](verifica_montaggio.py): controlla che `montaggio.csv` corrisponda allo schema

## Componenti per gruppo

| Sigla | Componente | Quantità | Note |
| --- | --- | --- | --- |
| U1 | Arduino Nano ESP32 | 1 | codice ABX00083 |
| U2 U3 | 74HC595 DIP-16 | 2 | più 1 di scorta |
| J1 | Slot per cartucce GBA a 32 pin | 1 | ricambio per console; più 1 di scorta |
| R1-R4 | Resistenza 10 kohm 1/4 W | 4 |  |
| C1-C3 | Condensatore ceramico 100 nF | 3 | stampato 104 |
|  | Breadboard da 830 punti | 1 |  |
|  | Kit di ponticelli rigidi per breadboard | 1 | collegamenti corti |
|  | Cavetti maschio-maschio 20 cm | 1 | striscia arcobaleno da 40 |
|  | Millefori passo 2.54 mm circa 5x7 cm | 1 | strisciolina per l'adattatore e base per lo slot |
|  | Strip maschio 1x40 passo 2.54 mm | 1 | due pezzi da 16 |
|  | Filo sottile 30 AWG | 2 m | slot-adattatore |
|  | Cavo USB-C dati | 1 | non solo ricarica |
|  | LED e resistenza 1 kohm | 1 | collaudo dei 74HC595, in alternativa al tester |
|  | Cartuccia di prova | 1 per classe | originale con Flash da 128 KB: Pokémon Rubino, Zaffiro o Smeraldo |

## Schema elettrico

![Schema elettrico](schema_elettrico.svg)

I due 74HC595 sono in cascata: il Nano spinge dentro 16 bit, da AD15 ad AD0, e un impulso su D4 li porta insieme sulle uscite. Il pin /CS della ROM non va al Nano: R3 lo tiene sempre alto, così la ROM resta fuori dal bus.

## Adattatore per lo slot

I piedini dello slot hanno un passo di circa 1,5 mm (da misurare quando arriva il pezzo) e non entrano nella breadboard.

1. Tagliate dalla millefori una **strisciolina larga 4 fori e lunga 16**. Non più larga, altrimenti copre i fori della breadboard dove vanno i fili.
2. Saldate due strip da 16 pin sulle due file esterne: sono a 3 passi di distanza (7,62 mm), come un integrato.
3. Fissate lo slot sul resto della millefori, che resta **a fianco** della breadboard.
4. Collegate ogni piedino dello slot al pin con lo stesso numero, con fili sottili di circa 10 cm.
5. Con il tester: continuità su tutti i 32 pin, nessuna tra pin vicini.

![Adattatore](adattatore_slot.svg)

## Montaggio sulla breadboard

Nano nelle righe 2–16 (pin nelle colonne d e h, USB-C in alto), U2 nelle righe 20–27, U3 nelle righe 30–37, adattatore nelle righe 41–56. I chip hanno il pin 1 in alto a sinistra. Su molte breadboard i binari laterali sono interrotti a metà: controllateli con il tester.

| N. | Gruppo | Colore | Da | A | Collegamento |
| --- | --- | --- | --- | --- | --- |
| 1 | alimentazione | rosso | a3 | + sinistro | 3V3 del Nano → binario + sinistro |
| 2 | alimentazione | nero | a15 | - sinistro | GND del Nano → binario - sinistro |
| 3 | alimentazione | rosso | j20 | + destro | U2 pin 16 VCC → binario + destro |
| 4 | alimentazione | nero | a27 | - sinistro | U2 pin 8 GND → binario - sinistro |
| 5 | alimentazione | nero | j23 | - destro | U2 pin 13 /OE → binario - destro |
| 6 | alimentazione | rosso | j26 | + destro | U2 pin 10 /MR → binario + destro |
| 7 | alimentazione | rosso | j30 | + destro | U3 pin 16 VCC → binario + destro |
| 8 | alimentazione | nero | a37 | - sinistro | U3 pin 8 GND → binario - sinistro |
| 9 | alimentazione | nero | j33 | - destro | U3 pin 13 /OE → binario - destro |
| 10 | alimentazione | rosso | j36 | + destro | U3 pin 10 /MR → binario + destro |
| 11 | alimentazione | rosso | a41 | + sinistro | Adattatore pin 1 VDD → binario + sinistro |
| 12 | alimentazione | nero | j41 | - destro | Adattatore pin 32 GND → binario - destro |
| 13 | alimentazione | rosso | + sinistro | + destro | Binario + sinistro → binario + destro |
| 14 | alimentazione | nero | - sinistro | - destro | Binario - sinistro → binario - destro |
| 15 | comandi 74HC595 | verde | j12 | j22 | Nano D2 → U2 pin 14 DS |
| 16 | comandi 74HC595 | blu | j11 | i25 | Nano D3 → U2 pin 11 SH_CP |
| 17 | comandi 74HC595 | viola | j10 | i24 | Nano D4 → U2 pin 12 ST_CP |
| 18 | comandi 74HC595 | blu | j25 | j35 | U2 pin 11 → U3 pin 11 SH_CP |
| 19 | comandi 74HC595 | viola | j24 | j34 | U2 pin 12 → U3 pin 12 ST_CP |
| 20 | comandi 74HC595 | verde | j27 | j32 | U2 pin 9 Q7' → U3 pin 14 DS |
| 21 | controllo cartuccia | arancione | a8 | b43 | Nano A3 → adattatore pin 3 /WR |
| 22 | controllo cartuccia | giallo | a6 | b44 | Nano A1 → adattatore pin 4 /RD |
| 23 | controllo cartuccia | bianco | a5 | i43 | Nano A0 → adattatore pin 30 /CS2 |
| 24 | bus dati | marrone | j9 | j51 | Nano D5 → adattatore pin 22 D0 |
| 25 | bus dati | rosso | j8 | j50 | Nano D6 → adattatore pin 23 D1 |
| 26 | bus dati | arancione | j7 | j49 | Nano D7 → adattatore pin 24 D2 |
| 27 | bus dati | giallo | j6 | j48 | Nano D8 → adattatore pin 25 D3 |
| 28 | bus dati | verde | j5 | j47 | Nano D9 → adattatore pin 26 D4 |
| 29 | bus dati | blu | j4 | j46 | Nano D10 → adattatore pin 27 D5 |
| 30 | bus dati | viola | j3 | j45 | Nano D11 → adattatore pin 28 D6 |
| 31 | bus dati | grigio | j2 | j44 | Nano D12 → adattatore pin 29 D7 |
| 32 | bus indirizzi | marrone | j21 | a46 | U2 pin 15 Q0 → adattatore pin 6 AD0 |
| 33 | bus indirizzi | rosso | a20 | a47 | U2 pin 1 Q1 → adattatore pin 7 AD1 |
| 34 | bus indirizzi | arancione | a21 | a48 | U2 pin 2 Q2 → adattatore pin 8 AD2 |
| 35 | bus indirizzi | giallo | a22 | a49 | U2 pin 3 Q3 → adattatore pin 9 AD3 |
| 36 | bus indirizzi | verde | a23 | a50 | U2 pin 4 Q4 → adattatore pin 10 AD4 |
| 37 | bus indirizzi | blu | a24 | a51 | U2 pin 5 Q5 → adattatore pin 11 AD5 |
| 38 | bus indirizzi | viola | a25 | a52 | U2 pin 6 Q6 → adattatore pin 12 AD6 |
| 39 | bus indirizzi | grigio | a26 | a53 | U2 pin 7 Q7 → adattatore pin 13 AD7 |
| 40 | bus indirizzi | marrone | j31 | a54 | U3 pin 15 Q0 → adattatore pin 14 AD8 |
| 41 | bus indirizzi | rosso | a30 | a55 | U3 pin 1 Q1 → adattatore pin 15 AD9 |
| 42 | bus indirizzi | arancione | a31 | a56 | U3 pin 2 Q2 → adattatore pin 16 AD10 |
| 43 | bus indirizzi | giallo | a32 | j56 | U3 pin 3 Q3 → adattatore pin 17 AD11 |
| 44 | bus indirizzi | verde | a33 | j55 | U3 pin 4 Q4 → adattatore pin 18 AD12 |
| 45 | bus indirizzi | blu | a34 | j54 | U3 pin 5 Q5 → adattatore pin 19 AD13 |
| 46 | bus indirizzi | viola | a35 | j53 | U3 pin 6 Q6 → adattatore pin 20 AD14 |
| 47 | bus indirizzi | grigio | a36 | j52 | U3 pin 7 Q7 → adattatore pin 21 AD15 |

| Sigla | Valore | Da | A | Note |
| --- | --- | --- | --- | --- |
| R1 | 10 kohm | a43 | + sinistro | pull-up di /WR |
| R2 | 10 kohm | a44 | + sinistro | pull-up di /RD |
| R3 | 10 kohm | a45 | + sinistro | pull-up di /CS della ROM |
| R4 | 10 kohm | j43 | + destro | pull-up di /CS2 |
| C1 | 100 nF | + sinistro | - sinistro | riga 40, vicino all'adattatore |
| C2 | 100 nF | + destro | - destro | riga 19, vicino a U2 |
| C3 | 100 nF | + destro | - destro | riga 29, vicino a U3 |

`+` e `-` sono i binari di alimentazione: `+` a 3,3 V, `-` a GND.
