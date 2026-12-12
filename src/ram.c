#include "ram.h"

static byte ram[RAM_SIZE]; //la memoria RAM da RAM_SIZE(256) byte

//non è necessario controllare indirizzo perché vale sempre 0-255(byte)
void ram_write(byte indirizzo, byte valore)
{
    ram[indirizzo] = valore;
}

byte ram_read(byte indirizzo)
{
    return ram[indirizzo];
}

//funzione del simulatore per ispezionare la RAM
//come uno strumento esterno alla CPU
byte ram_ispeziona(byte indirizzo)
{
    return ram[indirizzo];
}
