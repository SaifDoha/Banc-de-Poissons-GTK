#include "requins.h"
#include "bandes.h"
#include "boids.h"
#include "types_poissons.h"
#include "structures.h"
#include <math.h>
#include <stdlib.h>

/* ── Paramètres ────────────────────────────────────────────── */
/* La vitesse des requins suit le réglage général, comme celle des poissons. */
#define REQUIN_VITESSE_CROISIERE  (2.2 * App->vitesse_globale)
#define REQUIN_VITESSE_CHASSE     (4.8 * App->vitesse_globale)
#define REQUIN_VITESSE_PILOTE     (13.0 * App->vitesse_globale) /* requin guidé par la souris */
#define REQUIN_PORTEE_PILOTE      32.0  /* il attrape dans tout son cercle orange */
#define REQUIN_PORTEE_DETECTION 260.0
#define REQUIN_PORTEE_KILL       28.0
#define REQUIN_ENERGIE_MAX        1.0
#define REQUIN_ENERGIE_DEPENSE    0.0015  /* par tick en chasse */
#define REQUIN_ENERGIE_REPOS      0.0008  /* récupération        */
#define REQUIN_AMORT              0.92
#define WANDER_DELTA              0.18

/* ── Sprites directionnels ───────────────────────────────────── */
static const char *REQUIN_DIR_NOMS[8] = {
    "right", "down_right", "down", "down_left",
    "left",  "up_left",    "up",   "up_right",
};
static cairo_surface_t *_sprite_requin[8];
static int              _sprites_prets = 0;

static void _charger_sprites_requin(void)
{
    if (_sprites_prets) return;
    _sprites_prets = 1;
    for (int d = 0; d < 8; d++) {
        char chemin[256];
        snprintf(chemin, sizeof(chemin), "requin2/%s.png", REQUIN_DIR_NOMS[d]);
        cairo_surface_t *s = cairo_image_surface_create_from_png(chemin);
        _sprite_requin[d] = (s && cairo_surface_status(s) == CAIRO_STATUS_SUCCESS) ? s : NULL;
    }
}

static int _angle_vers_dir_requin(double angle)
{
    angle = fmod(angle, 2.0 * M_PI);
    if (angle < 0) angle += 2.0 * M_PI;
    return (int)(angle / (M_PI / 4.0) + 0.5) % 8;
}

/* ── Sang ────────────────────────────────────────────────────── */
ParticuleSang sang_particules[SANG_MAX];

void sang_spawner(double x, double y)
{
    int nb = 18 + rand() % 14;
    int spawned = 0;
    for (int i = 0; i < SANG_MAX && spawned < nb; i++) {
        if (!sang_particules[i].actif) {
            double angle = ((double)rand() / RAND_MAX) * 2.0 * M_PI;
            double speed = 0.5 + ((double)rand() / RAND_MAX) * 3.5;
            sang_particules[i].x      = x + (rand() % 14 - 7);
            sang_particules[i].y      = y + (rand() % 14 - 7);
            sang_particules[i].vx     = cos(angle) * speed;
            sang_particules[i].vy     = sin(angle) * speed - 0.3; /* légère montée */
            sang_particules[i].life   = 0.85 + ((double)rand() / RAND_MAX) * 0.15;
            sang_particules[i].taille = 2.5 + ((double)rand() / RAND_MAX) * 5.5;
            sang_particules[i].actif  = 1;
            spawned++;
        }
    }
}

void sang_update(void)
{
    for (int i = 0; i < SANG_MAX; i++) {
        if (!sang_particules[i].actif) continue;
        sang_particules[i].x    += sang_particules[i].vx;
        sang_particules[i].y    += sang_particules[i].vy;
        sang_particules[i].vx   *= 0.91;  /* friction eau */
        sang_particules[i].vy   *= 0.91;
        sang_particules[i].life -= 0.028; /* vitesse de disparition */
        if (sang_particules[i].life <= 0.0)
            sang_particules[i].actif = 0;
    }
}

