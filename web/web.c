/* La version en ligne : le même cœur que l'application, sans la fenêtre GTK.
   Ce fichier remplace main.c, actions_poisson.c et ui_*.c ; les règles restent dans src/. */
#include <emscripten.h>
#include <gtk/gtk.h>
#include <time.h>
#include "structures.h"
#include "types_poissons.h"
#include "boids.h"
#include "bandes.h"
#include "requins.h"
#include "tortue.h"
#include "algues.h"
#include "rendu_bp.h"
#include "ui_panel.h"

AppState *App = NULL;

/* ── Ce que src/ attend de GTK et du panneau ── */
static int _largeur = 1100, _hauteur = 600;
int  gtk_widget_get_allocated_width (GtkWidget *w) { (void)w; return _largeur; }
int  gtk_widget_get_allocated_height(GtkWidget *w) { (void)w; return _hauteur; }
void gtk_widget_queue_draw          (GtkWidget *w) { (void)w; }

static char _msg[128];
static int  _msg_duree = 0;
void ui_fusion_notifier(Bande *gagnante, Bande *perdante)
{
    (void)perdante;
    if (!gagnante || !gagnante->chef) return;
    snprintf(_msg, sizeof(_msg), "Fusion : chef retenu (%s), le plus proche du centre", TYPES_POISSONS[gagnante->type].nom);
    _msg_duree = 120;
}
const char *ui_fusion_get_msg(void) { return _msg_duree > 0 ? _msg : NULL; }

/* ── Démarrage : les mêmes étapes que main.c ── */
EMSCRIPTEN_KEEPALIVE void web_taille(int l, int h) { _largeur = l; _hauteur = h; }

EMSCRIPTEN_KEEPALIVE void web_peupler(int par_espece)
{
    for (int t = 0; t < NB_TYPES; t++)
        for (int i = 0; i < par_espece; i++)
            bandes_spawner_poisson(60 + rand() % (_largeur - 120), 60 + rand() % (_hauteur - 120), t);
}

EMSCRIPTEN_KEEPALIVE void web_demarrer(int l, int h, int par_espece)
{
    srand((unsigned)time(NULL));
    web_taille(l, h);
    App = calloc(1, sizeof(AppState));
    App->largeur = l; App->hauteur = h;
    App->vitesse_globale  = VITESSE_DEPART;
    App->seuil_fusion     = 80.0;
    App->predateur.chasse = 1;
    App->fond = cairo_image_surface_create_from_png("blue.png");
    especes_init();
    requins_init();
    tortue_init();
    bulles_init();
    web_peupler(par_espece);
}

/* ── Un pas de simulation : le même ordre que _timer_tick ── */
EMSCRIPTEN_KEEPALIVE void web_avancer(void)
{
    if (_msg_duree > 0) _msg_duree--;
    App->predateur.prev_x = App->predateur.position.x;
    App->predateur.prev_y = App->predateur.position.y;
    for (Bande *b = App->bandes; b; b = b->next)
        for (Fish *f = b->poissons; f; f = f->next)
            if (f->alive) boids_update_fish(f, b);
    bandes_update_all();
    /* Le poisson guidé peut avoir été mangé : on l'oublie avant que sa mémoire soit libérée. */
    if (App->poisson_controle && !App->poisson_controle->alive) App->poisson_controle = NULL;
    bandes_supprimer_morts();

    Fish *f = App->poisson_controle;
    if (App->curseur_poisson_actif && f && f->alive) {
        double dx = App->souris_x - f->position.x, dy = App->souris_y - f->position.y, d = sqrt(dx * dx + dy * dy);
        double v = d > 3.0 ? fmin(d * 0.15, 9.0) : 0.0;
        f->velocity.x = d > 3.0 ? dx / d * v : 0;
        f->velocity.y = d > 3.0 ? dy / d * v : 0;
        f->position.x += f->velocity.x;
        f->position.y += f->velocity.y;
        if (v > 0) f->last_direction = f->velocity;
    }
    tortue_update();
    requins_update();
    algues_update();
    bulles_update(App->largeur, App->hauteur);
}

EMSCRIPTEN_KEEPALIVE void web_dessiner(void) { rendu_bp_frame(NULL, NULL, NULL); }

