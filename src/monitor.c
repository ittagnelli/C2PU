// nanosleep() e' una funzione POSIX, non del C11: questa riga la rende
// disponibile anche compilando con -std=c11 (deve stare prima degli include)
#define _POSIX_C_SOURCE 199309L

/*
 * Il monitor di C2PU: il pannello di controllo della macchina.
 *
 * Come i monitor dei primi computer (e il pannello frontale dell'Altair
 * 8800), mostra sullo stesso schermo la memoria e i registri della CPU e
 * permette di caricare un programma, eseguirlo un passo alla volta o
 * tutto insieme, e modificare una cella di memoria.
 *
 * A destra della memoria c'e' il listato: le istruzioni del programma
 * ricavate dai byte della RAM (la riga del PC e' segnata con >).
 *
 * Comandi (una lettera, poi Invio):
 *     F         carica un programma .bin dalla cartella programmi/
 *     N         esegue un passo (una istruzione)
 *     R         esegue fino a halt (al massimo MAX_PASSI passi), subito
 *     R ms      come R, ma animato: una pausa di ms millisecondi tra un
 *               passo e l'altro, ridisegnando lo schermo a ogni passo
 *     M aa vv   scrive il valore vv nella cella aa (esadecimale, senza h)
 *     Z         reset della CPU (la memoria non cambia)
 *     Q         esce
 *
 * Il monitor e' uno strumento esterno alla macchina, come il debugger:
 * guarda con cpu_ispeziona() e ram_ispeziona(), fa avanzare la CPU con
 * cpu_passo() e scrive in memoria attraverso il bus, come il caricatore.
 *
 * Per lo schermo usa i codici ANSI (sequenze che iniziano con ESC [ ):
 * cancellare lo schermo, colori, testo in negativo.
 */

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "monitor.h"
#include "bus.h"
#include "caricatore.h"
#include "cpu.h"
#include "decoder.h"
#include "ram.h"

#define MAX_PASSI      256          // limite del comando R
#define MAX_PAUSA      5000         // pausa massima di R ms: 5 secondi
#define CELLE_PER_RIGA 16
#define LUNGHEZZA_RIGA 128
#define CARTELLA       "programmi/"
#define RIGHE_LISTATO  16          // quante istruzioni si vedono a destra
#define SEPARATORE     "  " \
    "-------------------------------------------------------------------------------------\n"

// codici ANSI
#define CANCELLA   "\033[H\033[2J"  // cursore in alto a sinistra, schermo pulito
#define NEGATIVO   "\033[7m"        // testo in negativo: la cella del PC
#define EVIDENZIA  "\033[1;33m"     // giallo brillante: cio' che e' cambiato
#define NORMALE    "\033[0m"

// stato del monitor
static char nome_programma[LUNGHEZZA_RIGA] = "(nessuno)";
static char messaggio[LUNGHEZZA_RIGA] = "F per caricare un programma";
static int passi = 0;
static byte pc_ultima;          // indirizzo dell'ultima istruzione eseguita

// fotografia della macchina prima dell'ultimo comando:
// serve a evidenziare cio' che e' cambiato
static byte ram_prima[RAM_SIZE];
static struct CPU cpu_prima;


/* ===================== FOTOGRAFIA ===================== */

static void fotografa(void)
{
    for (int i = 0; i < RAM_SIZE; i++)
        ram_prima[i] = ram_ispeziona((byte)i);
    cpu_prima = cpu_ispeziona();
}


/* ===================== DISASSEMBLATORE ===================== */

/*
 * Scrive in testo l'istruzione che si trova all'indirizzo dato, per
 * esempio "mov A,05h". Prende il nome-modello dal decodificatore
 * ("mov A,n") e mette al posto di n o x il secondo byte.
 */
