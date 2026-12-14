#include <stdio.h>
#include "caricatore.h"
#include "cpu.h"
#include "debugger.h"

int main(int argc, char *argv[])
{
    printf("===============================================\n");
    printf("  C2PU - CPU Didattica - prof.Mancusoa - 2026  \n");
    printf("===============================================\n\n");

    if(argc != 2) {
        printf("Uso: %s <programma.bin>\n\n", argv[0]);
        return 1;
    }

    //carica il programma in memoria
    int n = caricatore_carica_file(argv[1]);
    if(n < 0) {
        printf(">> ERRORE - C2PU non può caricare il file %s <<\n", argv[1]);
        return 1;
    }
    printf(">> C2PU - Caricati %d byte\n", n);

    //esegue il programma
    cpu_reset();
    
    while(!cpu_ispeziona().fermo)
        cpu_passo();

    debugger_dump_cpu();
    debugger_dump_ram();

    return 0;
}
