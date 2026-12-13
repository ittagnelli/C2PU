#include "bus.h"
#include "ram.h"

//la cpu legge e scrive sul bus
//sul bus al momento c'è solo la ram

void bus_write(byte indirizzo, byte valore)
{
    ram_controller_write(indirizzo, valore); 
}

byte bus_read(byte indirizzo)
{
    return ram_controller_read(indirizzo);
}
