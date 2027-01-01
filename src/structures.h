#ifndef STRUCTURES_H
#define STRUCTURES_H

#include <gtk/gtk.h>
#include <cairo.h>

/* Vitesse de nage au démarrage : 1.0 est trop rapide à suivre des yeux. */
#define VITESSE_DEPART 0.45

typedef struct {
    double x, y;
} Vector;

Vector vec_add      (Vector a, Vector b);
Vector vec_sub      (Vector a, Vector b);
Vector vec_mul      (Vector a, double s);
Vector vec_div      (Vector a, double s);
double vec_norm     (Vector a);
Vector vec_normalize(Vector a);
double vec_dist     (Vector a, Vector b);

typedef struct Obstacle {
    double x, y;
    double largeur, hauteur;
    struct Obstacle *next;
} Obstacle;

typedef struct Fish {
    Vector position;
    Vector velocity;
    int    type;
    int    alive;
    int    est_chef;
    int    blesse;
    double zigzag_phase;
    double peur;
    double sprint_timer;
    Vector last_direction;
    double wander_angle;
    struct Fish *next;
} Fish;

typedef struct Bande {
    Fish  *poissons;
    int    type;
    int    taille;
    Fish  *chef;

    int    laisser_passer;
    double ralentissement;
    double vitesse_propre;
    double taille_echelle;
    Vector deviation_dir;
    int    deviation_timer;

    Vector direction_groupe;
    Vector centre;

    double target_x, target_y;
    int    target_frames;

    struct Bande *next;
} Bande;

typedef struct {
    Vector position;
    double prev_x, prev_y;
    int    actif;
    int    chasse;
} Predateur;

typedef struct {
    int    largeur, hauteur;
    GtkWidget *drawing_area;

    Bande     *bandes;
    Predateur  predateur;
    Obstacle  *obstacles;

    int    pause;
    int    type_actif;
    double vitesse_globale;
    int    taille_max_bande;
    double seuil_fusion;

    guint  timer_id;
    GtkWidget *label_stats;

    cairo_surface_t *fond;

    /* ── Mode curseur poisson ── */
    int    curseur_poisson_actif;   /* 1 = attente de clic pour choisir un poisson */
    Fish  *poisson_controle;        /* poisson qui suit la souris (NULL = aucun)    */
    GtkWidget *btn_curseur_poisson; /* bouton pour le style actif/inactif           */

    /* ── Mode curseur requin ── */
    int    curseur_requin_actif;    /* 1 = attente de clic pour choisir un requin   */
    void  *requin_controle;         /* Requin* qui suit la souris (NULL = aucun)    */
    GtkWidget *btn_curseur_requin;  /* bouton pour le style actif/inactif           */

    /* Position souris courante (pour le suivi) */
    double souris_x, souris_y;

    /* Mode placement algue : le prochain clic canvas choisit la position */
    int placement_algue_actif;

    /* ── Compteur poissons mangés par les requins ── */
    int poissons_manges;

    /* ── Widgets sauvegarde / chargement ── */
    GtkWidget *label_sauvegarde;   /* feedback sauvegarde/chargement */
} AppState;

extern AppState *App;

#endif
