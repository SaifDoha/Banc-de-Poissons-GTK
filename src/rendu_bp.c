#include "rendu_bp.h"
#include "types_poissons.h"
#include "boids.h"
#include "tortue.h"
#include "baleine.h"
#include "requins.h"
#include "ui_panel.h"
#include "algues.h"
#include <math.h>
#include <stdlib.h>
#define FISH_SCALE      1.5
#define PREDATEUR_SCALE 2.0

static const char *DIR_NOMS[8] = {
    "right", "down_right", "down", "down_left",
    "left",  "up_left",    "up",   "up_right",
};

/* ── Cache surfaces ─────────────────────────────────────────── */
static cairo_surface_t *_cache_poisson[NB_TYPES_MAX][8];
static cairo_surface_t *_cache_requin = NULL;
static int              _cache_pret   = 0;

/* ── Couleurs de secours (16 entrées pour NB_TYPES_MAX) ─────── */
static const double COULEURS[16][3] = {
    {0.10, 0.55, 1.00},  /* bleu   */
    {1.00, 0.45, 0.05},  /* orange */
    {0.95, 0.85, 0.10},  /* jaune  */
    {0.20, 0.80, 0.30},  /* vert   */
    {0.80, 0.10, 0.80},  /* violet */
    {1.00, 0.20, 0.20},  /* rouge  */
    {0.10, 0.90, 0.90},  /* cyan   */
    {0.90, 0.60, 0.10},  /* or     */
    {0.50, 0.30, 0.80},  /* mauve  */
    {0.20, 0.60, 0.40},  /* jade   */
    {0.80, 0.40, 0.20},  /* brun   */
    {0.60, 0.80, 0.10},  /* lime   */
    {0.10, 0.40, 0.70},  /* marine */
    {0.90, 0.30, 0.60},  /* rose   */
    {0.40, 0.40, 0.40},  /* gris   */
    {0.70, 0.90, 0.80},  /* menthe */
};

static cairo_surface_t *_charger(const char *chemin)
{
    cairo_surface_t *s = cairo_image_surface_create_from_png(chemin);
    return (s && cairo_surface_status(s) == CAIRO_STATUS_SUCCESS) ? s : NULL;
}

static void _init_cache(void)
{
    if(_cache_pret) return;
    _cache_pret = 1;
    for(int t = 0; t < NB_TYPES; t++){
        for(int d = 0; d < 8; d++){
            char chemin[256];
            snprintf(chemin, sizeof(chemin), "%s%s.png",
                     TYPES_POISSONS[t].dossier_images, DIR_NOMS[d]);
            _cache_poisson[t][d] = _charger(chemin);
        }
    }
    _cache_requin = _charger("shark.png");
}

static int _angle_vers_dir(double angle)
{
    angle = fmod(angle, 2.0 * M_PI);
    if(angle < 0) angle += 2.0 * M_PI;
    int d = (int)(angle / (M_PI / 4.0) + 0.5) % 8;
    return d;
}

void rendu_bp_dessiner_poisson(cairo_t *cr, Fish *fish, double echelle)
{
    if (!fish || fish->type < 0 || fish->type >= NB_TYPES)
        return;

    /* _init_cache() est appelé une seule fois dans rendu_bp_frame() */
    const TypePoisson *tp = &TYPES_POISSONS[fish->type];

    double angle = atan2(fish->velocity.y, fish->velocity.x);
    int    dir   = _angle_vers_dir(angle);
    cairo_surface_t *img = _cache_poisson[fish->type][dir];

    double vitesse = vec_norm(fish->velocity);
    double alpha   = 0.70 + (vitesse / (tp->vitesse_max * 1.2)) * 0.30;
    if(alpha > 1.0) alpha = 1.0;

    int w = img ? cairo_image_surface_get_width(img)  : 32;
    int h = img ? cairo_image_surface_get_height(img) : 24;

    double ref = 32.0;
double sw = ref / (double)w;
double sh = ref / (double)h;
double s = FISH_SCALE * echelle * fmin(sw, sh);
    cairo_save(cr);
    cairo_translate(cr, fish->position.x, fish->position.y);
    cairo_scale(cr, s, s);

    if(img){
        cairo_set_source_surface(cr, img, -w / 2.0, -h / 2.0);
        cairo_paint_with_alpha(cr, alpha);
    } else {
        int t = (fish->type >= 0 && fish->type < NB_TYPES) ? fish->type : 0;
        double r = COULEURS[t][0], g = COULEURS[t][1], b = COULEURS[t][2];
        cairo_rotate(cr, angle);
        cairo_save(cr);
        cairo_scale(cr, 1.6, 0.65);
        cairo_arc(cr, 0, 0, 9, 0, 2*M_PI);
        cairo_restore(cr);
        cairo_set_source_rgba(cr, r, g, b, alpha);
        cairo_fill(cr);
        cairo_move_to(cr, -10,  0);
        cairo_line_to(cr, -17, -6);
        cairo_line_to(cr, -17,  6);
        cairo_close_path(cr);
        cairo_set_source_rgba(cr, r*0.7, g*0.7, b*0.7, alpha);
        cairo_fill(cr);
        cairo_arc(cr, 6, -2.0, 2.0, 0, 2*M_PI);
        cairo_set_source_rgba(cr, 0.05, 0.05, 0.05, 0.9);
        cairo_fill(cr);
    }

    cairo_restore(cr);

    if(fish->est_chef){
        double rayon = (w * s) * 0.60;
        cairo_save(cr);
        cairo_arc(cr, fish->position.x, fish->position.y, rayon, 0, 2*M_PI);
        cairo_set_source_rgba(cr, 1.0, 0.9, 0.0, 0.28);
        cairo_set_line_width(cr, 2.0);
        cairo_stroke(cr);
        cairo_restore(cr);
    }
}

