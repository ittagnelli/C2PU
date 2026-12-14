/*
 * c2asm - l'assemblatore di C2PU
 *
 * Traduce un programma scritto in assembly DuplOne (file .asm) in codice
 * macchina (file .bin). Il file .bin e' un'immagine della memoria: il byte
 * numero i del file va all'indirizzo i. Il programma comincia sempre
 * dall'indirizzo 00h.
 *
 * Uso:
 *     ./c2asm programma.asm               crea programma.bin
 *     ./c2asm programma.asm altro.bin     crea altro.bin
 *
 * Regole del sorgente:
 *   - una istruzione per riga, scritta come nella Tab. 2 del libro:
 *         mov A,05h      mov [40h],A      jnz 04h
 *   - i numeri sono esadecimali e terminano con h: 05h, 40h, FFh;
 *   - tutto cio' che segue ; e' un commento;
 *   - maiuscole e minuscole sono equivalenti;
 *   - gli spazi attorno alla virgola non contano: "mov A, 05h" va bene.
 *
 * L'assemblatore non conosce le istruzioni per conto suo: le cerca nella
 * specifica del set di istruzioni (tabella_istruzioni, in isa.c), la
 * stessa tabella che usa il decodificatore della CPU. Ogni nome della tabella e' un modello:
 *     n  sta per un valore       (mov A,n    ->  mov A,05h)
 *     x  sta per un indirizzo    (mov A,[x]  ->  mov A,[40h];  jz x -> jz 10h)
 * Assemblare una riga vuol dire trovare il modello che le corrisponde:
 * la posizione del modello nella tabella e' il codice operativo.
 *
 * Mentre assembla, c2asm stampa il "listing": per ogni riga l'indirizzo,
 * i byte generati e l'istruzione. E' quello che fanno anche gli
 * assemblatori veri.
 */

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "isa.h"

#define LUNGHEZZA_RIGA 256

/* l'immagine della memoria che diventera' il file .bin */
static byte memoria[RAM_SIZE];


/* ===================== LETTURA DELLA RIGA ===================== */

/*
 * Toglie il commento (da ; in poi), gli spazi e l'a-capo all'inizio e
 * alla fine. Restituisce il testo pulito (dentro la stessa riga).
 */
static char *pulisci_riga(char *riga)
{
    char *commento = strchr(riga, ';');
    if (commento != NULL)
        *commento = '\0';

    /* spazi in testa */
    while (isspace((unsigned char)*riga))
        riga++;

    /* spazi in coda (compreso l'a-capo) */
    size_t n = strlen(riga);
    while (n > 0 && isspace((unsigned char)riga[n - 1]))
        riga[--n] = '\0';

    return riga;
}

/*
 * Divide un'istruzione in due parti, tutto in minuscolo:
 *   - il mnemonico: la prima parola           ("mov")
 *   - gli operandi: il resto, senza spazi     ("a,[40h]")
 * Funziona sia per le righe del sorgente sia per i modelli della tabella.
 */
static void dividi(const char *testo, char *mnemonico, char *operandi)
{
    /* mnemonico: fino al primo spazio */
    while (*testo != '\0' && !isspace((unsigned char)*testo))
        *mnemonico++ = (char)tolower((unsigned char)*testo++);
    *mnemonico = '\0';

    /* operandi: tutto il resto, saltando gli spazi */
    while (*testo != '\0') {
        if (!isspace((unsigned char)*testo))
            *operandi++ = (char)tolower((unsigned char)*testo);
        testo++;
    }
    *operandi = '\0';
}


/* ===================== I NUMERI ===================== */

/*
 * Legge un numero esadecimale con suffisso h (es. "40h") a partire da *p.
 * Se ci riesce mette il valore in *valore, sposta *p dopo la h e
 * restituisce true. Il valore deve stare in un byte: da 00h a FFh.
 */
static bool leggi_numero(const char **p, int *valore)
{
    const char *c = *p;
    int v = 0;
    int cifre = 0;

    while (isxdigit((unsigned char)*c)) {
        int cifra = isdigit((unsigned char)*c) ? *c - '0' : *c - 'a' + 10;
        v = v * 16 + cifra;
        if (v > 0xFF)
            return false;           /* non sta in un byte */
        c++;
        cifre++;
    }

    if (cifre == 0 || *c != 'h')    /* nessuna cifra, oppure manca la h */
        return false;

    *valore = v;
    *p = c + 1;                     /* salta la h */
    return true;
}


/* ===================== CONFRONTO CON I MODELLI ===================== */

/*
 * Confronta gli operandi di una riga con quelli di un modello.
 * Nel modello, n e x indicano il posto di un numero: in quel punto la
 * riga deve contenere un numero valido, che viene restituito in *operando.
 * Tutti gli altri caratteri devono essere uguali.
 *
 *   modello "a,[x]"   riga "a,[40h]"   -> corrisponde, operando = 40h
 *   modello "a,n"     riga "a,05h"     -> corrisponde, operando = 05h
 *   modello "a,b"     riga "a,b"       -> corrisponde, nessun operando
 */
