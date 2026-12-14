#include <stdio.h>
#include <stdbool.h>
#include "caricatore.h"
#include "bus.h"
#include "ram.h"
 
//Carica in RAM, a partire da 00h, il programma contenuto in un array
void caricatore_carica_array(const byte programma[], int lunghezza)
{
    ram_controller_init();
    for(int i = 0; i < lunghezza; i++)
        bus_write((byte)i, programma[i]);
}

//Carica in RAM, a partire da 00h, il programma contenuto in un file .bin
//(prodotto da c2asm). Il file e' un'immagine della memoria: il byte
//numero i del file va all'indirizzo i.
//
//Restituisce il numero di byte caricati, oppure -1 se il file non si
//apre o e' piu' grande della memoria.
int caricatore_carica_file(const char *nome_file)
{
    byte programma[RAM_SIZE];

    FILE *file = fopen(nome_file, "rb");     // "rb": lettura, file binario
    if (file == NULL)
        return -1;                           // il file non esiste o non si apre

    // legge al massimo RAM_SIZE byte; fread dice quanti ne ha letti davvero
    size_t letti = fread(programma, 1, RAM_SIZE, file);

    // se dopo RAM_SIZE byte il file non e' finito, non sta in memoria
    bool troppo_lungo = (fgetc(file) != EOF);

    fclose(file);

    if (troppo_lungo)
        return -1;

    caricatore_carica_array(programma, (int)letti);
    return (int)letti;
}