static void disassembla(byte indirizzo, char *testo, size_t dimensione)
{
    byte codice = ram_ispeziona(indirizzo);
    const char *modello = decoder_nome(codice);

    if (decoder_len(codice) != 2) {
        snprintf(testo, dimensione, "%s", modello);
        return;
    }

    byte operando = ram_ispeziona((byte)(indirizzo + 1));
    size_t n = 0;
    bool dopo_spazio = false;       // n e x vanno sostituiti solo negli operandi

    for (const char *c = modello; *c != '\0' && n + 4 < dimensione; c++) {
        if (*c == ' ')
            dopo_spazio = true;
        if (dopo_spazio && (*c == 'n' || *c == 'x'))
            n += (size_t)snprintf(testo + n, dimensione - n, "%02Xh", operando);
        else
            testo[n++] = *c;
    }
    testo[n] = '\0';
}


/* ===================== LISTATO ===================== */

/*
 * Il listato mostrato a destra della memoria: le istruzioni del programma
 * ricavate dai byte della RAM, a partire da 00h, decodificandole una dopo
 * l'altra (codice, lunghezza, operando). Si ferma dopo il primo halt o a un
 * codice non valido. Mostra la memoria com'e' adesso: se una cella del
 * programma viene modificata con M, il listato cambia.
 *
 * Mette in indirizzi[] l'indirizzo di ogni istruzione e ne restituisce il
 * numero.
 */
static int prepara_listato(byte indirizzi[], int massimo)
{
    int n = 0;
    int indirizzo = 0;

    while (indirizzo < RAM_SIZE && n < massimo) {
        byte codice = ram_ispeziona((byte)indirizzo);
        indirizzi[n++] = (byte)indirizzo;

        int lunghezza = decoder_len(codice);
        if (lunghezza == 0 || codice == 0xFF)   // codice non valido o halt: fine
            break;
        indirizzo += lunghezza;
    }
    return n;
}

// stampa una riga del listato: "> 04: 52     inc B" (> e negativo sul PC)
static void riga_listato(byte indirizzo, byte pc)
{
    char testo[LUNGHEZZA_RIGA];
    byte codice = ram_ispeziona(indirizzo);

    disassembla(indirizzo, testo, sizeof testo);

    if (indirizzo == pc)
        printf("   " NEGATIVO "> ");
    else
        printf("     ");

    if (decoder_len(codice) == 2)
        printf("%02X: %02X %02X  %-12s", indirizzo, codice,
               ram_ispeziona((byte)(indirizzo + 1)), testo);
    else
        printf("%02X: %02X     %-12s", indirizzo, codice, testo);

    if (indirizzo == pc)
        printf(NORMALE);
}


/* ===================== SCHERMO ===================== */

static void mostra_ram(byte pc)
{
    // il listato: se il PC e' oltre le righe visibili, la finestra scorre
    byte indirizzi[RAM_SIZE];
    int istruzioni = prepara_listato(indirizzi, RAM_SIZE);
    int primo = 0;
    for (int i = 0; i < istruzioni; i++)
        if (indirizzi[i] == pc && i >= RIGHE_LISTATO)
            primo = i - RIGHE_LISTATO / 2;
    int riga_schermo = 0;

    printf("       ");
    for (int colonna = 0; colonna < CELLE_PER_RIGA; colonna++)
        printf(" %02X", colonna);
    printf("     listato\n");

    for (int riga = 0; riga < RAM_SIZE; riga += CELLE_PER_RIGA) {
        printf("  %02Xh |", riga);
        for (int colonna = 0; colonna < CELLE_PER_RIGA; colonna++) {
            int i = riga + colonna;
            byte valore = ram_ispeziona((byte)i);

            printf(" ");
            if (i == pc)
                printf(NEGATIVO "%02X" NORMALE, valore);     // qui punta il PC
            else if (valore != ram_prima[i])
                printf(EVIDENZIA "%02X" NORMALE, valore);    // appena cambiata
            else
                printf("%02X", valore);
        }
        if (primo + riga_schermo < istruzioni)
            riga_listato(indirizzi[primo + riga_schermo], pc);
        riga_schermo++;
        printf("\n");
    }
}

