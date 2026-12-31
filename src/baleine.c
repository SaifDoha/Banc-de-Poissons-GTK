#include "baleine.h"
#include "boids.h"
#include "structures.h"
#include <math.h>
#include <stdlib.h>

/* ── Intervalle entre deux passages (en ticks à ~60ms) ───────── */
#define BALEINE_INTERVALLE_MIN  400   /*  ~24 secondes            */
#define BALEINE_INTERVALLE_MAX  900   /*  ~54 secondes            */

/* ── Cache image ─────────────────────────────────────────────── */
static cairo_surface_t *_img_baleine = NULL;
static int              _cache_pret  = 0;

static Baleine _bal;
static int     _timer_prochain = 0;   /* ticks avant prochain passage */

/* ─────────────────────────────────────────────────────────────── */
static void _charger_cache(void)
{
    if (_cache_pret) return;
    _cache_pret  = 1;
    cairo_surface_t *s = cairo_image_surface_create_from_png("baleine.png");
    _img_baleine = (s && cairo_surface_status(s) == CAIRO_STATUS_SUCCESS)
                   ? s : NULL;
}

/* ── Lancer un nouveau passage ───────────────────────────────── */
static void _lancer_passage(void)
{
    _bal.va_droite = 1;
    _bal.y         = 80.0 + (double)rand() / RAND_MAX
                     * (App->hauteur * 0.55);   /* haut/milieu écran */
    _bal.vx        = 1.4 + (double)rand() / RAND_MAX * 0.8; /* 1.4-2.2 px/tick */
    _bal.ondulation = 0.0;

    if (_bal.va_droite) {
        _bal.x  = -180.0;           /* entre par la gauche */
        _bal.vx =  _bal.vx;
    } else {
        _bal.x  = App->largeur + 180.0;  /* entre par la droite */
        _bal.vx = -_bal.vx;
    }

    for (int i = 0; i < BALEINE_NB_PILOTES; i++)
        _bal.pilote_phase[i] = ((double)rand() / RAND_MAX) * 2.0 * M_PI;

    _bal.actif = 1;
}
void baleine_arreter(void)
{
    _bal.actif = 0;
    _timer_prochain = 999999;
}
/* ── Forcer un passage immédiat (appelé par le bouton) ──────── */
void baleine_forcer_passage(void)
{
    if (App->largeur > 200)
        _lancer_passage();
    _timer_prochain = BALEINE_INTERVALLE_MIN
        + rand() % (BALEINE_INTERVALLE_MAX - BALEINE_INTERVALLE_MIN);
}

/* ── Init ────────────────────────────────────────────────────── */
void baleine_init(void)
{
    _bal.actif = 0;
    _timer_prochain = 999999;
}

/* ── Update (appelé chaque tick) ─────────────────────────────── */
void baleine_update(void)
{
    _charger_cache();

    if (!_bal.actif) return;
    /* Avancer */
    _bal.x          += _bal.vx;
    _bal.ondulation += 0.04;   /* fréquence nageoire caudale */
    if (_bal.ondulation > 2.0 * M_PI)
        _bal.ondulation -= 2.0 * M_PI;

    /* Phases pilotes */
    for (int i = 0; i < BALEINE_NB_PILOTES; i++) {
        _bal.pilote_phase[i] += 0.12;
        if (_bal.pilote_phase[i] > 2.0 * M_PI)
            _bal.pilote_phase[i] -= 2.0 * M_PI;
    }

    /* Sortie d'écran → désactiver */
    if (_bal.va_droite  && _bal.x > App->largeur  + 200.0) { _bal.actif = 0; _timer_prochain = 999999; }
if (!_bal.va_droite && _bal.x < -200.0)                { _bal.actif = 0; _timer_prochain = 999999; }
}

