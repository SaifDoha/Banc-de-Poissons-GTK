#include "algues.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

static Algue  _algues[ALGUE_NB_MAX];
static int    _nb      = 0;
static double _courant = 0.0;
static Bulle  _bulles[BULLE_NB_MAX];
static double _spawn_t = 0.0;

static void _preparer_caulerpa(Algue *a)
{
    if (a->type != ALGUE_CAULERPA) return;
    int nb = ALGUE_SEGMENTS;
    int si = 0;
    memset(a->pin_nbp, 0, sizeof(a->pin_nbp));
    for (int k = 1; k < nb-1 && si < CAULERPA_SEG_PINNULES; k += 2, si++) {
        double t  = (double)k / (double)(nb-2);
        int    nbp = 3 + (int)(t * 3);
        if (nbp > CAULERPA_NBP_MAX) nbp = CAULERPA_NBP_MAX;
        a->pin_nbp[si] = nbp;
        for (int p = 0; p < nbp; p++) {
            double side = (p % 2 == 0) ? 1.0 : -1.0;
            a->pin_len[si][p]      = (float)((7.0 + (double)(rand() % 7)) * (0.4 + t * 0.8));
            a->pin_base_ang[si][p] = (float)(M_PI / 2.0 + side * (0.4 + (double)(rand() % 4) * 0.15));
        }
    }
}

static void _initialiser_algue(Algue *a, double x, double y, int largeur, int hauteur, int plan, TypeAlgue type)
{
    double v = (double)rand() / RAND_MAX;
    memset(a, 0, sizeof(*a));
    a->x = x;
    a->y = y;
    if (a->x < 2)           a->x = 2;
    if (a->x > largeur - 2) a->x = largeur - 2;
    if (a->y < 20)          a->y = 20;
    if (a->y > hauteur)     a->y = hauteur;

    a->plan = plan;
    a->type = type;

    double hbase;
    switch (a->type) {
    case ALGUE_POSIDONIE: hbase = hauteur * 0.20; break;
    case ALGUE_CAULERPA:  hbase = hauteur * 0.16; break;
    default:              hbase = hauteur * 0.20; break;
    }
    a->hauteur_max = hbase * (0.75 + v * 0.50);
    if (plan == 1) a->hauteur_max *= 1.30;

    a->phase     = v * 2.0 * M_PI;
    a->vphase    = 0.010 + v * 0.016;
    a->amplitude = (a->type == ALGUE_ZOSTERE)   ? 7  + v*10
                 : (a->type == ALGUE_POSIDONIE) ? 10 + v*14
                 :  5  + v*8;
    a->nb_feuilles = 3 + rand() % 6;
    a->epaisseur = (a->type == ALGUE_ZOSTERE)   ? 1.3 + v*2.0
                 : (a->type == ALGUE_POSIDONIE) ? 2.8 + v*2.2
                 :                                1.8 + v*2.8;
    if (plan == 1) a->epaisseur *= 1.6;

    switch (a->type) {
    case ALGUE_POSIDONIE:
        a->r = 0.07 + v*0.05; a->g = 0.50 + v*0.12; a->b = 0.10 + v*0.06;
        break;
    case ALGUE_CAULERPA:
        a->r = 0.04 + v*0.04; a->g = 0.55 + v*0.10; a->b = 0.22 + v*0.08;
        break;
    default:
        a->r = 0.12 + v*0.05; a->g = 0.53 + v*0.10; a->b = 0.08 + v*0.04;
        break;
    }
    if (plan == 1) { a->r *= 0.78; a->g *= 0.92; a->b *= 0.78; }
    _preparer_caulerpa(a);
}

