
#ifndef ISTRUZIONI_H
#define ISTRUZIONI_H

#include "types.h"

//prototipi
byte istruzioni_len(byte opcode); //fornisce la lunghezza di un opcode
const char *istruzioni_nome(byte opcode); // restituisce il nome di un opcode
                                         
#endif

