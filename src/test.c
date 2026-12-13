#include <stdio.h>
#include <stdbool.h>
#include "bus.h"
#include "ram.h"
#include "cpu.h"
#include "alu.h"
#include "test.h"

static void test_titolo(const char *titolo)
{
    printf("\n====================================\n");
    printf("TEST [%s]\n", titolo);
    printf("====================================\n");
}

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
    test_titolo("Scrittura RAM");
    ram_controller_init();
    bus_write(0x00, 0x16);
    bus_write(0x42, 0xF4);
    bus_write(0xFF, 0xAB);

    test_verifica(ram_ispeziona(0x00) == 0x16, "prima cella (00h)");
    test_verifica(ram_ispeziona(0x42) == 0xF4, "esempio del libro (42h)");
    test_verifica(ram_ispeziona(0xFF) == 0xAB, "ultima cella (FFh)");
}


static const byte programma1[] = {
    0x16, 0x07, //mov A,07h
    0x19, 0x40, //mov [40h],A
    0x1E, 0x40, //mov B,[40h]
    0x90, 0x0A, //jmp 0Ah
    0x16, 0x99, //mov A,99h    ← deve essere saltata
    0x00,     //nop
    0xFF     //halt
};
    
static void load_programma(const byte programma[], int size)
{
    ram_controller_init();
    for(int i = 0; i < size; i++)
        
        bus_write((byte)i, programma[i]);
}

void test_load_programma1(void)
{
    test_titolo("Load programma 1");
    int programma1_len = sizeof(programma1) / sizeof(programma1[0]);
    load_programma(programma1, programma1_len);
    for(int i = 0; i < programma1_len; i++)
        test_verifica(ram_ispeziona((byte)i) == programma1[i], "check istruzione");
}

void test_run_programma1(void)
{
    test_titolo("Run programma 1");
    int programma1_len = sizeof(programma1) / sizeof(programma1[0]);
    load_programma(programma1, programma1_len);
    cpu_reset();
    int passi = 0;
    while (!cpu_ispeziona().fermo && passi < 100) {
        cpu_passo();
        passi++;
    }
    const struct CPU cpu = cpu_ispeziona();
    test_verifica(ram_ispeziona(0x40) == 0x07, "RAM[40h] == 07h");
    test_verifica(cpu.A == 0x07, "A == 0x07");
    test_verifica(cpu.B == 0x07, "B == 0x07");
    test_verifica(cpu.PC == 0x0C, "PC == 0x0C");
    test_verifica(cpu.IR == 0xFF, "IR == 0xFF");
    test_verifica(cpu.MAR == 0x0B, "MAR == 0x0B");
    test_verifica(cpu.MDR == 0xFF, "MDR == 0xFF");
    test_verifica(cpu.ZF == false, "ZF == false");
    test_verifica(cpu.SF == false, "SF == false");
    test_verifica(cpu.fermo == true, "fermo == true");
    test_verifica(passi == 6, "6 passi (il jmp salta mov A,99h)");
}

void test_alu(void)
{
    test_titolo("Test ALU");
    struct risultato ris;

    //0x02 + 0x0D
    ris = alu_add(0x02, 0x0D);
    test_verifica(ris.valore == 0x0F, "0x02 + 0x0D = 0x0F");
    test_verifica(ris.ZF == false, "ZF = false");
    test_verifica(ris.SF == false, "SF = false");

    //0x7F + 0x01
    ris = alu_add(0x7F, 0x01);
    test_verifica(ris.valore == 0x80, "0x7F + 0x01 = 0x80");
    test_verifica(ris.ZF == false, "ZF = false");
    test_verifica(ris.SF == true, "SF = true");

    //0xFF + 0x01
    ris = alu_add(0xFF, 0x01);
    test_verifica(ris.valore == 0x00, "0xFF + 0x01 = 0x00");
    test_verifica(ris.ZF == true, "ZF = true");
    test_verifica(ris.SF == false, "SF = false");

    //0x05 - 0x05
    ris = alu_sub(0x05, 0x05);
    test_verifica(ris.valore == 0x00, "0x05 - 0x05 = 0x00");
    test_verifica(ris.ZF == true, "ZF = true");
    test_verifica(ris.SF == false, "SF = false");

    //0x03 - 0x05
    ris = alu_sub(0x03, 0x05);
    test_verifica(ris.valore == 0xFE, "0x03 - 0x05 = 0xFE");
    test_verifica(ris.ZF == false, "ZF = false");
    test_verifica(ris.SF == true, "SF = true");

    //0x00 - 0x01
    ris = alu_sub(0x00, 0x01);
    test_verifica(ris.valore == 0xFF, "0x00 - 0x01 = 0xFF");
    test_verifica(ris.ZF == false, "ZF = false");
    test_verifica(ris.SF == true, "SF = true");
}

static const byte programma2[] = {
    0x16, 0x0A, //00: mov A,0Ah    A = 0Ah
    0x17, 0x03, //02: mov B,03h    B = 03h
    0x21,       //04: add A,B      A = 0Dh
    0x31,       //05: sub A,B      A = 0Ah
    0x41,       //06: inc A        A = 0Bh
    0x52,       //07: inc B        B = 04h
    0x72,       //08: dec B        B = 03h
    0x61,       //09: dec A        A = 0Ah
    0x32, 0x0A, //0A: cmp A,0Ah    A == 0Ah -> ZF = 1, A non cambia
    0x91, 0x10, //0C: jz 10h       ZF = 1 -> salta
    0x16, 0x99, //0E: mov A,99h    <- deve essere saltata
    0x19, 0x40, //10: mov [40h],A  RAM[40h] = 0Ah
    0x17, 0x0C, //12: mov B,0Ch    B = 0Ch
    0x31,       //14: sub A,B      A = 0Ah - 0Ch = FEh (-2), SF = 1
    0x19, 0x41, //15: mov [41h],A  RAM[41h] = FEh
    0xFF        //17: halt
};

void test_run_programma2(void)
{
    test_titolo("Run programma 2 (ALU)");
    int programma2_len = sizeof(programma2) / sizeof(programma2[0]);
    load_programma(programma2, programma2_len);
    cpu_reset();
    int passi = 0;
    while (!cpu_ispeziona().fermo && passi < 100) {
        cpu_passo();
        passi++;
    }
    const struct CPU cpu = cpu_ispeziona();
    test_verifica(ram_ispeziona(0x40) == 0x0A, "RAM[40h] == 0Ah (cmp non modifica A)");
    test_verifica(ram_ispeziona(0x41) == 0xFE, "RAM[41h] == FEh (0Ah - 0Ch)");
    test_verifica(cpu.A == 0xFE, "A == FEh");
    test_verifica(cpu.B == 0x0C, "B == 0Ch");
    test_verifica(cpu.ZF == false, "ZF == false");
    test_verifica(cpu.SF == true, "SF == true (risultato negativo)");
    test_verifica(cpu.PC == 0x18, "PC == 18h");
    test_verifica(cpu.fermo == true, "fermo == true");
    test_verifica(passi == 15, "15 passi (il jz salta mov A,99h)");
}