void algues_init(int largeur, int hauteur)
{
    _nb = 0;
    _courant = 0.0;
    srand(1234);

    /*
        couche 0 = arriÃ¨re-plan (algues fines, plus claires)
        couche 1 = premier plan (algues larges, plus sombres)    */

    int par_couche = ALGUE_INIT_PAR_COUCHE;     /* 16 arriÃ¨re + 16 avant */
    double pas     = (double)(largeur - 8) / (double)(par_couche - 1);
    for (int plan = 0; plan <= 1; plan++) {
        for (int i = 0; i < par_couche && _nb < ALGUE_NB_MAX; i++) {
            Algue *a = &_algues[_nb++];
            double v = (double)rand() / RAND_MAX;
            a->x = 4.0 + i * pas + (v - 0.5) * pas * 0.5;
            a->y = hauteur;
            if (a->x < 2)           a->x = 2;
            if (a->x > largeur - 2) a->x = largeur - 2;

            a->plan = plan;
            a->type = (TypeAlgue)((i + plan) % ALGUE_NB_TYPES);

            double hbase;
            switch (a->type) {
            case ALGUE_POSIDONIE: hbase = hauteur * 0.20; break;
            case ALGUE_CAULERPA:  hbase = hauteur * 0.16; break;
            default:              hbase = hauteur * 0.20; break;
            }
            a->hauteur_max = hbase * (0.75 + v * 0.50);
            if (plan == 1) a->hauteur_max *= 1.30;

            a->phase     = v * 2.0 * M_PI;
            a->vphase    = 0.010 + v * 0.016;
            a->amplitude = (a->type == ALGUE_ZOSTERE)   ? 7  + v*10
                         : (a->type == ALGUE_POSIDONIE)  ? 10 + v*14
                         :  5  + v*8;

            a->nb_feuilles = 3 + rand() % 6;

            /* Ã‰paisseur */
            a->epaisseur = (a->type == ALGUE_ZOSTERE)   ? 1.3 + v*2.0
                         : (a->type == ALGUE_POSIDONIE)  ? 2.8 + v*2.2
                         :                                  1.8 + v*2.8;
            if (plan == 1) a->epaisseur *= 1.6;

            /* Couleur rÃ©aliste par type */
            switch (a->type) {
            case ALGUE_POSIDONIE:
                a->r = 0.07 + v*0.05; a->g = 0.50 + v*0.12; a->b = 0.10 + v*0.06;
                break;
            case ALGUE_CAULERPA:
                a->r = 0.04 + v*0.04; a->g = 0.55 + v*0.10; a->b = 0.22 + v*0.08;
                break;
            default: /* zostere */
                a->r = 0.12 + v*0.05; a->g = 0.53 + v*0.10; a->b = 0.08 + v*0.04;
                break;
            }
            /* Premier plan lÃ©gÃ¨rement plus sombre â†’ effet de profondeur */
            if (plan == 1) { a->r *= 0.78; a->g *= 0.92; a->b *= 0.78; }

            /* PrÃ©calcul des pinnules Caulerpa (Ã©vite rand() dans le chemin de dessin) */
            _preparer_caulerpa(a);
        }
    }
}

void algues_update(void)
{
    _courant += 0.006;
    if (_courant > 2.0*M_PI) _courant -= 2.0*M_PI;
    for (int i = 0; i < _nb; i++) {
        _algues[i].phase += _algues[i].vphase;
        if (_algues[i].phase > 2.0*M_PI) _algues[i].phase -= 2.0*M_PI;
    }
}

void algues_ajouter(double x, double y, int largeur, int hauteur)
{
    if (largeur <= 0) largeur = 1100;
    if (hauteur <= 0) hauteur = 600;

    if (_nb >= ALGUE_NB_MAX) return;

    TypeAlgue type = (TypeAlgue)(rand() % ALGUE_NB_TYPES);
    int plan = (rand() % 2);
    _initialiser_algue(&_algues[_nb++], x, y, largeur, hauteur, plan, type);
}

void algues_supprimer_proche(double x, double y)
{
    int meilleur = -1;
    double dmin = 55.0 * 55.0;

    for (int i = 0; i < _nb; i++) {
        double dx = _algues[i].x - x;
        double dy = _algues[i].y - y;
        double d2 = dx*dx + dy*dy;
        if (d2 < dmin) {
            dmin = d2;
            meilleur = i;
        }
    }

    if (meilleur < 0 && _nb > 0)
        meilleur = _nb - 1;

    if (meilleur >= 0) {
        memmove(&_algues[meilleur], &_algues[meilleur + 1],
                sizeof(Algue) * (_nb - meilleur - 1));
        _nb--;
    }
}

