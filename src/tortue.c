#include "tortue.h"
#include "boids.h"
#include "structures.h"
#include <math.h>
#include <stdlib.h>

/* ── Intervalle automatique entre apparitions (en ticks) ─────── */
#define TORTUE_INTERVALLE_MIN  300   /* ~18 s  */
#define TORTUE_INTERVALLE_MAX  700   /* ~42 s  */

/* ── Cache image ─────────────────────────────────────────────── */
static cairo_surface_t *_img_tortue = NULL;
static int              _cache_pret = 0;

static Tortue _tor;

static void _charger_cache(void)
{
    if (_cache_pret) return;
    _cache_pret = 1;
    cairo_surface_t *s = cairo_image_surface_create_from_png("tortue/tortue.png");
    _img_tortue = (s && cairo_surface_status(s) == CAIRO_STATUS_SUCCESS)
                  ? s : NULL;
}

/* ── Nouveau waypoint ────────────────────────────────────────── */
static void _nouveau_waypoint(void)
{
    int W = App->largeur  > 150 ? App->largeur  - 80 : 400;
    int H = App->hauteur  > 150 ? App->hauteur  - 80 : 300;

    /* Éviter les obstacles */
    int tentatives = 0;
    do {
        _tor.target_x = 40 + rand() % W;
        _tor.target_y = 40 + rand() % H;
        tentatives++;

        int ok = 1;
        for (Obstacle *o = App->obstacles; o; o = o->next) {
            double cx = o->x + o->largeur / 2.0;
            double cy = o->y + o->hauteur / 2.0;
            double rx = o->largeur / 2.0 + 60.0;
            double ry = o->hauteur / 2.0 + 60.0;
            double dx = _tor.target_x - cx;
            double dy = _tor.target_y - cy;
            if ((dx*dx)/(rx*rx) + (dy*dy)/(ry*ry) < 1.0) { ok = 0; break; }
        }
        if (ok) break;
    } while (tentatives < 15);

    _tor.target_frames = 300 + rand() % 200;
}

/* ── Spawner ─────────────────────────────────────────────────── */
void tortue_spawner(void)
{
    if (!App || App->largeur < 100) return;

    /* Apparaît sur un bord aléatoire */
    int bord = rand() % 4;
    switch (bord) {
        case 0: _tor.x = rand() % App->largeur; _tor.y = -30; break;
        case 1: _tor.x = App->largeur + 30;     _tor.y = rand() % App->hauteur; break;
        case 2: _tor.x = rand() % App->largeur; _tor.y = App->hauteur + 30; break;
        default:_tor.x = -30;                   _tor.y = rand() % App->hauteur; break;
    }
    _tor.vx = 0.0;
    _tor.vy = 0.0;
    _tor.nageoire_phase = 0.0;
    _tor.actif = 1;
    _nouveau_waypoint();
}

/* ── Init ────────────────────────────────────────────────────── */
void tortue_init(void)
{
    _tor.actif           = 0;
    _tor.timer_apparition = TORTUE_INTERVALLE_MIN
                           + rand() % (TORTUE_INTERVALLE_MAX - TORTUE_INTERVALLE_MIN);
}

