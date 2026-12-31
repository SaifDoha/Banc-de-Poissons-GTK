#include "actions_poisson.h"
#include "ui_callbacks.h"
#include "bandes.h"
#include "boids.h"
#include "rendu_bp.h"
#include "structures.h"
#include "types_poissons.h"
#include "tortue.h"
#include "baleine.h"
#include "requins.h"
#include "algues.h"
#include "ui_panel.h"
#include "dialogbox.h"
#include <gtk/gtk.h>
#include <stdlib.h>
#include <math.h>
#include <stdio.h>
#include <string.h>


static gboolean _timer_tick(gpointer data);
static guint _timer_id = 0;

static void _poisson_pause(gpointer data)
{
    (void)data;
    if (App->pause) {
        App->pause    = 0;
        _timer_id     = g_timeout_add(16, _timer_tick, NULL);
        App->timer_id = _timer_id;
    } else {
        App->pause = 1;
        if (_timer_id) { g_source_remove(_timer_id); _timer_id = 0; }
        App->timer_id = 0;
    }
}

/* ── Vider ───────────────────────────────────────────────── */
static void _poisson_vider(gpointer data)
{
    (void)data;
    bandes_vider_tout();
    rendu_bp_rafraichir();
    stats_update();
}

/* ── Obstacle ────────────────────────────────────────────── */
static void _poisson_obstacle(gpointer data)
{
    (void)data;
    Obstacle *o = malloc(sizeof(Obstacle));
    o->x       = 100 + rand() % (App->largeur - 200);
    o->y       = 100 + rand() % (App->hauteur - 200);
    o->largeur = 50  + rand() % 70;
    o->hauteur = 40  + rand() % 60;
    o->next    = App->obstacles;
    App->obstacles = o;
    rendu_bp_rafraichir();
}

/* ── Prédateur ───────────────────────────────────────────── */
static void _poisson_predateur(gpointer data)
{
    (void)data;
    App->predateur.actif = !App->predateur.actif;
    /* Initialiser au centre si activé */
    if (App->predateur.actif) {
        App->predateur.position.x = App->largeur / 2.0;
        App->predateur.position.y = App->hauteur / 2.0;
        App->predateur.prev_x     = App->predateur.position.x;
        App->predateur.prev_y     = App->predateur.position.y;
    }
}
static void _poisson_requin_supprimer(gpointer d)
{
    (void)d;
    requins_supprimer_dernier();
    rendu_bp_rafraichir();
}

/* ── Types ───────────────────────────────────────────────── */
static void _type(int t) { if (t >= 0 && t < NB_TYPES) App->type_actif = t; }

/* Table de callbacks statiques pour chaque index possible (NB_TYPES_MAX = 16) */
static void _pt0 (gpointer d){(void)d;_type(0);}
static void _pt1 (gpointer d){(void)d;_type(1);}
static void _pt2 (gpointer d){(void)d;_type(2);}
static void _pt3 (gpointer d){(void)d;_type(3);}
static void _pt4 (gpointer d){(void)d;_type(4);}
static void _pt5 (gpointer d){(void)d;_type(5);}
static void _pt6 (gpointer d){(void)d;_type(6);}
static void _pt7 (gpointer d){(void)d;_type(7);}
static void _pt8 (gpointer d){(void)d;_type(8);}
static void _pt9 (gpointer d){(void)d;_type(9);}
static void _pt10(gpointer d){(void)d;_type(10);}
static void _pt11(gpointer d){(void)d;_type(11);}
static void _pt12(gpointer d){(void)d;_type(12);}
static void _pt13(gpointer d){(void)d;_type(13);}
static void _pt14(gpointer d){(void)d;_type(14);}
static void _pt15(gpointer d){(void)d;_type(15);}

static AppCallback _type_cbs[16] = {
    (AppCallback)_pt0,  (AppCallback)_pt1,  (AppCallback)_pt2,  (AppCallback)_pt3,
    (AppCallback)_pt4,  (AppCallback)_pt5,  (AppCallback)_pt6,  (AppCallback)_pt7,
    (AppCallback)_pt8,  (AppCallback)_pt9,  (AppCallback)_pt10, (AppCallback)_pt11,
    (AppCallback)_pt12, (AppCallback)_pt13, (AppCallback)_pt14, (AppCallback)_pt15,
};