static bool corrisponde(const char *modello, const char *riga, byte *operando)
{
    while (*modello != '\0') {
        if (*modello == 'n' || *modello == 'x') {
            int valore;
            if (!leggi_numero(&riga, &valore))
                return false;
            *operando = (byte)valore;
            modello++;
        } else {
            if (*modello != *riga)
                return false;
            modello++;
            riga++;
        }
    }
    return *riga == '\0';           /* la riga non deve avere altro */
}

/*
 * Cerca nella specifica (tabella_istruzioni) l'istruzione che corrisponde
 * alla riga. Se la trova restituisce true con il codice operativo e
 * l'eventuale operando. Scorre tutti i 256 codici: per ognuno valido
 * (lunghezza diversa da 0) prende il nome, cioe' il modello, e lo
 * confronta con la riga. La posizione nella tabella e' il codice.
 */
static bool cerca_istruzione(const char *testo, byte *codice, byte *operando)
{
    char mnemonico[LUNGHEZZA_RIGA], operandi[LUNGHEZZA_RIGA];
    char m_mnemonico[LUNGHEZZA_RIGA], m_operandi[LUNGHEZZA_RIGA];

    dividi(testo, mnemonico, operandi);

    for (int c = 0; c < NUM_OPCODES; c++) {
        if (tabella_istruzioni[c].lunghezza == 0)
            continue;               /* codice non valido */

        dividi(tabella_istruzioni[c].nome, m_mnemonico, m_operandi);

        if (strcmp(mnemonico, m_mnemonico) == 0 &&
            corrisponde(m_operandi, operandi, operando)) {
            *codice = (byte)c;
            return true;
        }
    }
    return false;
}


/* ===================== ASSEMBLAGGIO DEL FILE ===================== */

/*
 * Legge il sorgente riga per riga e riempie memoria[].
 * Restituisce il numero di byte generati, oppure -1 in caso di errore.
 */
static int assembla(FILE *sorgente)
{
    char buffer[LUNGHEZZA_RIGA];
    int indirizzo = 0;
    int numero_riga = 0;
    int errori = 0;

    while (fgets(buffer, sizeof buffer, sorgente) != NULL) {
        numero_riga++;
        char *testo = pulisci_riga(buffer);

        if (*testo == '\0')
            continue;               /* riga vuota o solo commento */

        byte codice = 0, operando = 0;
        if (!cerca_istruzione(testo, &codice, &operando)) {
            printf("riga %d: istruzione non riconosciuta: %s\n", numero_riga, testo);
            printf("         (controlla il nome, i registri e che i numeri "
                   "finiscano con h, da 00h a FFh)\n");
            errori++;
            continue;
        }

        int lunghezza = tabella_istruzioni[codice].lunghezza;
        if (indirizzo + lunghezza > RAM_SIZE) {
            printf("riga %d: il programma non sta nei %d byte di memoria\n",
                   numero_riga, RAM_SIZE);
            return -1;
        }

        /* scrive i byte nell'immagine della memoria e stampa il listing */
        memoria[indirizzo] = codice;
        if (lunghezza == 2) {
            memoria[indirizzo + 1] = operando;
            printf("%02X: %02X %02X    %s\n", indirizzo, codice, operando, testo);
        } else {
            printf("%02X: %02X       %s\n", indirizzo, codice, testo);
        }
        indirizzo += lunghezza;
    }

    return errori > 0 ? -1 : indirizzo;
}

/*
 * Nome del file di uscita: quello del sorgente con .bin al posto di .asm
 * (se il sorgente non finisce con .asm, aggiunge .bin).
 */
static void nome_uscita(const char *ingresso, char *uscita, size_t dimensione)
{
    snprintf(uscita, dimensione, "%s", ingresso);
    size_t n = strlen(uscita);
    if (n >= 4 && strcmp(uscita + n - 4, ".asm") == 0)
        uscita[n - 4] = '\0';
    strncat(uscita, ".bin", dimensione - strlen(uscita) - 1);
}

int main(int argc, char *argv[])
{
    if (argc < 2 || argc > 3) {
        printf("uso: %s programma.asm [programma.bin]\n", argv[0]);
        return 1;
    }

    char file_bin[LUNGHEZZA_RIGA];
    if (argc == 3)
        snprintf(file_bin, sizeof file_bin, "%s", argv[2]);
    else
        nome_uscita(argv[1], file_bin, sizeof file_bin);

    FILE *sorgente = fopen(argv[1], "r");
    if (sorgente == NULL) {
        printf("non riesco ad aprire %s\n", argv[1]);
        return 1;
    }

    int dimensione = assembla(sorgente);
    fclose(sorgente);

    if (dimensione < 0) {
        printf("assemblaggio fallito: nessun file creato\n");
        return 1;
    }

    FILE *binario = fopen(file_bin, "wb");
    if (binario == NULL) {
        printf("non riesco a creare %s\n", file_bin);
        return 1;
    }
    fwrite(memoria, 1, (size_t)dimensione, binario);
    fclose(binario);

    printf("%s: %d byte\n", file_bin, dimensione);
    return 0;
}
