# C2PU

**La CPU didattica a 8 bit scritta in C.**

C2PU è un simulatore del microprocessore didattico **DuplOne** (presentato nel libro di testo, Tema 1, Unità 4), costruito in classe lezione dopo lezione per studiare dal vivo l'**architettura di Von Neumann**: la memoria, i registri, il bus, l'ALU e il ciclo *fetch – decode – execute*.

Il codice è volutamente semplice e rispecchia lo schema del libro: ogni componente della macchina è un file, e ogni passo del ciclo di istruzione è una riga di codice.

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
| Istruzioni | da 1 o 2 byte: codice operativo + eventuale valore o indirizzo |

### Il ciclo di istruzione

1. **Fetch** — `MAR ← PC`, `MDR ← RAM[MAR]`, `IR ← MDR`
2. **Decode** — la CPU riconosce l'istruzione; se è lunga 2 byte legge anche l'operando; poi `PC ← PC + lunghezza`
3. **Execute** — l'istruzione viene eseguita

### Le istruzioni (livello base)

Stessi codici operativi del DuplOne del libro.

| Categoria | Istruzioni |
|---|---|
| Trasferimento | `mov A,[x]` 13h · `mov B,[x]` 1Eh · `mov [x],A` 19h · `mov [x],B` 1Ah · `mov A,n` 16h · `mov B,n` 17h |
| Aritmetiche | `add A,B` 21h · `sub A,B` 31h · `inc A` 41h · `inc B` 52h · `dec A` 61h · `cmp A,n` 32h |
| Salti | `jmp x` 90h · `jz x` 91h · `jnz x` 92h |
| Altre | `nop` 00h · `halt` FFh |

Regola pratica: **se nell'istruzione compare un numero o un indirizzo, occupa 2 byte; altrimenti 1.**

Le istruzioni di ingresso/uscita (`in`, `out`) e quelle sullo stack non sono ancora implementate.

---

## Struttura del progetto

```
c2pu/
├── src/          il codice C (dettaglio sotto)
├── docs/         la pagina di stato del progetto (GitHub Pages)
├── programmi/    programmi di esempio
└── README.md
```

```
src/
├── main.c           avvio e ciclo principale
├── types.h          il tipo byte (8 bit)
├── cpu.c / cpu.h    la CPU: registri, fetch, decode, execute
├── alu.c / alu.h    l'unità aritmetico-logica e i flag
├── istruzioni.c/.h  la tabella delle istruzioni
├── ram.c / ram.h    la memoria centrale
├── caricatore.c/.h  lettura del file programma
├── debugger.c/.h    dump della memoria, comandi
└── test.c / test.h  i test di ogni componente
```

---

## Compilare ed eseguire

Serve solo `gcc` (Linux).

```sh
cd src
gcc *.c -o c2pu
./c2pu programma.txt
```

### Comandi durante l'esecuzione

| Tasto | Azione |
|---|---|
| Invio | esegue un passo |
| `r` | esegue fino alla fine |
| `m` | mostra il contenuto della memoria |
| `q` | esce |

---

## Scrivere un programma

Un programma è un file di testo con il **codice macchina in esadecimale**. Ogni riga inizia con l'indirizzo, seguito dai byte; tutto ciò che segue `;` è un commento.

```
; countdown: conta da 5 a 0 e salva in 44h il numero di giri
00: 16 05      ; mov A,5
02: 17 00      ; mov B,0
04: 52         ; inc B
05: 61         ; dec A
06: 92 04      ; jnz 04h
08: 1A 44      ; mov [44h],B
0A: FF         ; halt
```

Si possono scrivere anche dati in un indirizzo qualsiasi, per esempio una variabile:

```
18: 03
```

---

## Il percorso in classe

Il simulatore viene costruito in 20 lezioni. Lo stato di avanzamento è visibile nella pagina del progetto: <!-- inserire qui il link GitHub Pages -->

Ogni lezione ha una versione di partenza, contrassegnata da un tag:

```sh
git checkout lez05-inizio
```

Chi non usa git può scaricare la stessa versione come zip dalla pagina *Tags* del repository.

---

## Crediti

Progetto didattico di Sistemi e Reti, classe 3ª Informatica — Istituto Agnelli, Torino.
<!-- inserire docente e licenza -->