void poisson_type_enregistrer(int idx)
{
    if (idx < 0 || idx >= 16) return;
    char nom[32];
    snprintf(nom, sizeof(nom), "poisson_type_%d", idx);
    CB_Enregistrer(nom, _type_cbs[idx]);
}

/* ── Timer ───────────────────────────────────────────────── */
static gboolean _en_cours = FALSE; /* garde anti-reentrée */
static int      _ui_throttle = 0;  /* compteur pour espacer les mises à jour UI */

static gboolean _timer_tick(gpointer data)
{
    (void)data;
    if (App->pause) return G_SOURCE_REMOVE;

    /* Si le tick précédent n'est pas terminé, on saute ce tour
       pour éviter l'accumulation et le blocage de l'interface */
    if (_en_cours) return G_SOURCE_CONTINUE;
    _en_cours = TRUE;

    /* Sauvegarder position prédateur pour calcul angle */
    App->predateur.prev_x = App->predateur.position.x;
    App->predateur.prev_y = App->predateur.position.y;

    /* Snapshot de la liste pour éviter les corruptions pendant l'itération */
    for (Bande *b = App->bandes; b; b = b->next) {
        if (!b->taille) continue;
        for (Fish *f = b->poissons; f; f = f->next)
            if (f->alive)
                boids_update_fish(f, b);
    }

    bandes_update_all();
    bandes_supprimer_morts();

    /* ── Suivi souris : poisson contrôlé ── */
    if (App->curseur_poisson_actif && App->poisson_controle && App->poisson_controle->alive) {
        Fish *f = App->poisson_controle;
        double dx   = App->souris_x - f->position.x;
        double dy   = App->souris_y - f->position.y;
        double dist2 = dx*dx + dy*dy;
        if (dist2 > 9.0) {
            double dist  = sqrt(dist2);
            double speed = dist * 0.15;
            if (speed > 9.0) speed = 9.0;
            f->velocity.x     = (dx / dist) * speed;
            f->velocity.y     = (dy / dist) * speed;
            f->position.x    += f->velocity.x;
            f->position.y    += f->velocity.y;
            f->last_direction  = f->velocity;
        } else {
            f->velocity.x = 0;
            f->velocity.y = 0;
        }
    }
    tortue_update();
    baleine_update();
    requins_update();
    algues_update();
    bulles_update(App->largeur, App->hauteur);

    /* Mettre à jour l'UI seulement 1 tick sur 3 (20fps) pour soulager GTK */
    _ui_throttle++;
    if (_ui_throttle >= 3) {
        _ui_throttle = 0;
        stats_update();
        ui_panel_rafraichir();
    }

    rendu_bp_rafraichir();

    _en_cours = FALSE;
    return G_SOURCE_CONTINUE;
}

/* ── Stats ───────────────────────────────────────────────── */
void stats_update(void)
{
    if (!App->label_stats) return;
    int nb_b = 0, nb_p = 0, nb_r = 0;
    for (Bande *b = App->bandes; b; b = b->next) {
        if (b->taille > 0) nb_b++;
        nb_p += b->taille;
    }
    for (Requin *r = requins_liste; r; r = r->next) nb_r++;
    char buf[256];
    snprintf(buf, sizeof(buf),
        "Bandes: %d  |  Poissons: %d  |  Requins: %d  |  🦈 Mangés: %d  |  %s",
        nb_b, nb_p, nb_r, App->poissons_manges, App->pause ? "PAUSE" : "EN COURS");
    gtk_label_set_text(GTK_LABEL(App->label_stats), buf);
}

/* ── Démarrer timer ──────────────────────────────────────── */
void timer_demarrer(void)
{
    if (_timer_id) { g_source_remove(_timer_id); _timer_id = 0; }
    _timer_id     = g_timeout_add(16, _timer_tick, NULL);
    App->timer_id = _timer_id;
}

/* ── Obstacle : suppression au clic ─────────────────────── */
static void _poisson_obstacle_supprimer(gpointer data)
{
    (void)data;
    double mx = App->souris_x;
    double my = App->souris_y;

    Obstacle **pp = &App->obstacles;
    while (*pp) {
        Obstacle *o = *pp;
        if (mx >= o->x && mx <= o->x + o->largeur &&
            my >= o->y && my <= o->y + o->hauteur)
        {
            *pp = o->next;
            free(o);
            rendu_bp_rafraichir();
            return; /* un seul supprimé par clic */
        }
        pp = &o->next;
    }

    if (App->obstacles) {
        Obstacle *o = App->obstacles;
        App->obstacles = o->next;
        free(o);
        rendu_bp_rafraichir();
    }
}