void sang_dessiner(cairo_t *cr)
{
    for (int i = 0; i < SANG_MAX; i++) {
        if (!sang_particules[i].actif) continue;
        double l = sang_particules[i].life;
        double t = sang_particules[i].taille * l;
        if (t < 0.5) continue;
        cairo_save(cr);
        /* Rouge sang avec alpha proportionnel à la vie */
        cairo_set_source_rgba(cr, 0.75, 0.02, 0.02, l * 0.88);
        cairo_arc(cr, sang_particules[i].x, sang_particules[i].y, t, 0, 2 * M_PI);
        cairo_fill(cr);
        /* Petit reflet plus brillant */
        cairo_set_source_rgba(cr, 0.95, 0.15, 0.15, l * 0.4);
        cairo_arc(cr, sang_particules[i].x - t * 0.2, sang_particules[i].y - t * 0.2, t * 0.4, 0, 2 * M_PI);
        cairo_fill(cr);
        cairo_restore(cr);
    }
}

Requin *requins_liste = NULL;

/* ── Init ───────────────────────────────────────────────────── */
void requins_init(void)
{
    requins_liste = NULL;
    for (int i = 0; i < SANG_MAX; i++) sang_particules[i].actif = 0;
}

/* ── Spawner un requin ──────────────────────────────────────── */
Requin *requin_spawner(double x, double y)
{
    /* Compter les requins actifs */
    int n = 0;
    for (Requin *r = requins_liste; r; r = r->next) n++;
    if (n >= REQUINS_MAX) return NULL;

    Requin *r = calloc(1, sizeof(Requin));
    r->position.x  = x;
    r->position.y  = y;
    r->wander_angle = ((double)rand() / RAND_MAX) * 2.0 * M_PI;
    r->velocity.x  = cos(r->wander_angle) * REQUIN_VITESSE_CROISIERE;
    r->velocity.y  = sin(r->wander_angle) * REQUIN_VITESSE_CROISIERE;
    r->actif       = 1;
    r->energie     = REQUIN_ENERGIE_MAX;
    r->prev_x      = x;
    r->prev_y      = y;
    r->anim_phase  = ((double)rand() / RAND_MAX) * 2.0 * M_PI;
    r->next        = requins_liste;
    requins_liste  = r;
    return r;
}

/* ── Trouver la proie la plus proche ───────────────────────── */
static Fish *_trouver_proie(Requin *r)
{
    Fish   *cible    = NULL;
    double  dist_min = REQUIN_PORTEE_DETECTION * REQUIN_PORTEE_DETECTION;

    for (Bande *b = App->bandes; b; b = b->next) {
        for (Fish *f = b->poissons; f; f = f->next) {
            if (!f->alive) continue;
            double dx = f->position.x - r->position.x;
            double dy = f->position.y - r->position.y;
            double d2 = dx*dx + dy*dy;
            if (d2 < dist_min) {
                dist_min = d2;
                cible    = f;
            }
        }
    }
    return cible;
}