void rendu_bp_dessiner_bandes(cairo_t *cr)
{
    for(Bande *b = App->bandes; b; b = b->next) {
        double echelle = (b->taille_echelle > 0.0) ? b->taille_echelle : 1.0;
        for(Fish *f = b->poissons; f; f = f->next)
            if(f->alive)
                rendu_bp_dessiner_poisson(cr, f, echelle);
    }
}

void rendu_bp_dessiner_obstacles(cairo_t *cr)
{
    for(Obstacle *o = App->obstacles; o; o = o->next){
        double cx = o->x + o->largeur / 2.0;
        double cy = o->y + o->hauteur / 2.0;
        double rx = o->largeur / 2.0;
        double ry = o->hauteur / 2.0;

        /* Sécurité : éviter cairo_scale(0, ...) qui rend la matrice non inversible */
        if(rx <= 0.0 || ry <= 0.0) continue;

        cairo_save(cr);
        cairo_translate(cr, cx, cy);

        cairo_save(cr);
        cairo_translate(cr, 4, 4);
        cairo_scale(cr, rx, ry);
        cairo_arc(cr, 0, 0, 1, 0, 2*M_PI);
        cairo_set_source_rgba(cr, 0, 0, 0, 0.25);
        cairo_fill(cr);
        cairo_restore(cr);

        cairo_pattern_t *pat = cairo_pattern_create_radial(
            -rx * 0.3, -ry * 0.3, 0,
             0,          0,          rx * 1.1);
        cairo_pattern_add_color_stop_rgb(pat, 0.0, 0.72, 0.68, 0.60);
        cairo_pattern_add_color_stop_rgb(pat, 0.6, 0.48, 0.42, 0.34);
        cairo_pattern_add_color_stop_rgb(pat, 1.0, 0.28, 0.23, 0.17);

        cairo_new_path(cr);
        cairo_move_to   (cr,  rx,       ry * 0.1);
        cairo_curve_to  (cr,  rx * 0.9, -ry,      rx * 0.1, -ry * 1.1,  0,        -ry);
        cairo_curve_to  (cr, -rx * 0.8, -ry,     -rx,       -ry * 0.3, -rx,        ry * 0.2);
        cairo_curve_to  (cr, -rx * 0.9,  ry,     -rx * 0.1,  ry * 1.1,  rx * 0.3,  ry);
        cairo_curve_to  (cr,  rx * 0.8,  ry,      rx * 1.05, ry * 0.6,  rx,        ry * 0.1);
        cairo_close_path(cr);
        cairo_set_source(cr, pat);
        cairo_fill_preserve(cr);
        cairo_pattern_destroy(pat);

        cairo_set_source_rgba(cr, 0.20, 0.15, 0.10, 0.8);
        cairo_set_line_width(cr, 1.5);
        cairo_stroke(cr);

        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.18);
        cairo_set_line_width(cr, 1.8);
        cairo_move_to(cr, -rx*0.4, -ry*0.5);
        cairo_line_to(cr, -rx*0.05,-ry*0.65);
        cairo_stroke(cr);
        cairo_move_to(cr, -rx*0.5, -ry*0.2);
        cairo_line_to(cr, -rx*0.3, -ry*0.35);
        cairo_stroke(cr);

        cairo_restore(cr);
    }
}

