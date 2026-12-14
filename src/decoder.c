#include "decoder.h"
#include <stddef.h>
#include "isa.h"

byte decoder_len(byte opcode)
{
    return tabella_istruzioni[opcode].lunghezza;
}

const char *decoder_nome(byte opcode)
{
    const char *nome = tabella_istruzioni[opcode].nome;

    return nome == NULL ? "???" : nome;
}
