#ifndef BALEINE_H
#define BALEINE_H

#include "structures.h"
#include <gtk/gtk.h>
#include <cairo.h>

/* ── État d'une baleine en transit ─────────────────────────────
   La baleine traverse l'écran de gauche à droite (ou inverse).
   Un petit banc de poissons-pilotes nage juste en-dessous d'elle.
   Elle n'interagit pas avec les boids normaux — elle est
   indépendante du système de bandes.
   ──────────────────────────────────────────────────────────── */

#define BALEINE_NB_PILOTES   6      /* poissons sous la baleine  */
#define BALEINE_OFFSET_Y    55.0    /* décalage vertical pilotes */
#define BALEINE_SPREAD      40.0    /* étalement horizontal      */

typedef struct {
    double x, y;           /* position centre baleine           */
    double vx;             /* vitesse horizontale (±)           */
    double ondulation;     /* phase nageoire caudale            */

    /* Poissons-pilotes : positions relatives au centre baleine  */
    double pilote_phase[BALEINE_NB_PILOTES]; /* zigzag individuel */

    int    actif;          /* 1 = en transit, 0 = hors écran    */
    int    va_droite;      /* sens de traversée                  */
} Baleine;

/* ── API publique ─────────────────────────────────────────────── */
void baleine_init   (void);
void baleine_update (void);
void baleine_dessiner(cairo_t *cr);
void baleine_liberer(void);
void baleine_forcer_passage(void);   /* forcer passage immédiat  */
void baleine_arreter(void);
#endif
