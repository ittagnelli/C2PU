#ifndef CPU_H
#define CPU_H

#include "types.h"
#include <stdbool.h>

// la CPU: i registri e i flag (libro, U1 pp. 10-11)
struct CPU
{
    // registri di uso generale
    byte A;     // accumulatore
    byte B;     // registro B

    // registri di controllo
    byte PC;    // Program Counter: indirizzo della prossima istruzione
    byte IR;    // Instruction Register: codice operativo dell'istruzione corrente
    byte MAR;   // Memory Address Register: indirizzo da leggere o scrivere in RAM
    byte MDR;   // Memory Data Register: dato letto o da scrivere in RAM

    // flag del registro di stato
    bool ZF;    // Zero Flag: true se l'ultimo risultato è zero
    bool SF;    // Sign Flag: true se l'ultimo risultato ha il bit più significativo a 1

    bool fermo;  // true quando la CPU si è fermata
};


// interfaccia verso l'esterno (definite in cpu.c)
struct CPU cpu_ispeziona(void); // copia dello stato: sola lettura
void cpu_reset(void);           // segnale di reset
void cpu_passo(void);           // esegue un'istruzione: fetch, decode, execute

#endif
