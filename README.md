# C2PU

**La CPU didattica a 8 bit scritta in C.**

C2PU è un simulatore del microprocessore didattico **DuplOne** (presentato nel libro di testo, Tema 1, Unità 4), costruito in classe per studiare dal vivo l'**architettura di Von Neumann**: la memoria, il bus, i registri, l'ALU e il ciclo *fetch – decode – execute*.

In realtà C2PU simula un piccolo **computer** completo: la CPU, la memoria e il bus che li collega, ognuno nel suo file, come nello schema del libro. Ogni passo del ciclo di istruzione è una riga di codice.

Intorno alla macchina ci sono gli strumenti per usarla:

- **`c2asm`**, l'assemblatore: traduce un programma scritto in assembly in codice macchina;
- **`c2pu`**, il simulatore con il suo **monitor**: carica il programma e lo esegue un passo alla volta, mostrando memoria e registri.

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
| Bus di sistema | `bus.c` | collega la CPU alla memoria |
| Memoria centrale | `ram.c` | le 256 celle e il controller che sa come leggerle e scriverle |
| Caricatore | `caricatore.c` | copia il programma in memoria prima dell'esecuzione |
| Scheda madre | `main.c` | accende la macchina (reset) e passa il controllo al monitor |
| Pannello di controllo | `monitor.c` | mostra memoria e registri, carica ed esegue i programmi, dà il clock |
| Strumenti del tecnico | `debugger.c`, `test.c` | guardano la macchina dall'esterno, senza modificarla |