/* ── Mise à jour d'un requin ────────────────────────────────── */
static void _update_requin(Requin *r)
{
    if (!r->actif) return;

    /* ── Mode curseur : le requin suit la souris directement ── */
    if (App->curseur_requin_actif && (Requin*)App->requin_controle == r) {
        r->prev_x = r->position.x;
        r->prev_y = r->position.y;
        double dx    = App->souris_x - r->position.x;
        double dy    = App->souris_y - r->position.y;
        double dist2 = dx*dx + dy*dy;
        if (dist2 > 16.0) {
            double dist  = sqrt(dist2);
            double speed = dist * 0.18;
            if (speed > REQUIN_VITESSE_PILOTE) speed = REQUIN_VITESSE_PILOTE;
            r->velocity.x  = (dx / dist) * speed;
            r->velocity.y  = (dy / dist) * speed;
            r->position.x += r->velocity.x;
            r->position.y += r->velocity.y;
            r->wander_angle = atan2(dy, dx);
        } else {
            r->velocity.x = 0;
            r->velocity.y = 0;
        }
        /* Garder la détection de kill même en mode curseur */
        for (Bande *b = App->bandes; b; b = b->next) {
            for (Fish *f = b->poissons; f; f = f->next) {
                if (!f->alive) continue;
                double fdx = f->position.x - r->position.x;
                double fdy = f->position.y - r->position.y;
                if (fdx*fdx + fdy*fdy < REQUIN_PORTEE_PILOTE * REQUIN_PORTEE_PILOTE) {
                    sang_spawner(f->position.x, f->position.y);
                    f->alive = 0;
                    App->poissons_manges++;
                }
            }
        }
        r->anim_phase += 0.12;
        r->chasse = 1;
        return;
    }

    r->prev_x = r->position.x;
    r->prev_y = r->position.y;

    Vector steering = {0, 0};
    double vmax;

    Fish *proie = (r->energie > 0.15) ? _trouver_proie(r) : NULL;

    if (proie) {
        /* ── Mode chasse ─────────────────────────────────────── */
        r->chasse = 1;
        vmax      = REQUIN_VITESSE_CHASSE;
        r->energie -= REQUIN_ENERGIE_DEPENSE;
        if (r->energie < 0.0) r->energie = 0.0;

        Vector vers_proie = {
            proie->position.x - r->position.x,
            proie->position.y - r->position.y
        };
        double dist = sqrt(vers_proie.x*vers_proie.x + vers_proie.y*vers_proie.y);

        /* Prediction de position (pursue) */
        double look_ahead = dist / REQUIN_VITESSE_CHASSE;
        if (look_ahead > 20.0) look_ahead = 20.0;
        Vector target = {
            proie->position.x + proie->velocity.x * look_ahead,
            proie->position.y + proie->velocity.y * look_ahead
        };
        Vector dir = { target.x - r->position.x, target.y - r->position.y };
        double dn  = sqrt(dir.x*dir.x + dir.y*dir.y);
        if (dn > 0.001) {
            steering.x = (dir.x / dn) * 0.45;
            steering.y = (dir.y / dn) * 0.45;
        }

        /* Kill */
        if (dist < REQUIN_PORTEE_KILL) {
            sang_spawner(proie->position.x, proie->position.y);
            proie->alive  = 0;
            App->poissons_manges++;
            r->energie   += 0.35;
            if (r->energie > REQUIN_ENERGIE_MAX) r->energie = REQUIN_ENERGIE_MAX;
        }
    } else {
        /* ── Mode vagabondage ────────────────────────────────── */
        r->chasse  = 0;
        vmax       = REQUIN_VITESSE_CROISIERE;
        r->energie += REQUIN_ENERGIE_REPOS;
        if (r->energie > REQUIN_ENERGIE_MAX) r->energie = REQUIN_ENERGIE_MAX;

        /* Wander : dérive douce */
        r->wander_angle += ((double)rand() / RAND_MAX - 0.5) * WANDER_DELTA * 2.0;
        double wn = vec_norm(r->velocity);
        Vector ahead;
        if (wn > 0.001) {
            ahead.x = r->velocity.x / wn;
            ahead.y = r->velocity.y / wn;
        } else {
            ahead.x = cos(r->wander_angle);
            ahead.y = sin(r->wander_angle);
        }
        Vector circ = {
            ahead.x + cos(r->wander_angle) * 0.8,
            ahead.y + sin(r->wander_angle) * 0.8
        };
        double cn = sqrt(circ.x*circ.x + circ.y*circ.y);
        if (cn > 0.001) {
            steering.x = circ.x / cn * 0.12;
            steering.y = circ.y / cn * 0.12;
        }
    }

    /* Éviter les bords */
    double marge = 80.0;
    if (r->position.x < marge)
        steering.x += (marge - r->position.x) / marge * 0.5;
    if (r->position.x > App->largeur - marge)
        steering.x -= (r->position.x - (App->largeur - marge)) / marge * 0.5;
    if (r->position.y < marge)
        steering.y += (marge - r->position.y) / marge * 0.5;
    if (r->position.y > App->hauteur - marge)
        steering.y -= (r->position.y - (App->hauteur - marge)) / marge * 0.5;

    r->velocity.x = r->velocity.x * REQUIN_AMORT + steering.x;
    r->velocity.y = r->velocity.y * REQUIN_AMORT + steering.y;

    /* Limiter vitesse */
    double speed = sqrt(r->velocity.x*r->velocity.x + r->velocity.y*r->velocity.y);
    if (speed > vmax) {
        r->velocity.x = r->velocity.x / speed * vmax;
        r->velocity.y = r->velocity.y / speed * vmax;
    }
    /* Vitesse minimale */
    double vmin = REQUIN_VITESSE_CROISIERE * 0.4;
    if (speed < vmin && speed > 0.001) {
        r->velocity.x = r->velocity.x / speed * vmin;
        r->velocity.y = r->velocity.y / speed * vmin;
    }

    /* Propager la peur dans les bandes proches */
    for (Bande *b = App->bandes; b; b = b->next) {
        double dx = b->centre.x - r->position.x;
        double dy = b->centre.y - r->position.y;
        double d2 = dx*dx + dy*dy;
        if (d2 < REQUIN_PORTEE_DETECTION * REQUIN_PORTEE_DETECTION * 1.5) {
            for (Fish *f = b->poissons; f; f = f->next) {
                if (!f->alive) continue;
                double fdx = f->position.x - r->position.x;
                double fdy = f->position.y - r->position.y;
                double fd2 = fdx*fdx + fdy*fdy;
                if (fd2 < REQUIN_PORTEE_DETECTION * REQUIN_PORTEE_DETECTION) {
                    double fd   = sqrt(fd2);
                    double peur = 1.0 - fd / REQUIN_PORTEE_DETECTION;
                    if (peur > f->peur) f->peur = peur;
                    if (f->sprint_timer <= 0.0) f->sprint_timer = 80.0;

                    /* Fuite boids directe */
                    double n = vec_norm(f->velocity);
                    Vector fuite = { fdx / (fd + 0.001), fdy / (fd + 0.001) };
                    double accel = 2.5 + f->peur * 4.0;
                    f->velocity.x += fuite.x * accel * 0.05;
                    f->velocity.y += fuite.y * accel * 0.05;
                    (void)n;
                }
            }
        }
    }

    r->position.x += r->velocity.x;
    r->position.y += r->velocity.y;

    /* Wrap bords */
    if (r->position.x < -50)  r->position.x = App->largeur + 40;
    if (r->position.x > App->largeur + 50) r->position.x = -40;
    if (r->position.y < -50)  r->position.y = App->hauteur + 40;
    if (r->position.y > App->hauteur + 50) r->position.y = -40;
}