static double _force(void)
{
    return sin(_courant)*0.90 + sin(_courant*0.41)*0.35;
}
/* â”€â”€ Posidonie : ruban qui ondule â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€ */
static void _posidonie(cairo_t *cr, const Algue *a, int hauteur)
{
    double by    = (a->y > 0.0) ? a->y : (double)hauteur;
    double force = _force();
    int    nb    = ALGUE_SEGMENTS;
    cairo_save(cr);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);

    for (int f = 0; f < a->nb_feuilles; f++) {
        double fv   = (double)f / (double)(a->nb_feuilles);
        double fph  = a->phase + fv * 1.3;
        double famp = a->amplitude * (0.65 + fv * 0.70);
        double hf   = a->hauteur_max * (0.55 + fv * 0.45);
        double seg  = hf / (double)(nb - 1);

        for (int k = 0; k < nb-1; k++) {
            double t0 = (double)k     / (double)(nb-1);
            double t1 = (double)(k+1) / (double)(nb-1);
            double f0 = pow(t0, 1.3), f1 = pow(t1, 1.3);

            double o0 = sin(fph + t0*3.5)*famp*f0 + force*f0*famp*0.38;
            double o1 = sin(fph + t1*3.5)*famp*f1 + force*f1*famp*0.38;

            double x0=a->x+o0, y0=by - k     * seg;
            double x1=a->x+o1, y1=by - (k+1) * seg;

            double ep  = a->epaisseur * (1.0 - t0*0.75);
            double r   = a->r * (0.60 + t0*0.50);
            double g   = a->g * (0.60 + t0*0.50);
            double b   = a->b * (0.60 + t0*0.50);
            double alp = 0.55 + t0*0.30;
            if (r > 1.0) { r = 1.0; } if (g > 1.0) { g = 1.0; } if (b > 1.0) { b = 1.0; }

            cairo_set_line_width(cr, ep < 0.5 ? 0.5 : ep);
            cairo_set_source_rgba(cr, r, g, b, alp);
            cairo_move_to(cr, x0, y0);
            cairo_curve_to(cr, x0,y0, (x0+x1)/2.0,(y0+y1)/2.0, x1,y1);
            cairo_stroke(cr);
        }
    }
    cairo_restore(cr);
}

/* â”€â”€ Caulerpa : buisson touffu avec pinnules â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€ */
static void _caulerpa(cairo_t *cr, const Algue *a, int hauteur)
{
    double by    = (a->y > 0.0) ? a->y : (double)hauteur;
    double force = _force();
    int    nb    = ALGUE_SEGMENTS;
    double seg   = a->hauteur_max / (double)(nb-1);

    double xs[ALGUE_SEGMENTS], ys[ALGUE_SEGMENTS];
    for (int k = 0; k < nb; k++) {
        double t  = (double)k / (double)(nb-1);
        double fl = pow(t, 1.4);
        double of = sin(a->phase + t*3.0)*a->amplitude*fl + force*fl*a->amplitude*0.45;
        xs[k] = a->x + of;
        ys[k] = by - k * seg;
    }

    cairo_save(cr);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);

    /* Tige principale */
    for (int k = 0; k < nb-1; k++) {
        double t  = (double)k / (double)(nb-2);
        double ep = a->epaisseur * (1.0 - t*0.60);
        double r  = a->r*(0.60+t*0.50), g=a->g*(0.60+t*0.50), b=a->b*(0.60+t*0.50);
        if (r > 1.0) { r = 1.0; } if (g > 1.0) { g = 1.0; } if (b > 1.0) { b = 1.0; }
        cairo_set_line_width(cr, ep < 0.5 ? 0.5 : ep);
        cairo_set_source_rgba(cr, r, g, b, 0.60+t*0.25);
        cairo_move_to(cr, xs[k],   ys[k]);
        cairo_curve_to(cr, xs[k],ys[k], (xs[k]+xs[k+1])/2.0,(ys[k]+ys[k+1])/2.0, xs[k+1],ys[k+1]);
        cairo_stroke(cr);
    }

    /* Pinnules latÃ©rales â€” gÃ©omÃ©trie prÃ©calculÃ©e dans algues_init() */
    int si = 0;
    for (int k = 1; k < nb-1 && si < CAULERPA_SEG_PINNULES; k += 2, si++) {
        double t    = (double)k / (double)(nb-2);
        double fl   = pow(t, 1.2);
        int    nbp  = a->pin_nbp[si];
        for (int p = 0; p < nbp; p++) {
            double side  = (p%2==0) ? 1.0 : -1.0;
            double plen  = (double)a->pin_len[si][p];
            double pang  = (double)a->pin_base_ang[si][p] + force*fl*0.3;
            double px1   = xs[k]+cos(pang)*plen;
            double py1   = ys[k]+sin(pang)*plen;
            double r=a->r*1.1, g=a->g*1.15, b=a->b*1.05;
            if (r > 1.0) { r = 1.0; } if (g > 1.0) { g = 1.0; } if (b > 1.0) { b = 1.0; }
            cairo_set_source_rgba(cr, r, g, b, 0.55+t*0.25);
            cairo_set_line_width(cr, 1.1);
            cairo_move_to(cr, xs[k], ys[k]);
            cairo_curve_to(cr, xs[k],ys[k], (xs[k]+px1)/2.0-side*3,(ys[k]+py1)/2.0-4, px1,py1);
            cairo_stroke(cr);
            /* Petit umbo terminal */
            cairo_arc(cr, px1, py1, 1.8+t, 0, 2.0*M_PI);
            cairo_set_source_rgba(cr, r*0.9, g*1.1, b*0.9, 0.65);
            cairo_fill(cr);
        }
    }
    cairo_restore(cr);
}

