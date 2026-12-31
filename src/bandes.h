#ifndef BANDES_H
#define BANDES_H

#include "structures.h"

typedef struct Bande Bande;

Bande *bande_creer(Fish *premier);
void bande_ajouter_poisson(Bande *b, Fish *f);
void bande_ajouter_nouveau_poisson(Bande *b, double x, double y);
void bande_elire_chef(Bande *b);
void bande_verifier_chef(Bande *b);
Vector bande_centre(Bande *b);
void bande_fusionner(Bande *dst, Bande *src);
Bande *bande_scinder(Bande *b);
void bandes_update_all(void);
void bandes_supprimer_morts(void);
void bande_nouveau_waypoint(Bande *b);void bandes_vider_tout(void);
void bandes_spawner_poisson(double x, double y, int type);

#endif
