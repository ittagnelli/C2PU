#ifndef RAM_H
#define RAM_H

#include "types.h"

//prototipi delle funzioni
void ram_controller_write(byte indirizzo, byte valore);
byte ram_controller_read(byte indirizzo);
byte ram_ispeziona(byte indirizzo);

#endif