// stampa un registro, evidenziato se e' cambiato
static void registro(const char *nome, byte valore, byte prima)
{
    if (valore != prima)
        printf("  %-3s = " EVIDENZIA "%02X" NORMALE, nome, valore);
    else
        printf("  %-3s = %02X", nome, valore);
}

static void flag(const char *nome, bool valore, bool prima)
{
    if (valore != prima)
        printf("  %-3s = " EVIDENZIA "%d" NORMALE " ", nome, valore);
    else
        printf("  %-3s = %d ", nome, valore);
}

static void mostra_cpu(void)
{
    struct CPU c = cpu_ispeziona();
    char prossima[LUNGHEZZA_RIGA];

    disassembla(c.PC, prossima, sizeof prossima);

    registro("A", c.A, cpu_prima.A);
    registro("B", c.B, cpu_prima.B);
    registro("PC", c.PC, cpu_prima.PC);
    if (c.fermo)
        printf("      CPU FERMA\n");
    else
        printf("      prossima: %s\n", prossima);

    registro("MAR", c.MAR, cpu_prima.MAR);
    registro("MDR", c.MDR, cpu_prima.MDR);
    registro("IR", c.IR, cpu_prima.IR);
    char ultima[LUNGHEZZA_RIGA] = "-";
    if (passi > 0)
        disassembla(pc_ultima, ultima, sizeof ultima);
    printf("      ultima:   %s\n", ultima);

    flag("ZF", c.ZF, cpu_prima.ZF);
    flag("SF", c.SF, cpu_prima.SF);
    printf("                  passi: %d\n", passi);
}

static void disegna(void)
{
    printf(CANCELLA);
    char titolo[LUNGHEZZA_RIGA];
    snprintf(titolo, sizeof titolo, "programma: %.60s", nome_programma);
    printf("  C2PU - monitor%71s\n", titolo);     // titolo allineato a destra
    printf(SEPARATORE);
    mostra_ram(cpu_ispeziona().PC);
    printf(SEPARATORE);
    mostra_cpu();
    printf(SEPARATORE);
    printf("  %s\n", messaggio);
    printf("  [F] carica  [N] passo  [R] [R ms] esegui  [M aa vv] modifica  [Z] reset  [Q] esci\n");
    printf("  > ");
    fflush(stdout);
}


/* ===================== COMANDI ===================== */

static bool leggi_riga(char *riga, size_t dimensione)
{
    if (fgets(riga, (int)dimensione, stdin) == NULL)
        return false;                       // fine dell'input: si esce
    riga[strcspn(riga, "\n")] = '\0';
    return true;
}

static void comando_carica(void)
{
    char nome[LUNGHEZZA_RIGA];
    char percorso[2 * LUNGHEZZA_RIGA];

    printf("  file in %s: ", CARTELLA);
    fflush(stdout);
    if (!leggi_riga(nome, sizeof nome) || nome[0] == '\0') {
        snprintf(messaggio, sizeof messaggio, "caricamento annullato");
        return;
    }

    snprintf(percorso, sizeof percorso, "%s%s", CARTELLA, nome);
    int n = caricatore_carica_file(percorso);
    if (n < 0) {
        snprintf(messaggio, sizeof messaggio,
                 "non riesco a caricare %.40s (esiste? piu' lungo di 256 byte?)", nome);
        return;
    }

    cpu_reset();
    passi = 0;
    snprintf(nome_programma, sizeof nome_programma, "%.60s", nome);
    snprintf(messaggio, sizeof messaggio, "caricati %d byte da %s%.60s", n, CARTELLA, nome);
    fotografa();
}

