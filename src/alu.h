#ifndef ALU_H
#define ALU_H

#include "types.h"
#include <stdbool.h>

// le uscite dell'ALU: risultato (uscita dati) e flag (linee di stato)
struct risultato 
{
    byte valore;
    bool ZF;
    bool SF;
};

struct risultato alu_add(byte op1, byte op2);
struct risultato alu_sub(byte op1, byte op2);

#endif