/* ── Actions ── */
EMSCRIPTEN_KEEPALIVE void web_poisson(double x, double y, int type) { if (type >= 0 && type < NB_TYPES) bandes_spawner_poisson(x, y, type); }
EMSCRIPTEN_KEEPALIVE void web_souris(double x, double y)            { App->souris_x = x; App->souris_y = y; }
EMSCRIPTEN_KEEPALIVE void web_requin(void)
{
    requin_spawner(80 + ((double)rand() / RAND_MAX) * (_largeur - 160), 80 + ((double)rand() / RAND_MAX) * (_hauteur - 160));
}
/* Le visiteur devient le requin : il suit la souris, le doigt ou les flèches. */
EMSCRIPTEN_KEEPALIVE int web_piloter(int actif)
{
    App->curseur_requin_actif = actif;
    App->requin_controle      = NULL;
    if (!actif) return 0;
    if (!requins_liste) requin_spawner(_largeur / 2.0, _hauteur / 2.0);
    Requin *r = requins_liste;
    App->requin_controle = r;
    App->souris_x = r->position.x;
    App->souris_y = r->position.y;
    return 1;
}
EMSCRIPTEN_KEEPALIVE double web_pilote_x(void) { Requin *r = App->requin_controle; return r ? r->position.x : -1; }
EMSCRIPTEN_KEEPALIVE double web_pilote_y(void) { Requin *r = App->requin_controle; return r ? r->position.y : -1; }
EMSCRIPTEN_KEEPALIVE void web_requin_retirer(void) { App->requin_controle = NULL; requins_supprimer_dernier(); }
EMSCRIPTEN_KEEPALIVE void web_tortue(void)         { tortue_spawner(); }
EMSCRIPTEN_KEEPALIVE void web_algue(double x)      { algues_ajouter(x, _hauteur, _largeur, _hauteur); }
EMSCRIPTEN_KEEPALIVE void web_obstacle(double x, double y)
{
    Obstacle *o = malloc(sizeof *o);
    *o = (Obstacle){ .x = x - 30, .y = y - 25, .largeur = 60 + rand() % 50, .hauteur = 45 + rand() % 40, .next = App->obstacles };
    App->obstacles = o;
}
EMSCRIPTEN_KEEPALIVE void web_vider(void)
{
    App->poisson_controle = NULL;
    App->poissons_manges = 0;
    bandes_vider_tout();
    while (requins_liste) web_requin_retirer();
    while (App->obstacles) { Obstacle *o = App->obstacles; App->obstacles = o->next; free(o); }
}

/* Choisit le poisson le plus proche et le fait suivre la souris. Renvoie 1 si un poisson est guidé. */
EMSCRIPTEN_KEEPALIVE int web_guider(int actif, double x, double y)
{
    App->curseur_poisson_actif = actif;
    App->poisson_controle = NULL;
    double min = 1e12;
    for (Bande *b = App->bandes; actif && b; b = b->next)
        for (Fish *f = b->poissons; f; f = f->next) {
            double d = (f->position.x - x) * (f->position.x - x) + (f->position.y - y) * (f->position.y - y);
            if (f->alive && d < min) { min = d; App->poisson_controle = f; }
        }
    return App->poisson_controle != NULL;
}
EMSCRIPTEN_KEEPALIVE int web_guide_vivant(void) { return App->poisson_controle != NULL && App->poisson_controle->alive; }

/* 0 : bandes, 1 : poissons, 2 : requins, 3 : poissons mangés */
EMSCRIPTEN_KEEPALIVE int web_stat(int quoi)
{
    int n = 0;
    if (quoi == 3) return App->poissons_manges;
    if (quoi == 2) { for (Requin *r = requins_liste; r; r = r->next) n++; return n; }
    for (Bande *b = App->bandes; b; b = b->next) if (b->taille > 0) n += quoi ? b->taille : 1;
    return n;
}
EMSCRIPTEN_KEEPALIVE int web_nb_types(void)              { return NB_TYPES; }
EMSCRIPTEN_KEEPALIVE const char *web_nom(int t)          { return TYPES_POISSONS[t].nom; }
EMSCRIPTEN_KEEPALIVE const char *web_dossier(int t)      { return TYPES_POISSONS[t].dossier_images; }
