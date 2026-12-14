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
├── src/          il codice C (dettaglio sotto)
├── docs/         la pagina di stato del progetto (GitHub Pages)
├── programmi/    programmi di esempio
└── README.md
```

```
src/
├── main.c            la scheda madre: avvio della macchina
├── types.h           il tipo byte (8 bit) e le costanti della macchina
├── cpu.c / cpu.h     la CPU: registri, fetch, decode, execute
├── alu.c / alu.h     l'unità aritmetico-logica e i flag
├── decoder.c/.h      il decodificatore: la tabella delle istruzioni
├── bus.c / bus.h     il bus di sistema
├── ram.c / ram.h     la memoria centrale e il suo controller
├── debugger.c/.h     dump della memoria e dello stato della CPU
└── test.c / test.h   i test di ogni componente e dei programmi
```

---

## Compilare ed eseguire

Serve solo `gcc` (Linux).

```sh
cd src
gcc -std=c11 -Wall -Wextra -pedantic *.c -o c2pu
./c2pu
```

Per ora `./c2pu` esegue tutti i test: la RAM, l'ALU e due programmi completi. Dopo ogni programma mostra lo stato della CPU e il contenuto della memoria. Ogni test stampa `OK` oppure `ERRORE`.

Il caricamento di un programma da file e l'esecuzione passo passo con i comandi da tastiera sono in arrivo.

---

## Scrivere un programma

Un programma è **codice macchina in esadecimale**: una sequenza di byte caricata in memoria a partire dall'indirizzo 00h. La CPU parte dall'indirizzo 00h e si ferma all'istruzione `halt`.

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

Per ora i programmi si scrivono in `test.c`, come array di byte. Quando arriverà il caricamento da file, si scriveranno in file di testo nella cartella `programmi/` con il formato qui sopra: l'indirizzo, i byte, e dopo `;` un commento.

---

## Il percorso in classe

Il simulatore viene costruito in classe, lezione dopo lezione. Lo stato di avanzamento è visibile nella pagina del progetto: <!-- inserire qui il link GitHub Pages -->

---

## Crediti

Progetto didattico di Sistemi e Reti, classe 3ª Informatica — prof Mancuso.


