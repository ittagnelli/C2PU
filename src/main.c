#include <stdio.h>
#include "test.h"
#include "debugger.h"

int main(void)
{
    printf("C2PU\n");

    test_ram();
    debugger_dump_ram();

    test_load_programma1();
    debugger_dump_ram();

    test_run_programma1();
    debugger_dump_cpu();
    debugger_dump_ram();

    test_alu();
    test_run_programma2();
    debugger_dump_cpu();
    debugger_dump_ram();

    return 0;
}