/* ── Obstacle : suppression de TOUS les obstacles ───────── */
static void _poisson_obstacles_vider(gpointer data)
{
    (void)data;
    Obstacle *o = App->obstacles;
    while (o) {
        Obstacle *suivant = o->next;
        free(o);
        o = suivant;
    }
    App->obstacles = NULL;
    rendu_bp_rafraichir();
}

static void _poisson_algue_ajouter(gpointer data)
{
    (void)data;
    App->placement_algue_actif = 1;
}

static void _poisson_algue_supprimer(gpointer data)
{
    (void)data;
    algues_supprimer_proche(App->souris_x, App->souris_y);
    rendu_bp_rafraichir();
}

/* ── Suppression d'espèce ─────────────────────────────────── */
static int _dialog_choisir_espece_a_supprimer(GtkWidget *parent)
{
    if (NB_TYPES <= 1) {
        Afficher_Dialog_Info(parent, "Suppression impossible",
            "Il faut garder au moins une espece.");
        return -1;
    }

    GtkWidget *dlg = gtk_dialog_new_with_buttons(
        "Supprimer une espece",
        parent ? GTK_WINDOW(parent) : NULL,
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        "Supprimer", GTK_RESPONSE_OK,
        "Annuler", GTK_RESPONSE_CANCEL,
        NULL);

    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
    gtk_container_set_border_width(GTK_CONTAINER(content), 12);

    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 12);
    gtk_container_add(GTK_CONTAINER(content), grid);

    GtkWidget *lbl = gtk_label_new("Espece a supprimer :");
    gtk_widget_set_halign(lbl, GTK_ALIGN_END);

    GtkWidget *combo = gtk_combo_box_text_new();
    for (int i = 0; i < NB_TYPES; i++)
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo), TYPES_POISSONS[i].nom);
    gtk_combo_box_set_active(GTK_COMBO_BOX(combo),
        (App->type_actif >= 0 && App->type_actif < NB_TYPES) ? App->type_actif : 0);

    GtkWidget *note = gtk_label_new("Tous les poissons de cette espece seront supprimes.");
    gtk_label_set_xalign(GTK_LABEL(note), 0.0f);

    gtk_grid_attach(GTK_GRID(grid), lbl,   0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), combo, 1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), note,  0, 1, 2, 1);

    gtk_widget_show_all(dlg);
    gint rep = gtk_dialog_run(GTK_DIALOG(dlg));
    int idx = -1;
    if (rep == GTK_RESPONSE_OK)
        idx = gtk_combo_box_get_active(GTK_COMBO_BOX(combo));
    gtk_widget_destroy(dlg);
    return idx;
}

static void _poisson_supprimer_espece(gpointer data)
{
    (void)data;
    int idx = _dialog_choisir_espece_a_supprimer(NULL);
    if (idx < 0 || idx >= NB_TYPES) return;

    /* Tuer tous les poissons de ce type */
    for (Bande *b = App->bandes; b; b = b->next)
        if (b->type == idx)
            for (Fish *f = b->poissons; f; f = f->next)
                f->alive = 0;
    bandes_supprimer_morts();
    bandes_update_all();

    for (Bande *b = App->bandes; b; b = b->next) {
        if (b->type > idx)
            b->type--;
        for (Fish *f = b->poissons; f; f = f->next)
            f->type = b->type;
    }

    if (App->type_actif == idx)
        App->type_actif = (idx > 0) ? idx - 1 : 0;
    else if (App->type_actif > idx)
        App->type_actif--;

    especes_supprimer(idx);
    if (App->type_actif >= NB_TYPES)
        App->type_actif = NB_TYPES - 1;

    rendu_bp_recharger_cache();
    ui_panel_reconstruire_menu_types();
    ui_panel_reconstruire_onglets();
    ui_panel_rafraichir();
    rendu_bp_rafraichir();
    stats_update();
}

/* ── Tortue ──────────────────────────────────────────────── */
static void _poisson_tortue(gpointer data)
{
    (void)data;
    tortue_spawner();
}

/* ── Baleine ─────────────────────────────────────────────── */
static void _poisson_baleine(gpointer data)
{
    (void)data;
    baleine_forcer_passage();
}

static void _poisson_baleine_arreter(gpointer data)
{
    (void)data;
    baleine_arreter();
}

