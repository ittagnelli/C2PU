#include <stdio.h>
#include "test.h"
#include "debugger.h"

int main(void)
{
    printf("C2PU\n");

    test_ram();
    debugger_dump_ram();

    return 0;
}
