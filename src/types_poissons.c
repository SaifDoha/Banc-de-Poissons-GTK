#include "types_poissons.h"
#include <string.h>
#include <stdio.h>

TypePoisson TYPES_POISSONS[NB_TYPES_MAX];
int         NB_TYPES = 0;

static void copier_chaine(char *dst, size_t dst_size, const char *src)
{
    if (!dst || dst_size == 0) return;
    if (!src) src = "";
    snprintf(dst, dst_size, "%s", src);
}

static int couleur_hex_valide(const char *hex)
{
    if (!hex || hex[0] != '#' || strlen(hex) != 7) return 0;
    for (int i = 1; i < 7; i++) {
        char c = hex[i];
        if (!((c >= '0' && c <= '9') ||
              (c >= 'a' && c <= 'f') ||
              (c >= 'A' && c <= 'F')))
            return 0;
    }
    return 1;
}

void especes_init(void)
{
    NB_TYPES = 0;

    /* -- Thon -- */
    especes_ajouter("Thon",    "blue/",    3.5, 50.0, 1.0, 0.06, 20, "#0088ff", COMP_MIMETISME);
    /* -- Clown -- */
    especes_ajouter("Clown",   "orange/",  3.5, 50.0, 1.8, 0.04, 20, "#ff8800", COMP_NORMAL);
    /* -- Dore -- */
    especes_ajouter("Dore",    "black/",   3.0, 55.0, 1.2, 0.03, 20, "#ffdd00", COMP_NORMAL);
    /* -- Dauphin -- */
    especes_ajouter("Dauphin", "dophin/",  4.5, 70.0, 0.8, 0.05, 8,  "#44aacc", COMP_TIMIDE);
    especes_ajouter("Koi", "Poissons/Poissons/koi/", 5, 75.0, 0.14, 0.1, 10,  "#164251", COMP_TIMIDE);
}

int especes_ajouter(const char *nom,
                    const char *dossier,
                    double vitesse_max,
                    double distance_separation,
                    double zigzag_amplitude,
                    double zigzag_frequence,
                    int    taille_max_bande,
                    const char *couleur_chef,
                    ComportementSpecial comportement)
{
    if (NB_TYPES >= NB_TYPES_MAX) return -1;
    if (!nom || !nom[0] || !dossier || !dossier[0]) return -1;

    TypePoisson *tp = &TYPES_POISSONS[NB_TYPES];
    memset(tp, 0, sizeof(*tp));
    copier_chaine(tp->nom,            sizeof(tp->nom),            nom);
    copier_chaine(tp->dossier_images, sizeof(tp->dossier_images), dossier);

    /* image_menu = dossier + "right.png" */
    snprintf(tp->image_menu, sizeof(tp->image_menu), "%sright.png", dossier);

    tp->vitesse_max          = vitesse_max;
    tp->distance_separation  = distance_separation;
    tp->zigzag_amplitude     = zigzag_amplitude;
    tp->zigzag_frequence     = zigzag_frequence;
    tp->taille_max_bande     = taille_max_bande;
    copier_chaine(tp->couleur_chef, sizeof(tp->couleur_chef),
                  couleur_hex_valide(couleur_chef) ? couleur_chef : "#ffffff");
    tp->comportement         = comportement;

    return NB_TYPES++;
}

int especes_supprimer(int index)
{
    if (index < 0 || index >= NB_TYPES) return -1;
    for (int i = index; i < NB_TYPES - 1; i++)
        TYPES_POISSONS[i] = TYPES_POISSONS[i + 1];
    NB_TYPES--;
    return 0;
}