static void comando_passo(void)
{
    if (cpu_ispeziona().fermo) {
        snprintf(messaggio, sizeof messaggio, "la CPU e' ferma: Z per ripartire");
        return;
    }
    fotografa();
    pc_ultima = cpu_ispeziona().PC;
    cpu_passo();
    passi++;
    snprintf(messaggio, sizeof messaggio, "eseguito un passo");
}

// attende il numero di millisecondi indicato
static void pausa(int millisecondi)
{
    struct timespec attesa;
    attesa.tv_sec = millisecondi / 1000;
    attesa.tv_nsec = (long)(millisecondi % 1000) * 1000000L;
    nanosleep(&attesa, NULL);
}

/*
 * R      esegue subito fino a halt (o fino a MAX_PASSI passi)
 * R ms   esegue passo per passo, ridisegnando lo schermo e aspettando ms
 *        millisecondi tra un passo e l'altro
 */
static void comando_esegui(const char *argomenti)
{
    int millisecondi = 0;

    if (sscanf(argomenti, "%d", &millisecondi) == 1 &&
        (millisecondi < 0 || millisecondi > MAX_PAUSA)) {
        snprintf(messaggio, sizeof messaggio,
                 "uso: R  oppure  R ms  (pausa da 0 a %d millisecondi)", MAX_PAUSA);
        return;
    }
    if (cpu_ispeziona().fermo) {
        snprintf(messaggio, sizeof messaggio, "la CPU e' ferma: Z per ripartire");
        return;
    }

    fotografa();
    int eseguiti = 0;
    while (!cpu_ispeziona().fermo && eseguiti < MAX_PASSI) {
        if (millisecondi > 0)
            fotografa();                    // evidenzia solo l'ultimo passo
        pc_ultima = cpu_ispeziona().PC;
        cpu_passo();
        eseguiti++;
        passi++;

        if (millisecondi > 0) {
            snprintf(messaggio, sizeof messaggio,
                     "esecuzione animata: passo %d (pausa %d ms)", eseguiti, millisecondi);
            disegna();
            pausa(millisecondi);
        }
    }

    if (cpu_ispeziona().fermo)
        snprintf(messaggio, sizeof messaggio, "CPU ferma dopo %d passi", eseguiti);
    else
        snprintf(messaggio, sizeof messaggio,
                 "interrotto dopo %d passi senza halt: ciclo infinito?", MAX_PASSI);
}

static void comando_modifica(const char *argomenti)
{
    unsigned int indirizzo, valore;

    if (sscanf(argomenti, "%x %x", &indirizzo, &valore) != 2 ||
        indirizzo > 0xFF || valore > 0xFF) {
        snprintf(messaggio, sizeof messaggio,
                 "uso: M aa vv  (esempio: M 40 07 scrive 07 nella cella 40)");
        return;
    }
    fotografa();
    bus_write((byte)indirizzo, (byte)valore);
    snprintf(messaggio, sizeof messaggio, "cella %02Xh = %02X", indirizzo, valore);
}

static void comando_reset(void)
{
    fotografa();
    cpu_reset();
    passi = 0;
    snprintf(messaggio, sizeof messaggio, "reset: CPU azzerata, PC = 00h (memoria invariata)");
}


/* ===================== CICLO DEL MONITOR ===================== */

void monitor_avvia(void)
{
    char riga[LUNGHEZZA_RIGA];

    fotografa();
    for (;;) {
        disegna();
        if (!leggi_riga(riga, sizeof riga))
            break;

        const char *c = riga;
        while (isspace((unsigned char)*c))
            c++;

        switch (tolower((unsigned char)*c)) {
            case 'f': comando_carica();          break;
            case 'n': comando_passo();           break;
            case 'r': comando_esegui(c + 1);     break;
            case 'm': comando_modifica(c + 1);   break;
            case 'z': comando_reset();           break;
            case 'q': printf("\n"); return;
            case '\0':                           break;  // solo Invio
            default:
                snprintf(messaggio, sizeof messaggio, "comando sconosciuto: %.40s", c);
                break;
        }
    }
    printf("\n");
}
