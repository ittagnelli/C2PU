#include <stdio.h>
#include "ram.h"
#include "debugger.h"
#include "cpu.h"
#include "decoder.h"

#define CELLE_PER_RIGA 16

/*
 * Mostra il contenuto della RAM come una tabella 16 x 16, in esadecimale.
 *
 *  - ogni riga contiene 16 celle consecutive;
 *  - a sinistra c'è l'indirizzo della prima cella della riga;
 *  - in alto c'è la cifra esadecimale meno significativa dell'indirizzo.
 *
 * Esempio: la cella 42h si trova nella riga "40h" e nella colonna "02".
 *
 * La memoria viene letta con ram_ispeziona(): il debugger guarda la macchina
 * dall'esterno, non è un accesso della CPU.
 */
void debugger_dump_ram(void)
{
    int riga, colonna;

    /* intestazione delle colonne */
    printf("\n     ");
    for (colonna = 0; colonna < CELLE_PER_RIGA; colonna++)
        printf(" %02X", colonna);
    printf("\n     ");
    for (colonna = 0; colonna < CELLE_PER_RIGA; colonna++)
        printf(" --");
    printf("\n");

    /* una riga per ogni gruppo di 16 celle */
    for (riga = 0; riga < RAM_SIZE; riga += CELLE_PER_RIGA) {
        printf("%02Xh |", riga);
        for (colonna = 0; colonna < CELLE_PER_RIGA; colonna++)
            printf(" %02X", ram_ispeziona((byte)(riga + colonna)));
        printf("\n");
    }
    printf("\n");
}

/*
 * Mostra lo stato della CPU: registri, flag e stato di arresto.
 *
 *  - registri in esadecimale, come nel libro;
 *  - accanto all'IR il nome dell'istruzione, chiesto al decodificatore;
 *  - flag come 0/1, raggruppati come registro di stato.
 *
 * Lo stato viene letto con cpu_ispeziona(): il debugger riceve una copia
 * dei registri e non può modificarli.
 */
void debugger_dump_cpu(void)
{
    struct CPU c = cpu_ispeziona();

    printf("\n");
    printf("  A   = %02X      B   = %02X\n", c.A, c.B);
    printf("  PC  = %02X      IR  = %02X  (%s)\n", c.PC, c.IR, decoder_nome(c.IR));
    printf("  MAR = %02X      MDR = %02X\n", c.MAR, c.MDR);
    printf("  ZF  = %d       SF  = %d       %s\n",
           c.ZF, c.SF, c.fermo ? "FERMA" : "in esecuzione");
    printf("\n");
}
