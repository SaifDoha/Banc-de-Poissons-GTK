#include "ui_callbacks.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CB_MAX 256

typedef struct {
    char        *nom;
    AppCallback  fn;
} CBEntry;

static CBEntry _reg[CB_MAX];
static int     _nb = 0;

/* ============================================================
   CB_Enregistrer — ajoute ou met à jour une action
   ============================================================ */
void CB_Enregistrer(const char *nom, AppCallback fn)
{
    if (!nom || !fn) return;

    if (_nb >= CB_MAX) {
        fprintf(stderr,
            "[CB] Registre plein — impossible d'enregistrer '%s' (max=%d)\n",
            nom, CB_MAX);
        return;
    }

    /* Si le nom existe déjà : mise à jour du pointeur */
    for (int i = 0; i < _nb; i++)
        if (strcmp(_reg[i].nom, nom) == 0) {
            _reg[i].fn = fn;
            return;
        }

    /* Nouveau : ajouter à la fin */
    _reg[_nb].nom = strdup(nom);
    _reg[_nb].fn  = fn;
    _nb++;
}

/* ============================================================
   CB_Resoudre — retourne le pointeur de fonction ou NULL
   ============================================================ */
AppCallback CB_Resoudre(const char *nom)
{
    if (!nom) return NULL;

    for (int i = 0; i < _nb; i++)
        if (strcmp(_reg[i].nom, nom) == 0)
            return _reg[i].fn;

    return NULL;
}

/* ============================================================
   CB_Liberer — libère toute la mémoire du registre
   ============================================================ */
void CB_Liberer(void)
{
    for (int i = 0; i < _nb; i++) {
        free(_reg[i].nom);
        _reg[i].nom = NULL;
        _reg[i].fn  = NULL;
    }
    _nb = 0;
}
