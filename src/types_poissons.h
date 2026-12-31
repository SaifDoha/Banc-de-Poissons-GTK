#ifndef TYPES_POISSONS_H
#define TYPES_POISSONS_H

typedef enum {
    COMP_NORMAL = 0,
    COMP_TIMIDE,
    COMP_AGRESSIF,
    COMP_MIMETISME,
    COMP_CARNIVORE
} ComportementSpecial;

typedef struct {
    char  nom[64];
    char  dossier_images[128];
    char  image_menu[160];
    double vitesse_max;
    double distance_separation;
    double zigzag_amplitude;
    double zigzag_frequence;
    int    taille_max_bande;
    char   couleur_chef[16];
    ComportementSpecial comportement;
} TypePoisson;

#define NB_TYPES_MAX 16

extern TypePoisson TYPES_POISSONS[NB_TYPES_MAX];
extern int         NB_TYPES;

int especes_ajouter(const char *nom,
                    const char *dossier,
                    double vitesse_max,
                    double distance_separation,
                    double zigzag_amplitude,
                    double zigzag_frequence,
                    int    taille_max_bande,
                    const char *couleur_chef,
                    ComportementSpecial comportement);

/* Initialise les esp�ces de base (� appeler une seule fois au d�marrage) */
void especes_init(void);
int especes_supprimer(int index);
#endif
