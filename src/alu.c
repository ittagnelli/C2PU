#include "alu.h"

struct risultato alu_add(byte op1, byte op2)
{
    byte valore = op1 + op2;

    return (struct risultato) {
        .valore = valore,
        .ZF = (valore == 0),
        .SF = (valore > 127)
    };
}

struct risultato alu_sub(byte op1, byte op2)
{
    byte valore = op1 - op2;   // sottrazione a 8 bit: 03h - 05h = FEh

    return (struct risultato) {
        .valore = valore,
        .ZF = (valore == 0),
        .SF = (valore > 127)
    };
}
