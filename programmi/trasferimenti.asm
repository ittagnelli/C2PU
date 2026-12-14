; programma 1: trasferimenti e salto
mov A,07h       ; A = 07h
mov [40h],A     ; RAM[40h] = A
mov B,[40h]     ; B = RAM[40h]
jmp 0Ah         ; salta mov A,99h
mov A,99h       ; non viene eseguita
nop
halt