/* ── Update tous ────────────────────────────────────────────── */
void requins_update(void)
{
    sang_update();
    for (Requin *r = requins_liste; r; r = r->next)
        _update_requin(r);
}

/* ── Supprimer requins inactifs ─────────────────────────────── */
void requin_supprimer_mort(void)
{
    /* Pas de mort de requin ici, mais la fonction est prête */
}
void requins_supprimer_dernier(void)
{
    if (requins_liste == NULL) return;
    Requin *r = requins_liste;
    requins_liste = r->next;
    free(r);
}
/* ── Dessiner un requin ─────────────────────────────────────── */
/* ── Dessiner un requin (sprite directionnel) ─────────────────── */
static void _dessiner_requin(cairo_t *cr, Requin *r)
{
    if (!r->actif) return;
    _charger_sprites_requin();

    double dx    = r->position.x - r->prev_x;
    double dy    = r->position.y - r->prev_y;
    double angle = (fabs(dx) > 0.05 || fabs(dy) > 0.05)
                   ? atan2(dy, dx) : r->wander_angle;

    double speed = sqrt(r->velocity.x*r->velocity.x + r->velocity.y*r->velocity.y);

    /* ── Animer la phase ──────────────────────────────────────── */
    double anim_speed = 0.08 + speed * 0.05;
    if (r->chasse) anim_speed *= 1.5;
    r->anim_phase += anim_speed;
    if (r->anim_phase > 2.0 * M_PI) r->anim_phase -= 2.0 * M_PI;

    /* ── Halo rouge (mode chasse) ─────────────────────────────── */
    if (r->chasse) {
        double pulse = 0.04 + fabs(sin(r->anim_phase * 0.4)) * 0.08;
        cairo_save(cr);
        cairo_arc(cr, r->position.x, r->position.y, 62.0, 0, 2 * M_PI);
        cairo_set_source_rgba(cr, 0.85, 0.03, 0.03, pulse);
        cairo_fill(cr);
        cairo_restore(cr);
    }

    /* ── Sillage de bulles ────────────────────────────────────── */
    double vmax_display = r->chasse ? REQUIN_VITESSE_CHASSE : REQUIN_VITESSE_CROISIERE;
    double intensity = speed / vmax_display;
    if (speed > 0.8 && (int)(r->anim_phase * 4.0) % 3 == 0) {
        double bx = r->position.x - cos(angle) * 32.0 + (rand() % 10 - 5);
        double by = r->position.y - sin(angle) * 32.0 + (rand() % 10 - 5);
        cairo_save(cr);
        cairo_arc(cr, bx, by, 1.2 + (rand() % 4) * 0.7, 0, 2 * M_PI);
        cairo_set_source_rgba(cr, 0.85, 0.93, 1.0, 0.20 + intensity * 0.15);
        cairo_fill(cr);
        cairo_restore(cr);
    }

    /* ── Sprite directionnel ──────────────────────────────────── */
    int dir = _angle_vers_dir_requin(angle);
    cairo_surface_t *img = _sprite_requin[dir];

    if (img) {
        int sw = cairo_image_surface_get_width(img);
        int sh = cairo_image_surface_get_height(img);
        double scale = 1.4;   /* taille finale dans l'aquarium */

        cairo_save(cr);
        cairo_translate(cr, r->position.x, r->position.y);
        cairo_scale(cr, scale, scale);
        cairo_set_source_surface(cr, img, -sw / 2.0, -sh / 2.0);
        double alpha = r->chasse ? 1.0 : 0.92;
        cairo_paint_with_alpha(cr, alpha);
        cairo_restore(cr);
    } else {
        /* Fallback : ellipse grise si sprite absent */
        cairo_save(cr);
        cairo_translate(cr, r->position.x, r->position.y);
        cairo_rotate(cr, angle);
        cairo_scale(cr, 2.2, 0.7);
        cairo_arc(cr, 0, 0, 16.0, 0, 2 * M_PI);
        cairo_set_source_rgba(cr, 0.35, 0.42, 0.50, 0.85);
        cairo_fill(cr);
        cairo_restore(cr);
    }

    /* ── Barre d'énergie ──────────────────────────────────────── */
    double bw = 48.0;
    double bh = 5.0;
    double bx = r->position.x - bw / 2.0;
    double by = r->position.y - 55.0;

    cairo_save(cr);
    cairo_set_source_rgba(cr, 0.05, 0.05, 0.12, 0.60);
    cairo_rectangle(cr, bx, by, bw, bh);
    cairo_fill(cr);

    double e = r->energie;
    double red, green;
    if (e > 0.5) { red = 2.0 * (1.0 - e); green = 1.0; }
    else          { red = 1.0; green = 2.0 * e; }

    cairo_pattern_t *ep = cairo_pattern_create_linear(bx, by, bx + bw * e, by);
    cairo_pattern_add_color_stop_rgba(ep, 0.0, red * 0.8, green, 0.1, 0.95);
    cairo_pattern_add_color_stop_rgba(ep, 1.0, red, green * 0.8, 0.05, 0.95);
    cairo_set_source(cr, ep);
    cairo_rectangle(cr, bx, by, bw * e, bh);
    cairo_fill(cr);
    cairo_pattern_destroy(ep);

    cairo_rectangle(cr, bx, by, bw, bh);
    cairo_set_source_rgba(cr, 0.55, 0.60, 0.72, 0.45);
    cairo_set_line_width(cr, 0.8);
    cairo_stroke(cr);
    cairo_restore(cr);
}
/* ── Dessiner tous ──────────────────────────────────────────── */
void requins_dessiner(cairo_t *cr)
{
    sang_dessiner(cr);
    for (Requin *r = requins_liste; r; r = r->next)
        _dessiner_requin(cr, r);
}

/* ── Libérer ────────────────────────────────────────────────── */
void requins_liberer(void)
{
    Requin *r = requins_liste;
    while (r) {
        Requin *n = r->next;
        free(r);
        r = n;
    }
    requins_liste = NULL;
}
