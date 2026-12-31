#include "bandes.h"
#include "types_poissons.h"
#include "ui_panel.h"
#include <stdlib.h>
#include <math.h>

static inline double _dist2(Vector a, Vector b)
{
    double dx = a.x - b.x, dy = a.y - b.y;
    return dx*dx + dy*dy;
}

static void _nouveau_waypoint(Bande *b)
{
    int W = App->largeur  > 150 ? App->largeur  - 100 : 300;
    int H = App->hauteur  > 150 ? App->hauteur  - 100 : 200;
    int tentatives = 0;

    do {
        b->target_x = 50 + rand() % W;
        b->target_y = 50 + rand() % H;
        tentatives++;

        int dans_obstacle = 0;
        for(Obstacle *o = App->obstacles; o; o = o->next){
            double cx = o->x + o->largeur / 2.0;
            double cy = o->y + o->hauteur / 2.0;
            double rx = o->largeur / 2.0 + 80.0;
            double ry = o->hauteur / 2.0 + 80.0;
            double dx = b->target_x - cx;
            double dy = b->target_y - cy;
            if((dx*dx)/(rx*rx) + (dy*dy)/(ry*ry) < 1.0){
                dans_obstacle = 1;
                break;
            }
        }
        if(!dans_obstacle) break;

    } while(tentatives < 15);

    b->target_frames = 150 + rand() % 200;
}

Bande *bande_creer(Fish *premier)
{
    Bande *b        = calloc(1, sizeof(Bande));
    b->poissons     = premier;
    b->type         = premier->type;
    b->taille       = 1;
    b->chef         = premier;
    b->ralentissement = 1.0;
    b->vitesse_propre = 1.0;
    b->taille_echelle = 1.0;
    premier->est_chef = 1;
    premier->next   = NULL;
    _nouveau_waypoint(b);
    return b;
}

void bande_ajouter_poisson(Bande *b, Fish *f)
{
    f->next= b->poissons;
    b->poissons = f;
    b->taille++;
    f->est_chef = 0;
}

void bande_elire_chef(Bande *b)
{
    Vector centre = {0, 0};
    int n = 0;
    for(Fish *f = b->poissons; f; f = f->next){
        if(!f->alive) continue;
        centre.x += f->position.x;
        centre.y += f->position.y;
        n++;
    }
    if(n == 0){ b->chef = NULL; return; }
    centre.x /= n;
    centre.y /= n;

    // poisson vivant le plus proche du centre
    Fish *meilleur = NULL;
    double dmin = 1e18;
    for(Fish *f = b->poissons; f; f = f->next){
        if(!f->alive) continue;
        double d = _dist2(f->position, centre);
        if(d < dmin){ dmin = d; meilleur = f; }
    }
    if(b->chef) b->chef->est_chef = 0;
    if(meilleur){ meilleur->est_chef = 1; b->chef = meilleur; }
    else          b->chef = NULL;
}

void bande_verifier_chef(Bande *b)
{
    if(!b->chef || !b->chef->alive)
        bande_elire_chef(b);
}

Vector bande_centre(Bande *b)
{
    Vector c = {0, 0};
    int n = 0;
    for(Fish *f = b->poissons; f; f = f->next){
        if(!f->alive) continue;
        c.x += f->position.x;
        c.y += f->position.y;
        n++;
    }
    if(n){ c.x /= n; c.y /= n; }
    return c;
}

void bande_fusionner(Bande *dst, Bande *src)
{
    /* Vitesse résultante = moyenne pondérée par la taille */
    int total = dst->taille + src->taille;
    if(total > 0)
        dst->vitesse_propre = (dst->vitesse_propre * dst->taille
                             + src->vitesse_propre * src->taille) / (double)total;

    Fish *f = src->poissons;
    while(f){
        Fish *next  = f->next;
        f->est_chef = 0;
        f->next     = dst->poissons;
        dst->poissons = f;
        dst->taille++;
        f = next;
    }
    src->poissons = NULL;
    src->taille   = 0;
    src->chef     = NULL;
    bande_elire_chef(dst);
}

Bande *bande_scinder(Bande *b)
{
    int max = TYPES_POISSONS[b->type].taille_max_bande;
    if(b->taille <= max) return NULL;

    Bande *b2 = calloc(1, sizeof(Bande));
    b2->type          = b->type;
    b2->ralentissement = 1.0;
    b2->vitesse_propre = b->vitesse_propre;
    b2->taille_echelle = b->taille_echelle;
    _nouveau_waypoint(b2);
    Vector centre = b->centre;
    Fish **pp = &b->poissons;
    while(*pp){
        Fish *f = *pp;
        double dx = f->position.x - centre.x;
        double dy = f->position.y - centre.y;
        if(dx*dx + dy*dy > 140.0 * 140.0){
            *pp = f->next;
            f->next      = b2->poissons;
            b2->poissons = f;
            b2->taille++;
            b->taille--;
        } else {
            pp = &(*pp)->next;
        }
    }

    bande_elire_chef(b);
    bande_elire_chef(b2);

    if(b2->taille == 0){ free(b2); return NULL; }
    return b2;
}

