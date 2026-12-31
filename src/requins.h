#ifndef REQUINS_H
#define REQUINS_H

#include "structures.h"
#include <cairo.h>

/* ── Requin autonome ─────────────────────────────────────────────
   Contrairement au prédateur contrôlé à la souris, le requin
   autonome est spawné dans l'aquarium et chasse les poissons
   les plus proches avec une IA simple (pursue + wander).
   Il peut en exister plusieurs simultanément.
   ─────────────────────────────────────────────────────────────── */

#define REQUINS_MAX 8

/* ── Particules de sang ──────────────────────────────────────── */
#define SANG_MAX 120

typedef struct {
    double x, y;
    double vx, vy;
    double life;       /* 1.0 → 0.0 */
    double taille;
    int    actif;
} ParticuleSang;

extern ParticuleSang sang_particules[SANG_MAX];

void sang_spawner(double x, double y);
void sang_update(void);
void sang_dessiner(cairo_t *cr);

typedef struct Requin {
    Vector position;
    Vector velocity;
    double wander_angle;   /* angle de vagabondage               */
    int    actif;
    int    chasse;         /* 1 = cible verrouillée              */
    double energie;        /* 0..1, diminue en chassant           */
    double prev_x, prev_y; /* pour calcul sens                   */
    double anim_phase;     /* phase d'animation (radians, nage)   */
    struct Requin *next;
} Requin;

/* Liste chaînée des requins actifs */
extern Requin *requins_liste;

void   requins_init     (void);
void   requins_update   (void);
void   requins_dessiner (cairo_t *cr);
void   requins_liberer  (void);
Requin *requin_spawner  (double x, double y);
void   requin_supprimer_mort(void);
void requins_supprimer_dernier(void);
#endif