La CPU non tocca mai la memoria direttamente: passa sempre dal bus, attraverso i registri **MAR** (l'indirizzo) e **MDR** (il dato).

### Il ciclo di istruzione

1. **Fetch** — `MAR ← PC`, `MDR ← RAM[MAR]`, `IR ← MDR`
2. **Decode** — il decodificatore riconosce l'istruzione; se è lunga 2 byte la CPU legge anche l'operando (`MAR ← PC + 1`, `MDR ← RAM[MAR]`); poi `PC ← PC + lunghezza`
3. **Execute** — l'istruzione viene eseguita; l'operando, se c'è, si trova in **MDR**

Il PC avanza **prima** dell'execute: così, quando arriva un salto, il PC punta già all'istruzione successiva e il salto lo può sovrascrivere.

Se il codice operativo non esiste, la CPU si ferma senza eseguirlo e il PC resta sull'istruzione sbagliata.

### Le istruzioni

| Codice | Istruzione | Byte | Cosa fa |
|---|---|---|---|
| 13h | `mov A,[x]` | 2 | A ← contenuto della cella x |
| 1Eh | `mov B,[x]` | 2 | B ← contenuto della cella x |
| 19h | `mov [x],A` | 2 | cella x ← A |
| 1Ah | `mov [x],B` | 2 | cella x ← B |
| 16h | `mov A,n` | 2 | A ← n |
| 17h | `mov B,n` | 2 | B ← n |
| 21h | `add A,B` | 1 | A ← A + B (aggiorna ZF, SF) |
| 31h | `sub A,B` | 1 | A ← A − B (aggiorna ZF, SF) |
| 41h | `inc A` | 1 | A ← A + 1 (aggiorna ZF, SF) |
| 52h | `inc B` | 1 | B ← B + 1 (aggiorna ZF, SF) |
| 61h | `dec A` | 1 | A ← A − 1 (aggiorna ZF, SF) |
| 72h | `dec B` | 1 | B ← B − 1 (aggiorna ZF, SF) |
| 32h | `cmp A,n` | 2 | calcola A − n e aggiorna solo ZF e SF; A non cambia |
| 90h | `jmp x` | 2 | PC ← x |
| 91h | `jz x` | 2 | se ZF = 1, PC ← x |
| 92h | `jnz x` | 2 | se ZF = 0, PC ← x |
| 00h | `nop` | 1 | nessuna operazione |
| FFh | `halt` | 1 | ferma la CPU |

Regola pratica: **se nell'istruzione compare un numero o un indirizzo, occupa 2 byte; altrimenti 1.** I registri non occupano byte: sono già indicati dal codice operativo (per questo `mov A,n` e `mov B,n` hanno codici diversi).

### I flag

- **ZF** (zero) vale 1 quando il risultato è 00h. Serve ai confronti (`cmp A,n` seguito da `jz` o `jnz`) e ai cicli (`dec` seguito da `jnz`: il contatore è arrivato a zero?).
- **SF** (segno) è il bit 7 del risultato: vale 1 quando il risultato è 80h o più, cioè **negativo in complemento a 2**. Esempio: 03h − 05h = FEh, che in complemento a 2 vale −2, e SF = 1.

I calcoli sono a 8 bit: dopo FFh si torna a 00h (FFh + 01h = 00h, con ZF = 1) e prima di 00h c'è FFh (00h − 01h = FFh).

Non ci sono moltiplicazione e divisione: come in molti processori a 8 bit, si costruiscono in software.

Le istruzioni di ingresso/uscita (`in`, `out`) e quelle sullo stack non sono ancora implementate.

---

## Struttura del progetto

```
c2pu/
├── src/          il simulatore: la macchina, la scheda madre e il monitor
├── test/         i test di ogni componente e dei programmi
├── asm/          l'assemblatore c2asm
├── programmi/    programmi di esempio in assembly (.asm)
├── docs/         la pagina di stato del progetto (GitHub Pages)
├── Makefile      compila i tre programmi
└── README.md
```

```
src/
├── main.c            la scheda madre: reset e avvio del monitor
├── types.h           il tipo byte (8 bit) e le costanti della macchina
├── cpu.c / cpu.h     la CPU: registri, fetch, decode, execute
├── alu.c / alu.h     l'unità aritmetico-logica e i flag
├── decoder.c/.h      il decodificatore delle istruzioni
├── isa.c / isa.h     la specifica: la tabella delle istruzioni
├── bus.c / bus.h     il bus di sistema
├── ram.c / ram.h     la memoria centrale e il suo controller
├── caricatore.c/.h   carica un programma in memoria
├── monitor.c/.h      il monitor: il pannello di controllo nella console
└── debugger.c/.h     dump della memoria e dello stato della CPU (usato dai test)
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

Il codice viene compilato in C11 con tutti gli avvisi attivi (`-Wall -Wextra -pedantic -Wconversion` …): un programma corretto compila senza nessun warning.

---

## Dal sorgente all'esecuzione

```
countdown.asm  →  ./c2asm  →  countdown.bin  →  ./c2pu  →  esecuzione
   (testo)       assemblatore    (byte)         monitor
```

```sh
./c2asm programmi/countdown.asm     # assembla: crea programmi/countdown.bin
xxd programmi/countdown.bin         # guarda i byte del codice macchina
./c2pu                              # apre il monitor
```

- **`c2asm`** traduce l'assembly in codice macchina e stampa il *listing*: per ogni istruzione l'indirizzo e i byte generati.
- Il file **`.bin`** è un'immagine della memoria: il byte numero *i* del file va all'indirizzo *i*.
- **`c2pu`** apre il monitor, da cui si carica ed esegue il programma.

`c2pu` va lanciato dalla cartella principale del progetto: il monitor cerca i programmi nella cartella `programmi/`.

### Guardare il codice macchina con xxd

```
$ xxd programmi/countdown.bin
00000000: 1605 1700 5261 9204 1a44 ff              ....Ra...D.
```

- a sinistra la posizione nel file, cioè l'indirizzo in memoria del primo byte della riga;
- al centro i byte in esadecimale: `16 05` è `mov A,05h`, `17 00` è `mov B,00h`, …;
- a destra gli stessi byte letti come caratteri ASCII (un punto dove il byte non è stampabile).

Nel file non c'è scritto dove finisce un'istruzione: sono solo byte. Per dividerli bisogna conoscere la lunghezza di ogni istruzione, ed è esattamente il lavoro del decodificatore.

---

## Il monitor

Come i monitor dei primi computer (e il pannello frontale dell'Altair 8800), il monitor di C2PU mostra sullo stesso schermo **la memoria e la CPU**, e permette di caricare ed eseguire un programma.

```
  C2PU - monitor                                               programma: countdown.bin
  -------------------------------------------------------------------------------------
        00 01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F     listato
  00h | 16 05 17 00 52 61 92 04 1A 44 FF 00 00 00 00 00     00: 16 05  mov A,05h
  10h | 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00     02: 17 00  mov B,00h
  20h | 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00     04: 52     inc B
  30h | 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00   > 05: 61     dec A
  40h | 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00     06: 92 04  jnz 04h
  ...
  -------------------------------------------------------------------------------------
  A   = 05  B   = 01  PC  = 05      prossima: dec A
  MAR = 04  MDR = 52  IR  = 52      ultima:   inc B
  ZF  = 0   SF  = 0                   passi: 3
  -------------------------------------------------------------------------------------
  eseguito un passo
  [F] carica  [N] passo  [R] [R ms] esegui  [M aa vv] modifica  [Z] reset  [Q] esci
  > _
```

- a sinistra la **memoria**: la cella puntata dal PC è in negativo;
- a destra il **listato**: le istruzioni ricavate dai byte della memoria, con `>` sulla prossima da eseguire;
- sotto i **registri** e i **flag**, con l'istruzione appena eseguita e la prossima;
- registri, flag e celle **cambiati** dall'ultimo comando sono evidenziati in giallo.

Lo schermo è largo 87 colonne: serve un terminale un po' più largo dello standard di 80.

### I comandi

Si scrive la lettera (maiuscola o minuscola) e si preme Invio.

| Comando | Cosa fa |
|---|---|
| `F` | carica un programma: chiede il nome del file nella cartella `programmi/` (es. `countdown.bin`) |
| `N` | esegue **un passo**: una istruzione (fetch, decode, execute) |
| `R` | esegue fino a `halt`, subito |
| `R ms` | esegue fino a `halt` **animato**: una pausa di *ms* millisecondi tra un passo e l'altro (es. `R 500`, da 0 a 5000) |
| `M aa vv` | scrive il valore *vv* nella cella *aa*, in esadecimale senza `h` (es. `M 40 07`) |
| `Z` | reset della CPU: registri a zero, PC = 00h; **la memoria non cambia** |
| `Q` | esce |

`R` si ferma comunque dopo **256 passi**: se il programma non arriva a `halt` (un ciclo infinito), il monitor lo segnala e mostra dove si trova la CPU.

### Un esempio di uso

1. `F`, poi `countdown.bin`: il programma è in memoria, il listato compare a destra.
2. `N` più volte: a ogni passo si vede il PC avanzare e i registri cambiare. Prima di premere Invio, prova a prevedere cosa succederà.
3. `R 500`: l'esecuzione continua da sola, un passo ogni mezzo secondo; si vede il salto `jnz` riportare il PC indietro a 04h.
4. Alla fine, nella cella 44h c'è 05: i giri del ciclo.

### Modificare il programma senza riassemblarlo

Programma e dati stanno nella stessa memoria (architettura di Von Neumann), quindi anche un byte del programma si può cambiare con `M`. Nel countdown il numero di giri è l'operando di `mov A,05h`, nella cella 01h:

```
M 01 03      la cella 01h ora vale 03: il listato mostra mov A,03h
Z            reset della CPU (il programma modificato resta in memoria)
R            esegue: in 44h si trova 03
```

Per tornare al programma originale lo si ricarica con `F`.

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

Se una riga è sbagliata (nome inesistente, registro sbagliato, numero senza `h` o oltre FFh), `c2asm` indica il numero della riga e non crea il file `.bin`.

Programmi di esempio in `programmi/`:

| Programma | Cosa mostra |
|---|---|
| `countdown.asm` | un ciclo con `dec` e `jnz` |
| `trasferimenti.asm` | `mov` tra registri e memoria, salto con `jmp` |
| `aritmetica.asm` | le istruzioni dell'ALU, `cmp` e `jz` |

---

## I test

`make test` esegue i test di ogni componente:

- la **RAM**: scrittura e lettura, compresi la prima e l'ultima cella;
- il **caricamento** di un programma in memoria;
- l'**ALU**: somme e sottrazioni con i casi limite (risultato zero, risultato negativo, superamento di FFh);
- l'**esecuzione di due programmi completi**, controllando alla fine registri, flag, memoria e numero di passi.

Ogni verifica stampa `OK` oppure `ERRORE`. Dopo ogni modifica al codice si rieseguono tutti i test: se una parte nuova rompe una parte vecchia, i test lo dicono subito (test di **regressione**).

---

## Il percorso in classe

Il simulatore viene costruito in classe, lezione dopo lezione. Lo stato di avanzamento è visibile nella pagina del progetto: <!-- inserire qui il link GitHub Pages -->

---

## Crediti

Progetto didattico di Sistemi e Reti, classe 3ª Informatica — Istituto Agnelli, Torino.
<!-- inserire docente e licenza -->