void rendu_bp_dessiner_predateur(cairo_t *cr)
{
    if(!App->predateur.actif) return;
    _init_cache();

    double px = App->predateur.position.x;
    double py = App->predateur.position.y;

    double dx    = px - App->predateur.prev_x;
    double dy    = py - App->predateur.prev_y;
    double angle = (fabs(dx) > 0.1 || fabs(dy) > 0.1) ? atan2(dy, dx) : 0.0;

    int va_a_gauche = (fabs(angle) > M_PI / 2.0);

    cairo_save(cr);
    cairo_translate(cr, px, py);
    if(va_a_gauche)
        cairo_scale(cr, -PREDATEUR_SCALE, PREDATEUR_SCALE);
    else
        cairo_scale(cr, PREDATEUR_SCALE, PREDATEUR_SCALE);

    if(_cache_requin){
        int w = cairo_image_surface_get_width(_cache_requin);
        int h = cairo_image_surface_get_height(_cache_requin);
        cairo_set_source_surface(cr, _cache_requin, -w / 2.0, -h / 2.0);
        cairo_paint_with_alpha(cr, 0.92);
    } else {
        cairo_save(cr);
        cairo_scale(cr, 2.2, 0.75);
        cairo_arc(cr, 0, 0, 12, 0, 2*M_PI);
        cairo_restore(cr);
        cairo_set_source_rgba(cr, 0.35, 0.40, 0.50, 0.92);
        cairo_fill(cr);
        cairo_move_to(cr, -20,  0); cairo_line_to(cr, -30, -10);
        cairo_line_to(cr, -26,  0); cairo_line_to(cr, -30,  10);
        cairo_close_path(cr);
        cairo_set_source_rgba(cr, 0.25, 0.30, 0.40, 0.9);
        cairo_fill(cr);
        cairo_move_to(cr,  2, -9);
        cairo_line_to(cr,  8, -20);
        cairo_line_to(cr, 14, -9);
        cairo_close_path(cr);
        cairo_set_source_rgba(cr, 0.25, 0.30, 0.40, 0.9);
        cairo_fill(cr);
        cairo_save(cr);
        cairo_scale(cr, 1.8, 0.4);
        cairo_arc(cr, 1, 5, 9, 0, 2*M_PI);
        cairo_restore(cr);
        cairo_set_source_rgba(cr, 0.75, 0.80, 0.85, 0.5);
        cairo_fill(cr);
        cairo_arc(cr, 10, -3, 2.5, 0, 2*M_PI);
        cairo_set_source_rgba(cr, 0.05, 0.05, 0.05, 1.0);
        cairo_fill(cr);
    }
    cairo_restore(cr);

    if(App->predateur.chasse){
        cairo_save(cr);
        cairo_arc(cr, px, py, 25 * PREDATEUR_SCALE / 2.0, 0, 2*M_PI);
        cairo_set_source_rgba(cr, 1.0, 0.0, 0.0, 0.12);
        cairo_fill(cr);
        cairo_restore(cr);
    }
}

