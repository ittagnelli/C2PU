#include "ram.h"

static byte ram[RAM_SIZE]; //la memoria RAM da RAM_SIZE(256) byte

//la RAM espone solo le funzionalità del controller 
//che sa come si accede alle celle di memoria
//non è necessario controllare indirizzo perché vale sempre 0-255(byte)

void ram_controller_write(byte indirizzo, byte valore)
{
    ram[indirizzo] = valore;
}

byte ram_controller_read(byte indirizzo)
{
    return ram[indirizzo];
}

void ram_controller_init(void)
{
    for(int i = 0; i < RAM_SIZE; i++)
        ram[i] = 0x00;  
}

//funzione del simulatore per ispezionare la RAM
//come uno strumento esterno alla CPU
byte ram_ispeziona(byte indirizzo)
{
    return ram[indirizzo];
}