/* â”€â”€ ZostÃ¨re : brins d'herbe marine fins â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€ */
static void _zostere(cairo_t *cr, const Algue *a, int hauteur)
{
    double by    = (a->y > 0.0) ? a->y : (double)hauteur;
    double force = _force();
    int    nb    = ALGUE_SEGMENTS;
    int    brins = a->nb_feuilles + 2;

    cairo_save(cr);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);

    for (int f = 0; f < brins; f++) {
        double fv   = (double)f / (double)(brins-1);
        double ph   = a->phase + fv * 0.9;
        double amp  = a->amplitude * (0.5 + fv*1.0);
        double h    = a->hauteur_max * (0.50 + fv*0.70);
        double xoff = (fv - 0.5) * 8.0;
        double seg  = h / (double)(nb-1);

        for (int k = 0; k < nb-1; k++) {
            double t0 = (double)k     / (double)(nb-1);
            double t1 = (double)(k+1) / (double)(nb-1);
            double f0 = pow(t0, 1.5), f1 = pow(t1, 1.5);
            double o0 = sin(ph+t0*4.0)*amp*f0 + force*f0*amp*0.35 + xoff;
            double o1 = sin(ph+t1*4.0)*amp*f1 + force*f1*amp*0.35 + xoff;
            double x0=a->x+o0, y0=by - k     * seg;
            double x1=a->x+o1, y1=by - (k+1) * seg;
            double ep = a->epaisseur*(1.0-t0*0.70);
            double r  = a->r*(0.60+t0*0.50), g=a->g*(0.65+t0*0.45), b=a->b*(0.60+t0*0.40);
            if (r > 1.0) { r = 1.0; } if (g > 1.0) { g = 1.0; } if (b > 1.0) { b = 1.0; }
            cairo_set_line_width(cr, ep < 0.5 ? 0.5 : ep);
            cairo_set_source_rgba(cr, r, g, b, 0.50+t0*0.35);
            cairo_move_to(cr, x0, y0);
            cairo_line_to(cr, x1, y1);
            cairo_stroke(cr);
        }
    }
    cairo_restore(cr);
}

static void _draw(cairo_t *cr, const Algue *a, int hauteur)
{
    switch (a->type) {
    case ALGUE_POSIDONIE: _posidonie(cr, a, hauteur); break;
    case ALGUE_CAULERPA:  _caulerpa (cr, a, hauteur); break;
    case ALGUE_ZOSTERE:   _zostere  (cr, a, hauteur); break;
    default: break;
    }
}

