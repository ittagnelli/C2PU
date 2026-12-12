#include <stdio.h>
#include "ram.h"
#include "debugger.h"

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