/* ── Enregistrement ──────────────────────────────────────── */
static void _poisson_requin(gpointer data)
{
    (void)data;
    if (!App || App->largeur < 100) return;
    double marge = 80.0;
    double x = marge + ((double)rand()/RAND_MAX) * (App->largeur  - 2*marge);
    double y = marge + ((double)rand()/RAND_MAX) * (App->hauteur - 2*marge);
    requin_spawner(x, y);
}

static void _cb_sauvegarder(gpointer d);
static void _cb_charger(gpointer d);

void Actions_Poisson_Init(void)
{
    CB_Enregistrer("poisson_pause",     _poisson_pause);
    CB_Enregistrer("poisson_vider",     _poisson_vider);
    CB_Enregistrer("poisson_obstacle",  _poisson_obstacle);
    CB_Enregistrer("poisson_predateur", _poisson_predateur);
    /* Enregistrer tous les types connus au démarrage */
    for (int i = 0; i < NB_TYPES && i < 16; i++)
        poisson_type_enregistrer(i);
    CB_Enregistrer("poisson_tortue",    _poisson_tortue);
    CB_Enregistrer("poisson_baleine",   _poisson_baleine);
    CB_Enregistrer("poisson_requin",    _poisson_requin);
    CB_Enregistrer("poisson_baleine_arreter", _poisson_baleine_arreter);
    CB_Enregistrer("poisson_supprimer_espece", _poisson_supprimer_espece);
    CB_Enregistrer("poisson_requin_supprimer", _poisson_requin_supprimer);
    CB_Enregistrer("simulation_sauvegarder",   _cb_sauvegarder);
    CB_Enregistrer("simulation_charger",       _cb_charger);
    CB_Enregistrer("poisson_obstacle_supprimer", _poisson_obstacle_supprimer);
    CB_Enregistrer("obstacle_supp",    _poisson_obstacle_supprimer);
    CB_Enregistrer("obstacles_vider",  _poisson_obstacles_vider);
    CB_Enregistrer("poisson_algue_ajouter", _poisson_algue_ajouter);
    CB_Enregistrer("poisson_algue_supprimer", _poisson_algue_supprimer);
    /* Initialiser les entités spéciales */
    tortue_init();
    baleine_init();
    bulles_init();
}


/* ── Sauvegarde / Chargement simulation ──────────────────────────── */
#define SAUVEGARDE_FICHIER "simulation_save.txt"

static void _feedback_sauvegarde(const char *msg)
{
    (void)msg;
    if (App->label_sauvegarde)
        gtk_label_set_text(GTK_LABEL(App->label_sauvegarde), "");
}

static GtkWidget *_parent_dialogue(void)
{
    return (App && App->drawing_area)
        ? gtk_widget_get_toplevel(App->drawing_area)
        : NULL;
}

static int _comportement_valide(int comp)
{
    return comp >= COMP_NORMAL && comp <= COMP_CARNIVORE;
}

static int _simulation_sauvegarder_fichier(const char *chemin)
{
    FILE *fp = fopen(chemin, "w");
    if (!fp) { _feedback_sauvegarde("Erreur : impossible d'ecrire"); return 0; }

    fprintf(fp, "# Simulation boids\n");
    fprintf(fp, "poissons_manges=%d\n", App->poissons_manges);
    fprintf(fp, "nb_types=%d\n", NB_TYPES);
    for (int i = 0; i < NB_TYPES; i++) {
        TypePoisson *tp = &TYPES_POISSONS[i];
        fprintf(fp, "type\t%d\t%s\t%s\t%.6f\t%.6f\t%.6f\t%.6f\t%d\t%s\t%d\n",
                i, tp->nom, tp->dossier_images,
                tp->vitesse_max, tp->distance_separation,
                tp->zigzag_amplitude, tp->zigzag_frequence,
                tp->taille_max_bande, tp->couleur_chef,
                (int)tp->comportement);
    }

    /* ── Obstacles ── */
    int nb_o = 0;
    for (Obstacle *o = App->obstacles; o; o = o->next) nb_o++;
    fprintf(fp, "nb_obstacles=%d\n", nb_o);
    for (Obstacle *o = App->obstacles; o; o = o->next)
        fprintf(fp, "obstacle %.2f %.2f %.2f %.2f\n",
                o->x, o->y, o->largeur, o->hauteur);

    int nb_r = 0;
    for (Requin *r = requins_liste; r; r = r->next) nb_r++;
    fprintf(fp, "nb_requins=%d\n", nb_r);
    for (Requin *r = requins_liste; r; r = r->next)
        fprintf(fp, "requin %.2f %.2f\n", r->position.x, r->position.y);

    int nb_b = 0;
    for (Bande *b = App->bandes; b; b = b->next)
        if (b->taille > 0) nb_b++;
    fprintf(fp, "nb_bandes=%d\n", nb_b);

    for (Bande *b = App->bandes; b; b = b->next) {
        if (b->taille <= 0) continue;
        int nb_p = 0;
        for (Fish *f = b->poissons; f; f = f->next)
            if (f->alive) nb_p++;
        fprintf(fp, "bande type=%d nb=%d vitesse=%.3f echelle=%.3f\n",
                b->type, nb_p, b->vitesse_propre, b->taille_echelle);
        for (Fish *f = b->poissons; f; f = f->next) {
            if (!f->alive) continue;
            fprintf(fp, "  poisson %.2f %.2f %.3f %.3f\n",
                    f->position.x, f->position.y,
                    f->velocity.x, f->velocity.y);
        }
    }
    fclose(fp);
    _feedback_sauvegarde("Sauvegarde reussie");
    return 1;
}