void algues_dessiner_arriere(cairo_t *cr, int largeur, int hauteur)
{
    (void)largeur;
    for (int i = 0; i < _nb; i++)
        if (_algues[i].plan == 0) _draw(cr, &_algues[i], hauteur);
}

void algues_dessiner_avant(cairo_t *cr, int largeur, int hauteur)
{
    (void)largeur;
    for (int i = 0; i < _nb; i++)
        if (_algues[i].plan == 1) _draw(cr, &_algues[i], hauteur);
}

void algues_liberer(void) { _nb = 0; }

/* â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�
   BULLES
   â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•�â•� */
void bulles_init(void)
{
    memset(_bulles, 0, sizeof(_bulles));
    _spawn_t = 0.0;
}

static void _spawn(int largeur, int hauteur)
{
    for (int i = 0; i < BULLE_NB_MAX; i++) {
        if (_bulles[i].actif) continue;
        Bulle *b = &_bulles[i];
        double v = (double)rand() / RAND_MAX;
        b->x     = 8.0 + (double)(rand() % (largeur - 16));
        b->y     = (double)hauteur - 4.0 - v*20.0;
        b->vy    = -(0.30 + v*0.55);
        b->vx    = 0.0;
        b->rayon = 1.5 + v*4.0;
        b->phase = v * 2.0*M_PI;
        b->alpha = 0.22 + v*0.38;
        b->actif = 1;
        return;
    }
}

void bulles_update(int largeur, int hauteur)
{
    _spawn_t += 1.0;
    if (_spawn_t > 5.0 + (double)(rand()%9)) {
        _spawn_t = 0.0;
        int n = 1 + rand()%3;
        for (int i = 0; i < n; i++) _spawn(largeur, hauteur);
    }
    for (int i = 0; i < BULLE_NB_MAX; i++) {
        Bulle *b = &_bulles[i];
        if (!b->actif) continue;
        b->phase += 0.055;
        if (b->phase > 2.0*M_PI) b->phase -= 2.0*M_PI;
        b->vx = sin(b->phase) * 0.28;
        if (b->vy > -1.8) b->vy -= 0.003;
        b->x += b->vx;
        b->y += b->vy;
        b->rayon += 0.005;
        if (b->x < b->rayon)            b->x = b->rayon;
        if (b->x > largeur - b->rayon)  b->x = largeur - b->rayon;
        if (b->y + b->rayon < 0 || b->rayon > 13.0) b->actif = 0;
    }
}

void bulles_dessiner(cairo_t *cr)
{
    for (int i = 0; i < BULLE_NB_MAX; i++) {
        const Bulle *b = &_bulles[i];
        if (!b->actif) continue;
        double x=b->x, y=b->y, r=b->rayon;
        cairo_save(cr);
        /* Corps transparent */
        cairo_arc(cr, x,y,r, 0, 2.0*M_PI);
        cairo_set_source_rgba(cr, 0.80,0.93,1.00, b->alpha*0.20);
        cairo_fill_preserve(cr);
        /* Contour */
        cairo_set_source_rgba(cr, 0.90,0.97,1.00, b->alpha*0.72);
        cairo_set_line_width(cr, r>4.0 ? 1.0 : 0.6);
        cairo_stroke(cr);
        /* Arc reflet */
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
        cairo_arc(cr, x-r*0.28, y-r*0.28, r*0.32, M_PI*0.85, M_PI*1.75);
        cairo_set_source_rgba(cr, 1.0,1.0,1.0, b->alpha*0.88);
        cairo_set_line_width(cr, r*0.22>1.0 ? r*0.22 : 1.0);
        cairo_stroke(cr);
        if (r > 3.0) {
            cairo_arc(cr, x+r*0.22, y-r*0.42, r*0.10, 0, 2.0*M_PI);
            cairo_set_source_rgba(cr, 1.0,1.0,1.0, b->alpha*0.58);
            cairo_fill(cr);
        }
        cairo_restore(cr);
    }
}
