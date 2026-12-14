# C2PU — compilazione dei tre programmi
#
#   make          compila il simulatore         -> ./c2pu
#   make test     compila ed esegue i test      -> ./c2pu-test
#   make asm      compila l'assemblatore        -> ./c2asm
#   make clean    cancella gli eseguibili

CC     = gcc
CFLAGS = -std=c11 -Wall -Wextra -pedantic -Wstrict-prototypes -Wmissing-prototypes -Wconversion

# i moduli della macchina: tutti i .c di src/ tranne il main del simulatore
MODULI = $(filter-out src/main.c, $(wildcard src/*.c))
HEADER = $(wildcard src/*.h)

.PHONY: all test asm clean

all: c2pu

# il simulatore: tutti i file di src/ (contiene il suo main)
c2pu: $(wildcard src/*.c) $(HEADER)
	$(CC) $(CFLAGS) src/*.c -o $@

# i test: i moduli della macchina + test/ (con il main dei test)
c2pu-test: $(MODULI) $(HEADER) $(wildcard test/*.c test/*.h)
	$(CC) $(CFLAGS) -Isrc $(MODULI) test/*.c -o $@

test: c2pu-test
	./c2pu-test

# l'assemblatore: da src/ prende solo la specifica delle istruzioni
c2asm: src/isa.c src/isa.h src/types.h $(wildcard asm/*.c asm/*.h)
	$(CC) $(CFLAGS) -Isrc src/isa.c asm/*.c -o $@

asm: c2asm

clean:
	rm -f c2pu c2pu-test c2asm