/* ── Frame principale ────────────────────────────────────────── */
gboolean rendu_bp_frame(GtkWidget *widget, cairo_t *cr, gpointer data)
{
    (void)data;

    int w = gtk_widget_get_allocated_width(widget);
    int h = gtk_widget_get_allocated_height(widget);

    /*
       CORRECTION BUG CRITIQUE :
       Si le canvas n'a pas encore été alloué (taille = 0), ou si la
       fenêtre est trop petite pour laisser de la place au canvas,
       ne PAS mettre à jour App->largeur/hauteur et ne pas dessiner.

       Sans ce garde, cairo_scale(0, ...) est appelé → matrice
       singulière → GTK log "invalid matrix (not invertible)"
       ET boids_wrap_bords() téléporte tous les poissons en (0,0)
       car (fish->x > 0 = App->largeur) est toujours vrai.
    */
    if(w <= 0 || h <= 0)
        return FALSE;

    /* Mise à jour des dimensions seulement si elles sont valides */
    int dims_changed = (App->largeur != w || App->hauteur != h);
    App->largeur = w;
    App->hauteur = h;

    /* Init algues au premier frame valide, ou si la fenêtre change de taille */
    static int _algues_init_done = 0;
    if (!_algues_init_done || dims_changed) {
        algues_init(w, h);
        _algues_init_done = 1;
    }

    _init_cache();

    /* ── Fond ────────────────────────────────────────────────── */
    if(App->fond &&
       cairo_surface_status(App->fond) == CAIRO_STATUS_SUCCESS)
    {
        int fw = cairo_image_surface_get_width(App->fond);
        int fh = cairo_image_surface_get_height(App->fond);

        /*
           Sécurité supplémentaire : vérifier aussi les dimensions
           de l'image avant de scaler (évite cairo_scale(0,0) si
           l'image est corrompue ou vide).
        */
        if(fw > 0 && fh > 0 && App->largeur > 0 && App->hauteur > 0){
            cairo_save(cr);
            cairo_scale(cr,
                (double)App->largeur / fw,
                (double)App->hauteur / fh);
            cairo_set_source_surface(cr, App->fond, 0, 0);
            cairo_paint(cr);
            cairo_restore(cr);
        }
    }
    else
    {
        /* Dégradé de secours */
        cairo_pattern_t *bg =
            cairo_pattern_create_linear(0, 0, 0, App->hauteur);
        cairo_pattern_add_color_stop_rgb(bg, 0.0, 0.03, 0.14, 0.35);
        cairo_pattern_add_color_stop_rgb(bg, 1.0, 0.01, 0.08, 0.22);
        cairo_set_source(cr, bg);
        cairo_paint(cr);
        cairo_pattern_destroy(bg);
    }

    rendu_bp_dessiner_obstacles(cr);
    algues_dessiner_arriere(cr, w, h);   /* algues arrière-plan */
    rendu_bp_dessiner_bandes(cr);
    rendu_bp_dessiner_predateur(cr);

    /* ── Indicateur poisson contrôlé par curseur ── */
    if (App->curseur_poisson_actif && App->poisson_controle && App->poisson_controle->alive) {
        Fish *f = App->poisson_controle;
        cairo_save(cr);
        cairo_set_line_width(cr, 2.5);
        cairo_set_source_rgba(cr, 1.0, 0.85, 0.0, 0.9);
        cairo_arc(cr, f->position.x, f->position.y, 20.0, 0, 2*M_PI);
        cairo_stroke(cr);
        cairo_set_source_rgba(cr, 1.0, 1.0, 0.0, 0.4);
        cairo_arc(cr, f->position.x, f->position.y, 3.5, 0, 2*M_PI);
        cairo_fill(cr);
        cairo_restore(cr);
    }

    /* ── Indicateur requin contrôlé par curseur ── */
    if (App->curseur_requin_actif && App->requin_controle) {
        Requin *r = (Requin*)App->requin_controle;
        if (r->actif) {
            cairo_save(cr);
            cairo_set_line_width(cr, 2.5);
            cairo_set_source_rgba(cr, 1.0, 0.3, 0.0, 0.9);
            cairo_arc(cr, r->position.x, r->position.y, 36.0, 0, 2*M_PI);
            cairo_stroke(cr);
            /* Petits tirets pour le distinguer */
            cairo_set_line_width(cr, 1.5);
            cairo_set_source_rgba(cr, 1.0, 0.6, 0.0, 0.5);
            cairo_arc(cr, r->position.x, r->position.y, 42.0, 0, 2*M_PI);
            cairo_stroke(cr);
            cairo_restore(cr);
        }
    }
    requins_dessiner(cr);
    tortue_dessiner(cr);
    baleine_dessiner(cr);          /* baleine + poissons-pilotes       */
    algues_dessiner_avant(cr, w, h);     /* algues premier plan */
    bulles_dessiner(cr);                 /* bulles par-dessus   */

    /* ── Message de fusion (indicateur chef retenu) ────────── */
    const char *fusion_msg = ui_fusion_get_msg();
    if (fusion_msg) {
        cairo_save(cr);
        cairo_set_font_size(cr, 14.0);
        cairo_set_source_rgba(cr, 1.0, 1.0, 0.2, 0.92);

        /* Fond semi-transparent */
        cairo_text_extents_t ext;
        cairo_text_extents(cr, fusion_msg, &ext);
        double bx = (w - ext.width)  / 2.0 - 10;
        double by = h - 50.0;
        cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.55);
        cairo_rectangle(cr, bx, by - ext.height - 4,
                        ext.width + 20, ext.height + 12);
        cairo_fill(cr);

        cairo_set_source_rgba(cr, 1.0, 1.0, 0.2, 0.95);
        cairo_move_to(cr, bx + 10, by);
        cairo_show_text(cr, fusion_msg);
        cairo_restore(cr);
    }

    return FALSE;
}

void rendu_bp_rafraichir(void)
{
    if(App && App->drawing_area &&
       GTK_IS_WIDGET(App->drawing_area))
        gtk_widget_queue_draw(App->drawing_area);
}

void rendu_bp_recharger_cache(void)
{
    /* Libérer les surfaces existantes */
    for(int t = 0; t < NB_TYPES_MAX; t++)
        for(int d = 0; d < 8; d++){
            if(_cache_poisson[t][d]){
                cairo_surface_destroy(_cache_poisson[t][d]);
                _cache_poisson[t][d] = NULL;
            }
        }
    _cache_pret = 0;   /* forcer _init_cache au prochain frame */
}
