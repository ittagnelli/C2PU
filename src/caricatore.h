#ifndef CARICATORE_H
#define CARICATORE_H

#include "types.h"

void caricatore_carica_array(const byte programma[], int lunghezza);
int caricatore_carica_file(const char *nome_file);   // byte caricati, -1 se errore

#endif
