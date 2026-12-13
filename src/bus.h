#ifndef BUS_H
#define BUS_H

#include "types.h"

//prototipi delle funzioni
void bus_write(byte indirizzo, byte valore);
byte bus_read(byte indirizzo);

#endif
