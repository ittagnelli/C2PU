
#ifndef DECODER_H
#define DECODER_H

#include "types.h"

//prototipi
byte decoder_len(byte opcode); //fornisce la lunghezza di un opcode
const char *decoder_nome(byte opcode); // restituisce il nome di un opcode
                                         
#endif

