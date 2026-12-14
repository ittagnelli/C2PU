# C2PU

**La CPU didattica a 8 bit scritta in C.**

C2PU è un simulatore del microprocessore didattico **DuplOne** (presentato nel libro di testo, Tema 1, Unità 4), costruito in classe lezione dopo lezione per studiare dal vivo l'**architettura di Von Neumann**: la memoria, il bus, i registri, l'ALU e il ciclo *fetch – decode – execute*.

In realtà C2PU simula un piccolo **computer** completo: la CPU, la memoria e il bus che li collega, ognuno nel suo file, come nello schema del libro. Ogni passo del ciclo di istruzione è una riga di codice.

> C2PU non è il simulatore ufficiale del libro: è una reimplementazione didattica, nata per vedere *dentro* la CPU.

---

## La macchina

| Componente | Caratteristiche |
|---|---|
| Dati | 8 bit |
| Bus indirizzi | 8 bit → 256 indirizzi (00h–FFh) |
| Memoria (RAM) | 256 byte, indirizzata al singolo byte |
| Registri generali | **A** (accumulatore), **B** |
| Registri speciali | **PC**, **IR**, **MAR**, **MDR** |
| Flag (registro di stato) | **ZF** (zero), **SF** (segno) |
| Istruzioni | 18, da 1 o 2 byte: codice operativo + eventuale valore o indirizzo |

### Chi fa che cosa

| Componente | File | Ruolo |
|---|---|---|
| CPU: registri e unità di controllo | `cpu.c` | l'unico componente attivo: esegue il ciclo di istruzione |
| ALU | `alu.c` | calcola somme e sottrazioni e i flag; non ricorda nulla |
| Decodificatore | `decoder.c` | per ogni codice operativo dice quanto è lunga l'istruzione |
| Specifica delle istruzioni | `isa.c` | la tabella delle istruzioni (Tab. 2 del libro): la usano il decodificatore e l'assemblatore |
| Caricatore | `caricatore.c` | copia il programma in memoria prima dell'esecuzione |
| Bus di sistema | `bus.c` | collega la CPU alla memoria |
| Memoria centrale | `ram.c` | le 256 celle e il controller che sa come leggerle e scriverle |
| Scheda madre | `main.c` | accende la macchina e dà il ritmo (il clock) |
| Strumenti del tecnico | `debugger.c`, `test.c` | guardano la macchina dall'esterno, senza modificarla |

