#include "cpu.h"
#include "bus.h"
#include "decoder.h"
#include "alu.h"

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
    byte istruzione_len = decoder_len(cpu.IR);
    
    if(istruzione_len == 2)
    {
        cpu.MAR = cpu.PC + 1;
        cpu.MDR = bus_read(cpu.MAR);
    } 
    else if(istruzione_len == 0) 
    {
        cpu.fermo = true;
        return;
    }
    cpu.PC = cpu.PC + istruzione_len;
}

static void execute(void)
{
    //per le istruzioni da 2 byte
    //l'operando alla fine della fase didecode
    //è posizionato nel registro MDR
    

    struct risultato ris;
    switch(cpu.IR)
    {
        case 0x13:
            cpu.MAR = cpu.MDR;
            cpu.MDR = bus_read(cpu.MAR);
            cpu.A = cpu.MDR;
            break;
        case 0x1E:
            cpu.MAR = cpu.MDR;
            cpu.MDR = bus_read(cpu.MAR);
            cpu.B = cpu.MDR;
            break;
        case 0x19:
            cpu.MAR = cpu.MDR;
            cpu.MDR = cpu.A;
            bus_write(cpu.MAR, cpu.MDR);
            break;
        case 0x1A:
            cpu.MAR = cpu.MDR;
            cpu.MDR = cpu.B;
            bus_write(cpu.MAR, cpu.MDR);
            break;
        case 0x16:
            cpu.A = cpu.MDR;
            break;
        case 0x17:
            cpu.B = cpu.MDR;
            break;
        case 0x21:
            ris = alu_add(cpu.A, cpu.B);
            cpu.A = ris.valore;
            cpu.ZF = ris.ZF;
            cpu.SF = ris.SF;
            break;
        case 0x31:
            ris = alu_sub(cpu.A, cpu.B);
            cpu.A = ris.valore;
            cpu.ZF = ris.ZF;
            cpu.SF = ris.SF;
            break;
        case 0x41:
            ris = alu_add(cpu.A, 0x01);
            cpu.A = ris.valore;
            cpu.ZF = ris.ZF;
            cpu.SF = ris.SF;
            break;
        case 0x52:
            ris = alu_add(cpu.B, 0x01);
            cpu.B = ris.valore;
            cpu.ZF = ris.ZF;
            cpu.SF = ris.SF;
            break;
        case 0x61:
            ris = alu_sub(cpu.A, 0x01);
            cpu.A = ris.valore;
            cpu.ZF = ris.ZF;
            cpu.SF = ris.SF;
            break;
        case 0x72:
            ris = alu_sub(cpu.B, 0x01);
            cpu.B = ris.valore;
            cpu.ZF = ris.ZF;
            cpu.SF = ris.SF;
            break;
        case 0x32:
            ris = alu_sub(cpu.A, cpu.MDR);
            cpu.ZF = ris.ZF;
            cpu.SF = ris.SF;
            break;
        case 0x90:
            cpu.PC = cpu.MDR;
            break;
        case 0x91:
            if(cpu.ZF) 
                cpu.PC = cpu.MDR;
            break;
        case 0x92:
            if(!cpu.ZF)
                cpu.PC = cpu.MDR;
            break;
        case 0x00:
            break;
        case 0xFF:
            cpu.fermo = true;
            break;
        default: break; // impossibile: decode() ha già scartato i codici non validi
    }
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

void cpu_passo(void)
{
    fetch();
    decode();
    if (cpu.fermo) // codice non valido: niente execute
        return;
    execute();
}
