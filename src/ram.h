#ifndef RAM_H
#define RAM_H

#include "types.h"

//definiamo larghezza del bus e dimensione della RAM
#define BUS_SIZE 8
#define RAM_SIZE (1 << BUS_SIZE)

//prototipi delle funzioni
void ram_write(byte indirizzo, byte valore);
byte ram_read(byte indirizzo);
byte ram_ispeziona(byte indirizzo);

#endif