void bande_nouveau_waypoint(Bande *b) { _nouveau_waypoint(b); }

static void _update_centres(void)
{
    for(Bande *b = App->bandes; b; b = b->next){
        if(b->poissons){
            b->centre          = bande_centre(b);
            b->direction_groupe = b->centre;   /* même valeur, 0 recalcul */
        }
    }
}
static void _reset_flags(void)
{
    for(Bande *b = App->bandes; b; b = b->next){
        b->laisser_passer = 0;
        b->ralentissement = 1.0;
        if(b->deviation_timer > 0) b->deviation_timer--;
        else b->deviation_dir = (Vector){0, 0};
    }
}
static void _update_waypoints(void)
{
    for(Bande *b = App->bandes; b; b = b->next){
        if(!b->taille || !b->chef || !b->chef->alive) continue;
        b->target_frames--;
        double dx = b->chef->position.x - b->target_x;
        double dy = b->chef->position.y - b->target_y;
        if(b->target_frames <= 0 || dx*dx + dy*dy < 50.0*50.0)
            _nouveau_waypoint(b);
    }
}

/* Vérifier les chefs morts*/
static void _update_chefs(void)
{
    for(Bande *b = App->bandes; b; b = b->next)
        bande_verifier_chef(b);
}
static void _rejoindre_bandes(void)
{
    for(Bande *b = App->bandes; b; b = b->next){
        if(b->taille != 1) continue;
        Fish *f = b->poissons;
        if(!f || !f->alive) continue;

        for(Bande *autre = App->bandes; autre; autre = autre->next){
            if(autre == b || autre->type != b->type || !autre->chef) continue;
            if(autre->taille >= TYPES_POISSONS[b->type].taille_max_bande) continue;

            /* OPT : dist² sans sqrt */
            if(_dist2(f->position, autre->chef->position) < 120.0*120.0){
                b->poissons = NULL;
                b->taille   = 0;
                /* Aligner wander_angle sur la bande receveuse */
                if(vec_norm(autre->chef->velocity) > 0.001){
                    f->wander_angle   = atan2(autre->chef->velocity.y,
                                              autre->chef->velocity.x);
                    f->last_direction = vec_normalize(autre->chef->velocity);
                }
                bande_ajouter_poisson(autre, f);
                break;
            }
        }
    }
}

static void _fusion_bandes(void)
{
    for(Bande *b1 = App->bandes; b1; b1 = b1->next){
        if(!b1->chef) continue;

        for(Bande *b2 = b1->next; b2; b2 = b2->next){
            if(!b2->chef) continue;
            double d2 = _dist2(b1->chef->position, b2->chef->position);

            if(b1->type != b2->type){
                if(d2 < 260.0*260.0){
                    Vector v1 = vec_normalize(b1->chef->velocity);
                    Vector v2 = vec_normalize(b2->chef->velocity);
                    double face = v1.x*v2.x + v1.y*v2.y;

                    if(face < -0.3){
                        /* La plus PETITE bande cède le passage à la plus grande */
                        Bande *cedeuse  = (b1->taille <= b2->taille) ? b1 : b2;
                        Bande *passante = (b1->taille <= b2->taille) ? b2 : b1;

                        if(cedeuse->deviation_timer <= 0){
                            Vector vp     = vec_normalize(passante->chef->velocity);
                            Vector perp_a = (Vector){-vp.y,  vp.x};
                            Vector perp_b = (Vector){ vp.y, -vp.x};
                            Vector vers   = vec_sub(cedeuse->chef->position,
                                                    passante->chef->position);
                            double dot_a = vers.x*perp_a.x + vers.y*perp_a.y;
                            cedeuse->deviation_dir   = (dot_a >= 0) ? perp_a : perp_b;
                            cedeuse->deviation_timer = 90;
                        }
                        cedeuse->laisser_passer = 1;
                        cedeuse->ralentissement = 0.55;
                    }
                }
                continue;
            }

            /* Fusion bandes même type */
            int max = TYPES_POISSONS[b1->type].taille_max_bande;
            if(b1->taille + b2->taille > max) continue;

            double seuil = App->seuil_fusion * 1.8;
            if(d2 < seuil*seuil) {
                ui_fusion_notifier(b1, b2);
                bande_fusionner(b1, b2);
            }
        }
    }
}

