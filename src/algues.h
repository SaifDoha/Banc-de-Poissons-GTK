#ifndef ALGUES_H
#define ALGUES_H
#include <cairo.h>

#define ALGUE_NB_MAX      96
#define ALGUE_INIT_PAR_COUCHE 16
#define ALGUE_SEGMENTS    10
#define BULLE_NB_MAX      60

/* Pinnules précalculées pour Caulerpa (évite rand() dans le chemin de dessin) */
#define CAULERPA_SEG_PINNULES  4   /* nb de segments k avec pinnules (k=1,3,5,7) */
#define CAULERPA_NBP_MAX       6   /* nb max de pinnules par segment              */

typedef enum { ALGUE_POSIDONIE=0, ALGUE_CAULERPA, ALGUE_ZOSTERE, ALGUE_NB_TYPES } TypeAlgue;

typedef struct {
    double x, y, hauteur_max, phase, vphase, amplitude;
    double r, g, b, epaisseur;
    int nb_feuilles, plan;
    TypeAlgue type;
    /* Caulerpa : pinnules précalculées (géométrie fixe, seul l'angle force varie) */
    float  pin_base_ang[CAULERPA_SEG_PINNULES][CAULERPA_NBP_MAX]; /* angle sans force */
    float  pin_len     [CAULERPA_SEG_PINNULES][CAULERPA_NBP_MAX]; /* longueur          */
    int    pin_nbp     [CAULERPA_SEG_PINNULES];                    /* nb par segment    */
} Algue;

typedef struct {
    double x, y, vx, vy, rayon, phase, alpha;
    int actif;
} Bulle;

void algues_init(int largeur, int hauteur);
void algues_update(void);
void algues_ajouter(double x, double y, int largeur, int hauteur);
void algues_supprimer_proche(double x, double y);
void algues_dessiner_arriere(cairo_t *cr, int largeur, int hauteur);
void algues_dessiner_avant  (cairo_t *cr, int largeur, int hauteur);
void bulles_init(void);
void bulles_update(int largeur, int hauteur);
void bulles_dessiner(cairo_t *cr);
void algues_liberer(void);

#endif
