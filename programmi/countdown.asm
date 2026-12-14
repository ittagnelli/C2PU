; countdown: conta da 5 a 0 e salva in 44h il numero di giri
; risultato atteso: RAM[44h] = 05h
mov A,05h       ; 00: contatore = 5
mov B,00h       ; 02: giri = 0
inc B           ; 04: inizio del ciclo: giri + 1
dec A           ; 05: contatore - 1 (aggiorna ZF)
jnz 04h         ; 06: se il contatore non e' 0, torna a 04h
mov [44h],B     ; 08: salva il numero di giri
halt            ; 0A
