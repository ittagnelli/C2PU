; programma 2: le istruzioni dell'ALU
mov A,0Ah
mov B,03h
add A,B
sub A,B
inc A
inc B
dec B
dec A
cmp A,0Ah       ; A == 0Ah -> ZF = 1
jz 10h          ; salta mov A,99h
mov A,99h
mov [40h],A
mov B,0Ch
sub A,B         ; 0Ah - 0Ch = FEh
mov [41h],A
halt