La CPU non tocca mai la memoria direttamente: passa sempre dal bus, attraverso i registri **MAR** (l'indirizzo) e **MDR** (il dato).

### Il ciclo di istruzione

1. **Fetch** — `MAR ← PC`, `MDR ← RAM[MAR]`, `IR ← MDR`
2. **Decode** — il decodificatore riconosce l'istruzione; se è lunga 2 byte la CPU legge anche l'operando (`MAR ← PC + 1`, `MDR ← RAM[MAR]`); poi `PC ← PC + lunghezza`
3. **Execute** — l'istruzione viene eseguita; l'operando, se c'è, si trova in **MDR**

Se il codice operativo non esiste, la CPU si ferma senza eseguirlo e il PC resta sull'istruzione sbagliata.

### Le istruzioni

| Categoria | Istruzioni |
|---|---|
| Trasferimento | `mov A,[x]` 13h · `mov B,[x]` 1Eh · `mov [x],A` 19h · `mov [x],B` 1Ah · `mov A,n` 16h · `mov B,n` 17h |
| Aritmetiche | `add A,B` 21h · `sub A,B` 31h · `inc A` 41h · `inc B` 52h · `dec A` 61h · `dec B` 72h · `cmp A,n` 32h |
| Salti | `jmp x` 90h · `jz x` 91h · `jnz x` 92h |
| Altre | `nop` 00h · `halt` FFh |

Regola pratica: **se nell'istruzione compare un numero o un indirizzo, occupa 2 byte; altrimenti 1.**

Le istruzioni aritmetiche aggiornano **ZF** (il risultato è zero) e **SF** (il risultato ha il bit 7 a 1, cioè è negativo in complemento a 2). `cmp A,n` calcola `A − n` e aggiorna solo i flag, senza modificare A.

Non ci sono moltiplicazione e divisione: come in molti processori a 8 bit, si costruiscono in software con somme e sottrazioni ripetute.

Le istruzioni di ingresso/uscita (`in`, `out`) e quelle sullo stack non sono ancora implementate.

---

## Struttura del progetto

```
c2pu/
├── src/          il simulatore: la macchina e la scheda madre
├── test/         i test di ogni componente e dei programmi
├── asm/          l'assemblatore c2asm
├── programmi/    programmi di esempio in assembly (.asm)
├── docs/         la pagina di stato del progetto (GitHub Pages)
├── Makefile      compila i tre programmi
└── README.md
```

```
src/
├── main.c            la scheda madre: carica il programma e dà il clock
├── types.h           il tipo byte (8 bit) e le costanti della macchina
├── cpu.c / cpu.h     la CPU: registri, fetch, decode, execute
├── alu.c / alu.h     l'unità aritmetico-logica e i flag
├── decoder.c/.h      il decodificatore delle istruzioni
├── isa.c / isa.h     la specifica: la tabella delle istruzioni
├── bus.c / bus.h     il bus di sistema
├── ram.c / ram.h     la memoria centrale e il suo controller
├── caricatore.c/.h   carica un programma .bin in memoria
└── debugger.c/.h     dump della memoria e dello stato della CPU
```

---

## Compilare

Servono `gcc` e `make` (Linux). Dalla cartella principale del progetto:

| Comando | Cosa fa |
|---|---|
| `make` | compila il simulatore → `./c2pu` |
| `make asm` | compila l'assemblatore → `./c2asm` |
| `make test` | compila ed esegue i test → `./c2pu-test` |
| `make clean` | cancella gli eseguibili |

I test controllano la RAM, l'ALU e due programmi completi: ogni verifica stampa `OK` oppure `ERRORE`.

---

## Dal sorgente all'esecuzione

```
countdown.asm  →  ./c2asm  →  countdown.bin  →  ./c2pu  →  esecuzione
   (testo)       assemblatore    (byte)         simulatore
```

```sh
./c2asm programmi/countdown.asm     # assembla: crea programmi/countdown.bin
xxd programmi/countdown.bin         # guarda i byte del codice macchina
./c2pu programmi/countdown.bin      # carica ed esegue
```

- **`c2asm`** traduce l'assembly in codice macchina e stampa il *listing*: per ogni istruzione l'indirizzo e i byte generati.
- Il file **`.bin`** è un'immagine della memoria: il byte numero *i* del file va all'indirizzo *i*.
- **`c2pu`** carica il `.bin` a partire da 00h, esegue fino all'istruzione `halt` e mostra lo stato finale della CPU e il contenuto della memoria.

Un programma che non arriva mai a `halt` (un ciclo infinito) non si ferma da solo: si interrompe con **Ctrl+C**.

---

## Scrivere un programma

Un programma è un file di testo `.asm` nella cartella `programmi/`. Le regole:

- **una istruzione per riga**, scritta come nella Tab. 2 del libro;
- **i numeri sono esadecimali e terminano con `h`**: `05h`, `40h`, `FFh`;
- tutto ciò che segue **`;`** è un commento;
- maiuscole e minuscole sono equivalenti; gli spazi attorno alla virgola non contano.

Il programma parte dall'indirizzo 00h. Le istruzioni di salto vogliono l'**indirizzo** di destinazione: si calcola contando i byte (il listing di `c2asm` mostra l'indirizzo di ogni istruzione).

```
; countdown: conta da 5 a 0 e salva in 44h il numero di giri
mov A,05h       ; 00
mov B,00h       ; 02
inc B           ; 04   <- inizio del ciclo
dec A           ; 05
jnz 04h         ; 06   se A non e' 0, torna a 04h
mov [44h],B     ; 08
halt            ; 0A
```

Le variabili si inizializzano con le istruzioni: per mettere 03h nella cella 40h si scrive `mov A,03h` e poi `mov [40h],A` (non esiste un'istruzione che scrive un numero direttamente in memoria).

Programmi di esempio in `programmi/`: `countdown.asm` (un ciclo con `dec` e `jnz`), `trasferimenti.asm` (mov tra registri e memoria, `jmp`), `aritmetica.asm` (le istruzioni dell'ALU, `cmp` e `jz`).

---

## Il percorso in classe

Il simulatore viene costruito in classe, lezione dopo lezione. Lo stato di avanzamento è visibile nella pagina del progetto: <!-- inserire qui il link GitHub Pages -->

---

## Crediti

Progetto didattico di Sistemi e Reti, classe 3ª Informatica — Istituto Agnelli, Torino.
<!-- inserire docente e licenza -->
