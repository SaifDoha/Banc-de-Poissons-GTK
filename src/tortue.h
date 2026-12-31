#ifndef TORTUE_H
#define TORTUE_H

#include "structures.h"
#include <gtk/gtk.h>
#include <cairo.h>

/* ── Tortue de mer ──────────────────────────────────────────────
   Nage lentement en diagonale à travers l'écran.
   Elle suit un waypoint aléatoire, évite les bords et les
   obstacles. Elle peut être spawné manuellement ou apparaître
   automatiquement toutes les N secondes.
   ──────────────────────────────────────────────────────────── */

typedef struct {
    double x, y;           /* position                          */
    double vx, vy;         /* vélocité                         */
    double angle;          /* angle de nage (pour le dessin)   */
    double nageoire_phase; /* animation nageoires              */

    double target_x, target_y;   /* waypoint courant           */
    int    target_frames;         /* frames avant nouveau wp    */

    int    actif;          /* 1 = visible, 0 = hors-scène      */
    int    timer_apparition; /* compte à rebours avant spawn   */
} Tortue;

/* ── API publique ─────────────────────────────────────────────── */
void tortue_init    (void);
void tortue_update  (void);
void tortue_dessiner(cairo_t *cr);
void tortue_spawner (void);          /* forcer apparition        */
void tortue_liberer (void);

#endif