/* ── Update ──────────────────────────────────────────────────── */
void tortue_update(void)
{
    _charger_cache();

    if (!_tor.actif) {
        _tor.timer_apparition--;
        if (_tor.timer_apparition <= 0) {
            if (App->largeur > 200) tortue_spawner();
            _tor.timer_apparition = TORTUE_INTERVALLE_MIN
                + rand() % (TORTUE_INTERVALLE_MAX - TORTUE_INTERVALLE_MIN);
        }
        return;
    }

    /* ── Waypoint ────────────────────────────────────────────── */
    _tor.target_frames--;
    double dx = _tor.target_x - _tor.x;
    double dy = _tor.target_y - _tor.y;
    double d  = sqrt(dx*dx + dy*dy);

    if (_tor.target_frames <= 0 || d < 30.0)
        _nouveau_waypoint();

    /* ── Évitement obstacles ─────────────────────────────────── */
    double evit_x = 0.0, evit_y = 0.0;
    for (Obstacle *o = App->obstacles; o; o = o->next) {
        double cx = o->x + o->largeur / 2.0;
        double cy = o->y + o->hauteur / 2.0;
        double od = sqrt(((_tor.x-cx)*(_tor.x-cx)) + ((_tor.y-cy)*(_tor.y-cy)));
        double rayon = (o->largeur + o->hauteur) * 0.5 + 50.0;
        if (od < rayon && od > 0.001) {
            double force = (rayon - od) / rayon * 0.08;
            evit_x += (_tor.x - cx) / od * force;
            evit_y += (_tor.y - cy) / od * force;
        }
    }

    /* ── Steering vers waypoint ──────────────────────────────── */
    double vitesse = 0.8 + 0.3 * sin(_tor.nageoire_phase * 0.5);
    if (d > 0.001) {
        double desired_x = (dx / d) * vitesse;
        double desired_y = (dy / d) * vitesse;
        _tor.vx += (desired_x - _tor.vx) * 0.04 + evit_x;
        _tor.vy += (desired_y - _tor.vy) * 0.04 + evit_y;
    }

    /* Limiter vitesse */
    double vn = sqrt(_tor.vx*_tor.vx + _tor.vy*_tor.vy);
    if (vn > 1.1) { _tor.vx = _tor.vx/vn * 1.1; _tor.vy = _tor.vy/vn * 1.1; }
    if (vn > 0.05) _tor.angle = atan2(_tor.vy, _tor.vx);

    _tor.x += _tor.vx;
    _tor.y += _tor.vy;

    /* Animation nageoires */
    _tor.nageoire_phase += 0.08;
    if (_tor.nageoire_phase > 2.0 * M_PI)
        _tor.nageoire_phase -= 2.0 * M_PI;

    /* ── Sortie d'écran → désactiver ─────────────────────────── */
    double marge = 80.0;
    if (_tor.x < -marge || _tor.x > App->largeur  + marge ||
        _tor.y < -marge || _tor.y > App->hauteur + marge)
    {
        _tor.actif = 0;
        _tor.timer_apparition = TORTUE_INTERVALLE_MIN
            + rand() % (TORTUE_INTERVALLE_MAX - TORTUE_INTERVALLE_MIN);
    }
}

