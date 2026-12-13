# Compila todos los programas de la práctica que estén en la carpeta
# (no todos se reparten a la vez).
#   make          compila todo lo que haya
#   make prueba   comprueba OpenMP y ejecuta con ejemplo.txt (debe dar 252)
#   make datos    genera pocos.txt (10 IDs distintos) y muchos.txt (100 000)
#   make clean    borra ejecutables
#
# En macOS, "gcc" es clang y no trae OpenMP: hace falta  brew install libomp
# (o usar el gcc de Homebrew: make CC=gcc-15). En Linux basta con gcc.

# make define CC=cc por defecto, así que "CC ?= gcc" no tendría efecto.
ifeq ($(origin CC),default)
  CC = gcc
endif
CFLAGS  = -O2 -std=c11 -Wall -Wextra
N      ?= 20000000

UNAME := $(shell uname -s)
ifeq ($(UNAME),Darwin)
  ifeq ($(findstring gcc-,$(CC)),gcc-)
    OMPFLAGS = -fopenmp
  else
    LIBOMP  := $(shell brew --prefix libomp 2>/dev/null)
    OMPFLAGS = -Xpreprocessor -fopenmp -I$(LIBOMP)/include -L$(LIBOMP)/lib -lomp
  endif
else
  OMPFLAGS = -fopenmp
endif

# En Windows la pila es de 1 MB y las copias privadas de reduction no caben.
ifeq ($(OS),Windows_NT)
  OMPFLAGS += -Wl,--stack,268435456
endif

SIN_OMP = esqueleto secuencial generar
CON_OMP = hola practica pruebas consistencia

# Solo los programas cuyo .c está en la carpeta.
hay = $(basename $(wildcard $(addsuffix .c,$(1))))

all: $(call hay,$(SIN_OMP) $(CON_OMP))

$(SIN_OMP): %: %.c
	$(CC) $(CFLAGS) -o $@ $<

$(CON_OMP): %: %.c
	$(CC) $(CFLAGS) -o $@ $< $(OMPFLAGS)

prueba: all
	./hola
	$(foreach p,$(call hay,esqueleto secuencial),./$(p) ejemplo.txt;)
	$(if $(wildcard practica.c),./practica ejemplo.txt 0)

datos: generar
	./generar $(N) 10 > pocos.txt
	./generar $(N) 100000 > muchos.txt

clean:
	rm -f $(SIN_OMP) $(CON_OMP) $(addsuffix .exe,$(SIN_OMP) $(CON_OMP))

.PHONY: all prueba datos clean
