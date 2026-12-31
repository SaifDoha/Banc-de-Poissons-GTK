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

# Version en ligne : le cœur de la simulation, compilé en WebAssembly avec Emscripten
COEUR   = boids bandes requins rendu_bp algues tortue baleine types_poissons

web: | site
	emcc -std=gnu11 -O2 -Iweb/include -Isrc web/web.c web/cairo_web.c $(COEUR:%=src/%.c) \
	  -sALLOW_MEMORY_GROWTH=1 -sMODULARIZE=1 -sEXPORT_NAME=BancDePoissons \
	  -sEXPORTED_RUNTIME_METHODS=UTF8ToString -sENVIRONMENT=web -o site/simulation.js
	cp web/index.html web/style.css web/page.js site/
	python3 web/images.py ressources site/images

site:
	mkdir -p $@

clean:
	rm -rf build site $(CIBLE) $(CIBLE).exe

.PHONY: all run web clean
