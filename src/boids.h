#ifndef BOIDS_H
#define BOIDS_H

#include "structures.h"
#include "bandes.h"

void boids_update_fish(Fish *fish, Bande *bande);

Vector boids_cohesion(Fish *fish, Bande *bande);
Vector boids_separation(Fish *fish, Bande *bande);
Vector boids_alignement(Fish *fish, Bande *bande);
Vector boids_zigzag(Fish *fish);

Vector boids_forward_drive(Fish *fish);
void boids_limiter_vitesse(Fish *fish, Bande *bande);
void boids_wrap_bords(Fish *fish);

/* vecteurs */
Vector vec_add(Vector a, Vector b);
Vector vec_sub(Vector a, Vector b);
Vector vec_mul(Vector a, double s);
Vector vec_div(Vector a, double s);
double vec_norm(Vector a);
double vec_dist(Vector a, Vector b);
Vector vec_normalize(Vector a);

#endif