/* ── Dessin Cairo ─────────────────────────────────────────────── */
void tortue_dessiner(cairo_t *cr)
{
    if (!_tor.actif) return;
    _charger_cache();

    double tx    = _tor.x;
    double ty    = _tor.y;
    double angle = _tor.angle;
    double phase = _tor.nageoire_phase;

    cairo_save(cr);
    cairo_translate(cr, tx, ty);
    cairo_rotate(cr, angle);

    if (_img_tortue) {
        int iw = cairo_image_surface_get_width(_img_tortue);
        int ih = cairo_image_surface_get_height(_img_tortue);
        double sc = 60.0 / (double)iw;
        cairo_scale(cr, sc, sc);
        cairo_set_source_surface(cr, _img_tortue, -iw/2.0, -ih/2.0);
        cairo_paint_with_alpha(cr, 0.90);
    } else {
        /* ── Dessin Cairo de secours ────────────────────────── */
        double nag = sin(phase) * 6.0;   /* amplitude nageoires */

        /* Ombre */
        cairo_save(cr);
        cairo_translate(cr, 3, 5);
        cairo_scale(cr, 0.9, 0.55);
        cairo_arc(cr, 0, 0, 22, 0, 2*M_PI);
        cairo_set_source_rgba(cr, 0, 0, 0, 0.15);
        cairo_fill(cr);
        cairo_restore(cr);

        /* Carapace — dôme brun-vert */
        cairo_save(cr);
        cairo_scale(cr, 1.0, 0.72);
        cairo_arc(cr, 0, 0, 22, 0, 2*M_PI);
        cairo_restore(cr);
        cairo_pattern_t *cap = cairo_pattern_create_radial(-5, -8, 2, 0, 0, 26);
        cairo_pattern_add_color_stop_rgb(cap, 0.0, 0.38, 0.55, 0.22);
        cairo_pattern_add_color_stop_rgb(cap, 0.5, 0.22, 0.40, 0.12);
        cairo_pattern_add_color_stop_rgb(cap, 1.0, 0.12, 0.25, 0.06);
        cairo_set_source(cr, cap);
        cairo_fill(cr);
        cairo_pattern_destroy(cap);

        /* Hexagones carapace */
        cairo_set_source_rgba(cr, 0.08, 0.18, 0.04, 0.45);
        cairo_set_line_width(cr, 1.0);
        for (int hx = -1; hx <= 1; hx++) {
            for (int hy = -1; hy <= 1; hy++) {
                double hcx = hx * 11.0;
                double hcy = hy * 10.0;
                if (sqrt(hcx*hcx + hcy*hcy) > 18) continue;
                cairo_save(cr);
                cairo_translate(cr, hcx, hcy);
                for (int k = 0; k < 6; k++) {
                    double a = k * M_PI / 3.0;
                    if (k == 0) cairo_move_to(cr, cos(a)*5, sin(a)*5);
                    else        cairo_line_to(cr, cos(a)*5, sin(a)*5);
                }
                cairo_close_path(cr);
                cairo_stroke(cr);
                cairo_restore(cr);
            }
        }

        /* Tête */
        cairo_arc(cr, 24, 0, 9, 0, 2*M_PI);
        cairo_set_source_rgba(cr, 0.28, 0.45, 0.18, 0.95);
        cairo_fill(cr);

        /* Œil */
        cairo_arc(cr, 27, -3, 2.2, 0, 2*M_PI);
        cairo_set_source_rgba(cr, 0.05, 0.05, 0.05, 1.0);
        cairo_fill(cr);
        cairo_arc(cr, 27.8, -3.5, 0.8, 0, 2*M_PI);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.7);
        cairo_fill(cr);

        /* Nageoires — oscillent avec phase */
        /* Avant-gauche */
        cairo_save(cr);
        cairo_translate(cr, 12, 18);
        cairo_rotate(cr,  0.4 + sin(phase) * 0.3);
        cairo_save(cr); cairo_scale(cr, 1.8, 0.5);
        cairo_arc(cr, 0, 0, 11, 0, 2*M_PI);
        cairo_restore(cr);
        cairo_set_source_rgba(cr, 0.22, 0.40, 0.14, 0.88);
        cairo_fill(cr);
        cairo_restore(cr);

        /* Avant-droite */
        cairo_save(cr);
        cairo_translate(cr, 12, -18);
        cairo_rotate(cr, -0.4 - sin(phase) * 0.3);
        cairo_save(cr); cairo_scale(cr, 1.8, 0.5);
        cairo_arc(cr, 0, 0, 11, 0, 2*M_PI);
        cairo_restore(cr);
        cairo_set_source_rgba(cr, 0.22, 0.40, 0.14, 0.88);
        cairo_fill(cr);
        cairo_restore(cr);

        /* Arrière-gauche */
        cairo_save(cr);
        cairo_translate(cr, -10, 16);
        cairo_rotate(cr, 0.6 + nag * 0.04);
        cairo_save(cr); cairo_scale(cr, 1.4, 0.45);
        cairo_arc(cr, 0, 0, 9, 0, 2*M_PI);
        cairo_restore(cr);
        cairo_set_source_rgba(cr, 0.22, 0.40, 0.14, 0.78);
        cairo_fill(cr);
        cairo_restore(cr);

        /* Arrière-droite */
        cairo_save(cr);
        cairo_translate(cr, -10, -16);
        cairo_rotate(cr, -0.6 - nag * 0.04);
        cairo_save(cr); cairo_scale(cr, 1.4, 0.45);
        cairo_arc(cr, 0, 0, 9, 0, 2*M_PI);
        cairo_restore(cr);
        cairo_set_source_rgba(cr, 0.22, 0.40, 0.14, 0.78);
        cairo_fill(cr);
        cairo_restore(cr);

        /* Queue */
        cairo_move_to(cr, -22, 0);
        cairo_curve_to(cr, -30, -8,  -34, -6,  -32, 0);
        cairo_curve_to(cr, -34,  6,  -30,  8,  -22, 0);
        cairo_set_source_rgba(cr, 0.20, 0.36, 0.12, 0.85);
        cairo_fill(cr);
    }

    cairo_restore(cr);
}

/* ── Nettoyage ───────────────────────────────────────────────── */
void tortue_liberer(void)
{
    if (_img_tortue) {
        cairo_surface_destroy(_img_tortue);
        _img_tortue = NULL;
    }
    _cache_pret   = 0;
    _tor.actif    = 0;
}
