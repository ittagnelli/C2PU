#ifndef TYPES_H
#define TYPES_H

#include <stdint.h>

//definiamo un byte
typedef uint8_t byte;

// costanti della macchina
// bus indirizzi da 8 bit -> 2^8 = 256 celle di RAM
#define BUS_SIZE 8
#define RAM_SIZE (1 << BUS_SIZE)

// codice operativo da 8 bit -> 2^8 = 256 righe nella tabella delle istruzioni
// (indipendente dal bus: che anche qui sia 256 è una coincidenza)
#define OPCODE_SIZE 8
#define NUM_OPCODES (1 << OPCODE_SIZE)

#endif
