#ifndef RAM_H
#define RAM_H

#include "types.h"

//prototipi delle funzioni
void ram_controller_write(byte indirizzo, byte valore);
byte ram_controller_read(byte indirizzo);
void ram_controller_init(void);
byte ram_ispeziona(byte indirizzo);

#endif
