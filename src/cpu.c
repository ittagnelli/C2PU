#include "cpu.h"
#include "bus.h"

//====CPU e REGISTRI====
static struct CPU cpu; //Questa è la CPU

//====CONTROL UNIT====
//implementa il ciclo fetch-decode-execute
static void fetch(void)
{
    cpu.MAR = cpu.PC;
    cpu.MDR = bus_read(cpu.MAR);
    cpu.IR = cpu.MDR;
}

static void decode(void)
{
    switch(cpu.IR)
    {
        case 0x0:
             ;
        break;
        default:
        ;
    }
}

static void execute(void)
{
    ;    
}
  
//====INTERFACIA ESTERNA====
struct CPU cpu_ispeziona(void)
{
    return cpu;
}

//set di tutti i registri a zero
void cpu_reset(void)
{
    cpu.A = 0x0;
    cpu.B = 0x0;
    cpu.PC = 0x0;
    cpu.IR = 0x0;
    cpu.MAR = 0x0;
    cpu.MDR = 0x0;
    cpu.ZF = false;
    cpu.SF = false;
    cpu.fermo = false;
}

