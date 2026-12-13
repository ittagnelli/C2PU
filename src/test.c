#include <stdio.h>
#include <stdbool.h>
#include "bus.h"
#include "ram.h"
#include "test.h"

static void test_verifica(bool test, const char *descrizione)
{
    printf("TEST: %s -> ", descrizione);
    if(test)
        printf("OK\n");
    else
        printf("ERRORE\n");
}

void test_ram(void)
{
    bus_write(0x00, 0x16);
    bus_write(0x42, 0xF4);
    bus_write(0xFF, 0xAB);

    test_verifica(ram_ispeziona(0x00) == 0x16, "prima cella (00h)");
    test_verifica(ram_ispeziona(0x42) == 0xF4, "esempio del libro (42h)");
    test_verifica(ram_ispeziona(0xFF) == 0xAB, "ultima cella (FFh)");
}