static void _supprimer_vides(void)
{
    Bande **pp = &App->bandes;
    while(*pp){
        if((*pp)->taille == 0){
            Bande *tmp = *pp;
            *pp = tmp->next;
            free(tmp);
        } else {
            pp = &(*pp)->next;
        }
    }
}

/*  Scinder bandes trop grandes */
static void _scinder_bandes(void)
{
    Bande *b = App->bandes;
    while(b){
        Bande *nouvelle = bande_scinder(b);
        if(nouvelle){
            nouvelle->next = App->bandes;
            App->bandes    = nouvelle;
        }
        b = b->next;
    }
}


void bandes_update_all(void)
{
    _update_centres();
    _reset_flags();
    _update_waypoints();
    _update_chefs();
    _rejoindre_bandes();
    _fusion_bandes();
    _supprimer_vides();
    _scinder_bandes();
}


void bandes_supprimer_morts(void)
{
    for(Bande *b = App->bandes; b; b = b->next){
        int chef_perdu = 0;
        Fish **pp = &b->poissons;
        while(*pp){
            Fish *f = *pp;
            if(!f->alive){
                if(f == b->chef){ b->chef = NULL; chef_perdu = 1; }
                *pp = f->next;
                free(f);
                b->taille--;
            } else {
                pp = &(*pp)->next;
            }
        }
        if(chef_perdu) bande_elire_chef(b);
    }
}

void bandes_vider_tout(void)
{
    Bande *b = App->bandes;
    while(b){
        Fish *f = b->poissons;
        while(f){ Fish *n = f->next; free(f); f = n; }
        Bande *nb = b->next;
        free(b);
        b = nb;
    }
    App->bandes = NULL;
}


void bandes_spawner_poisson(double x, double y, int type)
{
    if (type < 0 || type >= NB_TYPES || type >= NB_TYPES_MAX)
        return;

    Fish *f = calloc(1, sizeof(Fish));
    if (!f) return;
    f->position.x = x;
    f->position.y = y;

    double angle  = ((double)rand() / RAND_MAX) * 2.0 * M_PI;
    double speed  = TYPES_POISSONS[type].vitesse_max
                  * (0.5 + ((double)rand() / RAND_MAX) * 0.5);
    f->velocity.x = cos(angle) * speed;
    f->velocity.y = sin(angle) * speed;

    f->type           = type;
    f->alive          = 1;
    f->est_chef       = 1;
    f->zigzag_phase   = ((double)rand() / RAND_MAX) * 2.0 * M_PI;
    f->wander_angle   = angle;
    f->last_direction = vec_normalize(f->velocity);

    Bande *b = bande_creer(f);

    /* Orienter vers le waypoint dès le spawn → apparition smooth */
    double wx = b->target_x - x;
    double wy = b->target_y - y;
    double wn = sqrt(wx*wx + wy*wy);
    if(wn > 0.001){
        double sp     = TYPES_POISSONS[type].vitesse_max * 0.6;
        f->velocity.x = (wx / wn) * sp;
        f->velocity.y = (wy / wn) * sp;
        f->wander_angle   = atan2(f->velocity.y, f->velocity.x);
        f->last_direction = vec_normalize(f->velocity);
    }

    b->next     = App->bandes;
    App->bandes = b;
}

void bande_ajouter_nouveau_poisson(Bande *b, double x, double y)
{

    if (b == NULL)
        return;

    if (b->type < 0 || b->type >= NB_TYPES || b->type >= NB_TYPES_MAX)
        return;

    Fish *f = calloc(1, sizeof(Fish));
    if (!f) return;

    f->position.x = x;
    f->position.y = y;

    double angle = ((double)rand() / RAND_MAX) * 2.0 * M_PI;
    double speed = TYPES_POISSONS[b->type].vitesse_max
                 * (0.5 + ((double)rand() / RAND_MAX) * 0.5);

    f->velocity.x = cos(angle) * speed;
    f->velocity.y = sin(angle) * speed;

    f->type           = b->type;
    f->alive          = 1;
    f->est_chef       = 0;
    f->zigzag_phase   = ((double)rand() / RAND_MAX) * 2.0 * M_PI;
    f->wander_angle   = angle;
    f->last_direction = vec_normalize(f->velocity);

    /* Donner au poisson la même direction que le chef */
    if (b->chef)
    {
        Vector dir = vec_normalize(b->chef->velocity);

        if (vec_norm(dir) > 0.001)
        {
            double sp = TYPES_POISSONS[b->type].vitesse_max * 0.6;

            f->velocity.x = dir.x * sp;
            f->velocity.y = dir.y * sp;

            f->wander_angle   = atan2(f->velocity.y, f->velocity.x);
            f->last_direction = dir;
        }
    }

    bande_ajouter_poisson(b, f);
}
