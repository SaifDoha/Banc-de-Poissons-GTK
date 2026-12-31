# Banc de poissons : compilation avec GTK 3
CC      = gcc
CFLAGS  = -std=gnu11 -O2 -Wall -Wextra $(shell pkg-config --cflags gtk+-3.0)
LDLIBS  = $(shell pkg-config --libs gtk+-3.0) -lm

SRC     = $(wildcard src/*.c)
OBJ     = $(SRC:src/%.c=build/%.o)
CIBLE   = banc_poisson

all: $(CIBLE)

$(CIBLE): $(OBJ)
	$(CC) $^ -o $@ $(LDLIBS)

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) -c $< -o $@

build:
	mkdir -p $@

# Les images sont lues depuis le dossier courant : on lance depuis ressources/
run: $(CIBLE)
	cd ressources && ../$(CIBLE)

clean:
	rm -rf build $(CIBLE) $(CIBLE).exe

.PHONY: all run clean