static int _simulation_charger_fichier(const char *chemin)
{
    FILE *fp = fopen(chemin, "r");
    if (!fp) { _feedback_sauvegarde("Aucune sauvegarde trouvee"); return 0; }

    int timer_etait_actif = (_timer_id != 0 && !App->pause);
    if (_timer_id) {
        g_source_remove(_timer_id);
        _timer_id = 0;
        App->timer_id = 0;
    }

    App->curseur_poisson_actif = 0;
    App->curseur_requin_actif  = 0;
    App->poisson_controle      = NULL;
    App->requin_controle       = NULL;
    App->predateur.actif       = 0;

    bandes_vider_tout();
    requins_liberer();
    requins_liste = NULL;

    /* Vider les obstacles existants avant chargement */
    Obstacle *o_old = App->obstacles;
    while (o_old) { Obstacle *n = o_old->next; free(o_old); o_old = n; }
    App->obstacles = NULL;

    char ligne[512];
    int types_reinitialises = 0;
    while (fgets(ligne, sizeof(ligne), fp)) {
        if (ligne[0] == '#') continue;

        int iv; double dx, dy, dvx, dvy, dvit, dech;
        if (sscanf(ligne, "poissons_manges=%d", &iv) == 1) {
            App->poissons_manges = iv; continue; }
        if (sscanf(ligne, "nb_types=%d", &iv) == 1) {
            NB_TYPES = 0;
            types_reinitialises = 1;
            continue;
        }
        if (strncmp(ligne, "type\t", 5) == 0) {
            if (NB_TYPES >= NB_TYPES_MAX) continue;
            if (!types_reinitialises) {
                NB_TYPES = 0;
                types_reinitialises = 1;
            }
            int idx, tmax, comp;
            char nom[64], dossier[128], couleur[16];
            double vmax, sep, zamp, zfreq;
            if (sscanf(ligne,
                       "type\t%d\t%63[^\t]\t%127[^\t]\t%lf\t%lf\t%lf\t%lf\t%d\t%15[^\t]\t%d",
                       &idx, nom, dossier, &vmax, &sep, &zamp, &zfreq,
                       &tmax, couleur, &comp) == 10) {
                (void)idx;
                if (tmax < 1) tmax = 1;
                if (!_comportement_valide(comp)) comp = COMP_NORMAL;
                if (vmax <= 0.0) vmax = 1.0;
                if (sep  <= 0.0) sep  = 50.0;
                if (zfreq <= 0.0) zfreq = 0.06;

                int nidx = especes_ajouter(nom, dossier, vmax, sep, zamp, zfreq,
                                           tmax, couleur, (ComportementSpecial)comp);
                if (nidx >= 0) poisson_type_enregistrer(nidx);
            }
            continue;
        }
        double ox, oy, ow, oh;
        if (sscanf(ligne, "obstacle %lf %lf %lf %lf", &ox, &oy, &ow, &oh) == 4) {
            Obstacle *no = malloc(sizeof(Obstacle));
            no->x = ox; no->y = oy; no->largeur = ow; no->hauteur = oh;
            no->next = App->obstacles;
            App->obstacles = no;
            continue;
        }
        if (sscanf(ligne, "requin %lf %lf", &dx, &dy) == 2) {
            requin_spawner(dx, dy); continue; }

        int btype, bnb;
        if (sscanf(ligne, "bande type=%d nb=%d vitesse=%lf echelle=%lf",
                   &btype, &bnb, &dvit, &dech) == 4) {
            if (bnb < 0) bnb = 0;
            if (bnb > 5000) bnb = 5000;
            if (dvit <= 0.0) dvit = 1.0;
            if (dech <= 0.0) dech = 1.0;
            for (int i = 0; i < bnb; i++) {
                if (!fgets(ligne, sizeof(ligne), fp)) break;
                if (btype < 0 || btype >= NB_TYPES) continue;
                if (sscanf(ligne, " poisson %lf %lf %lf %lf",
                           &dx, &dy, &dvx, &dvy) == 4) {
                    bandes_spawner_poisson(dx, dy, btype);
                    if (App->bandes && App->bandes->poissons) {
                        App->bandes->poissons->velocity.x = dvx;
                        App->bandes->poissons->velocity.y = dvy;
                        App->bandes->vitesse_propre       = dvit;
                        App->bandes->taille_echelle       = dech;
                    }
                }
            }
            continue;
        }
    }
    fclose(fp);
    if (NB_TYPES <= 0)
        especes_init();
    if (App->type_actif < 0 || App->type_actif >= NB_TYPES)
        App->type_actif = (NB_TYPES > 0) ? 0 : -1;
    rendu_bp_recharger_cache();
    rendu_bp_rafraichir();
    ui_panel_reconstruire_onglets();
    ui_panel_sync_types();
    stats_update();
    _feedback_sauvegarde("Simulation chargee");
    if (timer_etait_actif)
        timer_demarrer();
    return 1;
}

