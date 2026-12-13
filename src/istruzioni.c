#include "istruzioni.h"
#include "types.h"

//tipo istruzione
struct ISTRUZIONE
{
    const char *nome; //es. mov A,n
    byte lunghezza;   //1|2 byte - 0 codice non valido
};

//la tabella delle istruzioni della CPU
static const struct ISTRUZIONE istruzioni[NUM_OPCODES] = {
    [0x13] = { "mov A,[X]", 2}
};

byte istruzioni_len(byte opcode)
{
    return istruzioni[opcode].lunghezza;
}

const char *istruzioni_nome(byte opcode)
{
    return istruzioni[opcode].nome;
}
