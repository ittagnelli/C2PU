#include "decoder.h"
#include <stddef.h>

//tipo istruzione
struct ISTRUZIONE
{
    const char *nome; //es. mov A,n
    byte lunghezza;   //1|2 byte - 0 codice non valido
};

//la tabella delle istruzioni della CPU
static const struct ISTRUZIONE tabella_istruzioni[NUM_OPCODES] = {
    //Istruzioni di trasferimento dalla memoria in un registro
    [0x13] = { "mov A,[x]", 2 }, //A ← contenuto della cella x
    [0x1E] = { "mov B,[x]", 2 }, //B ← contenuto della cella x

    //Istruzioni di trasferimento da un registro alla memoria
    [0x19] = { "mov [x],A", 2 }, //cella x ← A
    [0x1A] = { "mov [x],B", 2 }, //cella x ← B
    
    //Istruzioni di trasferimento di un valore immediato in un registro
    [0x16] = { "mov A,n", 2 }, //A ← n
    [0x17] = { "mov B,n", 2 }, //B ← n

    //Istruzioni aritmetico-logiche
    [0x21] = { "add A,B", 1 }, //A ← A + B (aggiorna ZF, SF)
    [0x31] = { "sub A,B", 1 }, //A ← A − B (aggiorna ZF, SF)
    [0x41] = { "inc A", 1 },   //A ← A + 1 (aggiorna ZF, SF)
    [0x52] = { "inc B", 1 },   //B ← B + 1 (aggiorna ZF, SF)
    [0x61] = { "dec A", 1 },   //A ← A − 1 (aggiorna ZF, SF)
    [0x72] = { "dec B", 1 },   //B ← B − 1 (aggiorna ZF, SF)
    [0x32] = { "cmp A,n", 2 }, //calcola A − n, aggiorna solo ZF e SF

    //Istruzioni di salto
    [0x90] = { "jmp x", 2 }, //PC ← x
    [0x91] = { "jz x", 2 },  //se ZF = 1, PC ← x
    [0x92] = { "jnz x", 2 }, //se ZF = 0, PC ← x

    //Altre istruzioni
    [0x00] = { "nop", 1 }, //nessuna operazione
    [0xFF] = { "halt", 1 } //ferma la CPU
};

byte decoder_len(byte opcode)
{
    return tabella_istruzioni[opcode].lunghezza;
}

const char *decoder_nome(byte opcode)
{
    const char *nome = tabella_istruzioni[opcode].nome;

    return nome == NULL ? "???" : nome;
}