void simulation_sauvegarder(void)
{
    _simulation_sauvegarder_fichier(SAUVEGARDE_FICHIER);
}

void simulation_charger(void)
{
    _simulation_charger_fichier(SAUVEGARDE_FICHIER);
}

void simulation_sauvegarder_dialogue(gpointer d)
{
    (void)d;
    GtkWidget *parent = _parent_dialogue();
    GtkWidget *dlg = gtk_file_chooser_dialog_new(
        "Sauvegarder la simulation",
        GTK_IS_WINDOW(parent) ? GTK_WINDOW(parent) : NULL,
        GTK_FILE_CHOOSER_ACTION_SAVE,
        "Annuler", GTK_RESPONSE_CANCEL,
        "Sauvegarder", GTK_RESPONSE_ACCEPT,
        NULL);
    gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(dlg), TRUE);
    gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(dlg), "simulation_save.txt");

    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        char *chemin = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        if (chemin) {
            if (_simulation_sauvegarder_fichier(chemin)) {
                char msg[512];
                snprintf(msg, sizeof(msg), "Simulation sauvegardee dans :\n%s", chemin);
                Afficher_Dialog_Info(parent, "Sauvegarde reussie", msg);
            } else {
                Afficher_Dialog_Erreur(parent, "Impossible d'ecrire le fichier choisi.");
            }
            g_free(chemin);
        }
    }
    gtk_widget_destroy(dlg);
}

void simulation_charger_dialogue(gpointer d)
{
    (void)d;
    GtkWidget *parent = _parent_dialogue();
    GtkWidget *dlg = gtk_file_chooser_dialog_new(
        "Charger une simulation",
        GTK_IS_WINDOW(parent) ? GTK_WINDOW(parent) : NULL,
        GTK_FILE_CHOOSER_ACTION_OPEN,
        "Annuler", GTK_RESPONSE_CANCEL,
        "Charger", GTK_RESPONSE_ACCEPT,
        NULL);

    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        char *chemin = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        if (chemin) {
            if (_simulation_charger_fichier(chemin)) {
                char msg[512];
                snprintf(msg, sizeof(msg), "Simulation chargee depuis :\n%s", chemin);
                Afficher_Dialog_Info(parent, "Chargement reussi", msg);
            } else {
                Afficher_Dialog_Erreur(parent, "Impossible de lire le fichier choisi.");
            }
            g_free(chemin);
        }
    }
    gtk_widget_destroy(dlg);
}

static void _cb_sauvegarder(gpointer d) { simulation_sauvegarder_dialogue(d); }
static void _cb_charger    (gpointer d) { simulation_charger_dialogue(d);     }
