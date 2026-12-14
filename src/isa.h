#ifndef ISA_H
#define ISA_H

#include "types.h"

//tipo istruzione
struct ISTRUZIONE
{
    const char *nome; //es. mov A,n
    byte lunghezza;   //1|2 byte - 0 codice non valido
};

// la specifica: definita in isa.c
extern const struct ISTRUZIONE tabella_istruzioni[NUM_OPCODES];

#endif