/* ── Dessin Cairo ─────────────────────────────────────────────── */
void baleine_dessiner(cairo_t *cr)
{
    if (!_bal.actif) return;
    _charger_cache();

    double bx = _bal.x;
    double by = _bal.y;

    /* ── Corps baleine ────────────────────────────────────────── */
    cairo_save(cr);
    cairo_translate(cr, bx, by);

    /* Retourner si elle va vers la gauche */
    if (!_bal.va_droite)
        cairo_scale(cr, -1.0, 1.0);

    if (_img_baleine) {
    int iw = cairo_image_surface_get_width(_img_baleine);
    int ih = cairo_image_surface_get_height(_img_baleine);
    double sc = 700.0 / (double)iw;
    if (!_bal.va_droite)
        cairo_scale(cr, -1.0, 1.0);
    cairo_scale(cr, sc, sc);
    cairo_set_source_surface(cr, _img_baleine, -iw / 2.0, -ih / 2.0);
    cairo_paint_with_alpha(cr, 0.92);
} else {
    double osc = sin(_bal.ondulation) * 8.0;
    if (!_bal.va_droite) {
        cairo_scale(cr, -1.0, 1.0);
    }

        /* Ombre portée */
        cairo_save(cr);
        cairo_translate(cr, 4, 6);
        cairo_scale(cr, 1.0, 0.35);
        cairo_arc(cr, 0, 0, 55, 0, 2*M_PI);
        cairo_set_source_rgba(cr, 0, 0, 0, 0.18);
        cairo_fill(cr);
        cairo_restore(cr);

        /* Corps principal — forme ovale allongée */
        cairo_save(cr);
        cairo_scale(cr, 1.85, 0.62);
        cairo_arc(cr, 0, 0, 52, 0, 2*M_PI);
        cairo_restore(cr);
        cairo_pattern_t *body = cairo_pattern_create_radial(
            -10, -15, 5,   0, 0, 65);
        cairo_pattern_add_color_stop_rgb(body, 0.0, 0.22, 0.50, 0.80);
        cairo_pattern_add_color_stop_rgb(body, 0.5, 0.10, 0.34, 0.65);
        cairo_pattern_add_color_stop_rgb(body, 1.0, 0.05, 0.18, 0.42);
        cairo_set_source(cr, body);
        cairo_fill(cr);
        cairo_pattern_destroy(body);

        /* Ventre blanc */
        cairo_save(cr);
        cairo_scale(cr, 1.4, 0.28);
        cairo_arc(cr, 5, 6, 38, 0, 2*M_PI);
        cairo_restore(cr);
        cairo_set_source_rgba(cr, 0.88, 0.92, 0.95, 0.55);
        cairo_fill(cr);

        /* Nageoire dorsale */
        cairo_move_to(cr,  5, -30);
        cairo_curve_to(cr, 18, -55,  28, -50,  22, -30);
        cairo_close_path(cr);
        cairo_set_source_rgba(cr, 0.08, 0.28, 0.55, 0.9);
        cairo_fill(cr);

        /* Nageoires pectorales */
        cairo_save(cr);
        cairo_translate(cr, 10, 15);
        cairo_rotate(cr, 0.3);
        cairo_scale(cr, 1.0, 0.45);
        cairo_arc(cr, 0, 0, 20, 0, 2*M_PI);
        cairo_restore(cr);
        cairo_set_source_rgba(cr, 0.08, 0.28, 0.55, 0.75);
        cairo_fill(cr);

        /* Nageoire caudale oscillante */
        cairo_save(cr);
        cairo_translate(cr, -60, osc);
        cairo_move_to(cr,  0,  0);
        cairo_curve_to(cr, -12, -22,  -28, -24,  -30, -10);
        cairo_curve_to(cr, -32,   0,  -28,   5,  -22,   2);
        cairo_curve_to(cr, -18,  -2,    0,   0,    0,   0);
        cairo_move_to(cr,   0,  0);
        cairo_curve_to(cr, -12,  22,  -28,  24,  -30,  10);
        cairo_curve_to(cr, -32,   0,  -28,  -5,  -22,  -2);
        cairo_curve_to(cr, -18,   2,    0,   0,    0,   0);
        cairo_set_source_rgba(cr, 0.08, 0.28, 0.55, 0.88);
        cairo_fill(cr);
        cairo_restore(cr);

        /* Œil */
        cairo_arc(cr, 38, -8, 4.5, 0, 2*M_PI);
        cairo_set_source_rgba(cr, 0.05, 0.05, 0.08, 1.0);
        cairo_fill(cr);
        cairo_arc(cr, 39.5, -9, 1.5, 0, 2*M_PI);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.7);
        cairo_fill(cr);

        /* Sourire */
        cairo_move_to(cr, 50, -2);
        cairo_curve_to(cr, 52, 3,  48, 6,  44, 4);
        cairo_set_source_rgba(cr, 0.05, 0.15, 0.35, 0.6);
        cairo_set_line_width(cr, 1.8);
        cairo_stroke(cr);
    }

    cairo_restore(cr);

    /* ── Poissons-pilotes sous la baleine ────────────────────── */
    /*   Ils nagent en V lâche, légèrement en-dessous du ventre  */
    int flip = _bal.va_droite ? 1 : -1;

    for (int i = 0; i < BALEINE_NB_PILOTES; i++) {
        /* Répartir en V : indices 0-2 côté avant, 3-5 côté arrière */
        double rang   = (double)(i % 3);
        double cote   = (i < 3) ? 1.0 : -1.0;  /* gauche/droite du V */
        double off_x  = flip * (rang * 18.0 - 18.0);
        double off_y  = BALEINE_OFFSET_Y + rang * 12.0;

        double px = bx + off_x;
        double py = by + off_y + sin(_bal.pilote_phase[i]) * 4.0;

        (void)cote;  /* pourrait servir à orienter les poissons */

        /* Petit poisson dessiné en Cairo */
        double pangle = _bal.va_droite ? 0.0 : M_PI;
        pangle += sin(_bal.pilote_phase[i]) * 0.25; /* légère ondulation */

        cairo_save(cr);
        cairo_translate(cr, px, py);
        cairo_rotate(cr, pangle);

        /* Corps */
        cairo_save(cr);
        cairo_scale(cr, 1.4, 0.55);
        cairo_arc(cr, 0, 0, 7, 0, 2*M_PI);
        cairo_restore(cr);
        cairo_set_source_rgba(cr, 0.55, 0.75, 0.95, 0.85);
        cairo_fill(cr);

        /* Rayures blanc (poisson-pilote) */
        for (int r = 0; r < 2; r++) {
            double rx = -3.0 + r * 5.0;
            cairo_rectangle(cr, rx, -4, 1.5, 8);
            cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.55);
            cairo_fill(cr);
        }

        /* Queue */
        cairo_move_to(cr, -7,  0);
        cairo_line_to(cr, -12, -4);
        cairo_line_to(cr, -12,  4);
        cairo_close_path(cr);
        cairo_set_source_rgba(cr, 0.35, 0.60, 0.88, 0.85);
        cairo_fill(cr);

        /* Œil */
        cairo_arc(cr, 4, -1.5, 1.5, 0, 2*M_PI);
        cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.9);
        cairo_fill(cr);

        cairo_restore(cr);
    }
}

/* ── Nettoyage ───────────────────────────────────────────────── */
void baleine_liberer(void)
{
    if (_img_baleine) {
        cairo_surface_destroy(_img_baleine);
        _img_baleine = NULL;
    }
    _cache_pret = 0;
    _bal.actif  = 0;
}
