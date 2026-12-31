#include "boids.h"
#include "bandes.h"
#include "types_poissons.h"
#include "requins.h"
#include <math.h>
#include <stdlib.h>
//Consatante
#define MAX_FORCE_GLOBAL   0.8
#define MAX_FORCE_EACH     0.5  //Empêche un seul comportement d’écraser tous les autres
#define WANDER_COEF        0.35   //Intensité du bruit aléatoire
#define WANDER_DELTA       0.25
#define COHESION_W         1.8
#define SEPARATION_W       1.8
#define ALIGNMENT_W        0.8
#define ZIGZAG_W           0.7
#define FORWARD_W          0.7
#define OBS_FORCE_BASE     7.0
#define OBS_FORCE_URGENCE  5.0
#define SEP_FORCE_MAX      3.0
#define PRED_ACCEL_BASE    2.5
#define PRED_ACCEL_PEUR    4.0
#define PEUR_SMOOTH        0.08
#define PEUR_DECAY         0.995
#define CHEF_MASSE_W       0.10
#define COHESION_MASSE_W   0.40
#define CARNIVORE_DETECTION 260.0
#define CARNIVORE_MORSURE   22.0
#define CARNIVORE_CHANCE    4

///Vecteur
Vector vec_add(Vector a, Vector b){ a.x+=b.x; a.y+=b.y; return a; }
Vector vec_sub(Vector a, Vector b){ a.x-=b.x; a.y-=b.y; return a; }
Vector vec_mul(Vector a, double s){ a.x*=s;   a.y*=s;   return a; }
Vector vec_div(Vector a, double s){
    if(s != 0.0){ a.x/=s; a.y/=s; }
    return a;
}
double vec_norm(Vector a){ return sqrt(a.x*a.x + a.y*a.y); }
double vec_dist(Vector a, Vector b){ return vec_norm(vec_sub(a,b)); }

static double vec_dist2(Vector a, Vector b){
    double dx = a.x-b.x, dy = a.y-b.y;
    return dx*dx + dy*dy;
}

Vector vec_normalize(Vector a){
    double n = vec_norm(a);
    return (n < 0.0001) ? (Vector){0,0} : vec_div(a, n);
}

//Point le plus proche du Obstacle
static Vector _rect_closest(double ox, double oy,double larg, double haut,Vector p){
    Vector c;
    c.x = p.x < ox      ? ox      :
          p.x > ox+larg  ? ox+larg : p.x;
    c.y = p.y < oy      ? oy      :
          p.y > oy+haut  ? oy+haut : p.y;
    return c;
}

static Vector _clamp_each(Vector v){
    double n = vec_norm(v);
    if(n > MAX_FORCE_EACH) return vec_mul(vec_normalize(v), MAX_FORCE_EACH);
    return v;
}
static Vector _clamp_global(Vector v){
    double n = vec_norm(v);
    if(n > MAX_FORCE_GLOBAL) return vec_mul(vec_normalize(v), MAX_FORCE_GLOBAL);
    return v;
}
static Vector _tangent_obstacle(Vector fuite, Vector velocity){
    Vector t1 = { -fuite.y,  fuite.x };
    Vector t2 = {  fuite.y, -fuite.x };
    double dot1 = velocity.x*t1.x + velocity.y*t1.y;
    double dot2 = velocity.x*t2.x + velocity.y*t2.y;
    return (dot1 >= dot2) ? t1 : t2;
}

static Vector _carnivore_force(Fish *fish)
{
    if(!fish || fish->type < 0 || fish->type >= NB_TYPES)
        return (Vector){0,0};
    if(TYPES_POISSONS[fish->type].comportement != COMP_CARNIVORE)
        return (Vector){0,0};

    Fish *proie = NULL;
    double best2 = CARNIVORE_DETECTION * CARNIVORE_DETECTION;

    for(Bande *b = App->bandes; b; b = b->next){
        for(Fish *f = b->poissons; f; f = f->next){
            if(f == fish || !f->alive || f->type == fish->type) continue;
            double d2 = vec_dist2(fish->position, f->position);
            if(d2 < best2){
                best2 = d2;
                proie = f;
            }
        }
    }

    if(!proie) return (Vector){0,0};

    double morsure2 = CARNIVORE_MORSURE * CARNIVORE_MORSURE;
    if(best2 < morsure2 && (rand() % 100) < CARNIVORE_CHANCE){
        proie->alive = 0;
        App->poissons_manges++;
        return (Vector){0,0};
    }

    Vector chasse = vec_normalize(vec_sub(proie->position, fish->position));
    return _clamp_each(vec_mul(chasse, 1.4));
}
static int _segment_rect(Vector A, Vector B,double rx, double ry,double rw, double rh){
    double dx = B.x - A.x;
    double dy = B.y - A.y;
    double tmin = 0.0, tmax = 1.0;
    double p[4], q[4];
    p[0] = -dx; q[0] = A.x - rx;
    p[1] =  dx; q[1] = rx + rw - A.x;
    p[2] = -dy; q[2] = A.y - ry;
    p[3] =  dy; q[3] = ry + rh - A.y;

    for(int i = 0; i < 4; i++){
        if(p[i] == 0.0){
            if(q[i] < 0.0) return 0;
        } else {
            double t = q[i] / p[i];
            if(p[i] < 0.0){ if(t > tmin) tmin = t; }
            else           { if(t < tmax) tmax = t; }
        }
    }
    return tmin <= tmax;
}

Vector boids_cohesion(Fish *fish, Bande *bande)
{
    if(!bande) return (Vector){0,0};

    ///CHEF
    if(fish->est_chef){
        /* fuir le prédateur (souris) */
        if(App->predateur.actif){
            double dp2 = vec_dist2(fish->position, App->predateur.position);
            if(dp2 < 420.0*420.0){
                double dp    = sqrt(dp2);
                Vector fuite = vec_normalize(
                    vec_sub(fish->position, App->predateur.position));
                double intensite = 1.5 + (1.0 - dp/420.0) * 4.0;
                return _clamp_each(vec_mul(fuite, intensite));
            }
        }
        /* fuir les requins autonomes */
        for(Requin *rq = requins_liste; rq; rq = rq->next){
            if(!rq->actif) continue;
            double dp2 = vec_dist2(fish->position, rq->position);
            if(dp2 < 420.0*420.0){
                double dp    = sqrt(dp2);
                Vector fuite = vec_normalize(
                    vec_sub(fish->position, rq->position));
                double intensite = 1.5 + (1.0 - dp/420.0) * 4.0;
                return _clamp_each(vec_mul(fuite, intensite));
            }
        }
        Vector desired = {0,0};

        /* Obstacles*/
        for(Obstacle *o = App->obstacles; o; o = o->next){
            Vector closest = _rect_closest(o->x, o->y,
                                           o->largeur, o->hauteur,
                                           fish->position);
            double d2    = vec_dist2(fish->position, closest);
            double marge = (o->largeur + o->hauteur)*0.45 + 90.0;
            if(d2 < marge*marge && d2 > 0.0001){
                double d     = sqrt(d2);
                Vector fuite = vec_normalize(vec_sub(fish->position, closest));
                desired = vec_add(desired, vec_mul(fuite,
                                  (marge-d)/marge * 0.8));
                Vector tang = _tangent_obstacle(fuite, fish->velocity);
                desired = vec_add(desired, vec_mul(tang,
                                  (marge-d)/marge * 1.2));
            }
        }

        ///Mvmt aleatoire
        /* Si la bande doit céder le passage : ignorer le waypoint et dévier */
        if(bande->laisser_passer && vec_norm(bande->deviation_dir) > 0.001){
            return _clamp_each(vec_mul(bande->deviation_dir, 1.2));
        }

        Vector target = { bande->target_x, bande->target_y };
        Vector dir    = vec_sub(target, fish->position);

        /* Vérifier si le chemin vers le waypoint traverse un obstacle.
           Si oui, ignorer ce waypoint et en demander un nouveau. */
        if(dir.x*dir.x + dir.y*dir.y >= 40.0*40.0){
            for(Obstacle *o = App->obstacles; o; o = o->next){
                if(_segment_rect(fish->position, target,
                                 o->x, o->y, o->largeur, o->hauteur)){
                    bande_nouveau_waypoint(bande);
                    dir = vec_sub((Vector){bande->target_x, bande->target_y},
                                  fish->position);
                    break;
                }
            }
        }

        /* Force obstacle : si forte, réduire la part waypoint proportionnellement
           pour que l'obstacle ne soit pas écrasé par l'attraction au but. */
        double obs_norm = vec_norm(desired);
        double waypoint_weight = (obs_norm > 0.001)
            ? 1.0 / (1.0 + obs_norm * 2.5)   /* s'annule quand obstacle fort */
            : 1.0;

        if(dir.x*dir.x + dir.y*dir.y >= 40.0*40.0)
            desired = vec_add(desired, vec_mul(vec_normalize(dir), 0.35 * waypoint_weight));
        Vector cm = bande->direction_groupe;
        Vector dir_cm = vec_sub(cm, fish->position);
        double d_cm   = vec_norm(dir_cm);
        if(d_cm > 30.0)
            desired = vec_add(desired,
                vec_mul(vec_normalize(dir_cm), 0.10 * CHEF_MASSE_W));

        /* Éviter les chefs des autres bandes */
        for(Bande *b = App->bandes; b; b = b->next){
            if(b == bande || !b->chef) continue;
            double d2 = vec_dist2(fish->position, b->chef->position);
            if(d2 < 180.0*180.0 && d2 > 0.0001){
                Vector fuite = vec_normalize(
                    vec_sub(fish->position, b->chef->position));
                desired = vec_add(desired, vec_mul(fuite, 2.5));
            }
        }

        if(vec_norm(desired) < 0.0001) return (Vector){0,0};
        return _clamp_each(
            vec_mul(vec_add(desired, fish->velocity), 0.5));
    }

    ///Membre
    if(fish->peur > 0.40){
        /* Fuir le prédateur souris s'il est actif */
        if(App->predateur.actif){
            Vector fuite = vec_normalize(
                vec_sub(fish->position, App->predateur.position));
            return _clamp_each(vec_mul(fuite, fish->peur * 3.0));
        }
        /* Fuir le requin autonome le plus proche */
        Requin *rq_proche = NULL;
        double dist2_min  = 1e18;
        for(Requin *rq = requins_liste; rq; rq = rq->next){
            if(!rq->actif) continue;
            double d2 = vec_dist2(fish->position, rq->position);
            if(d2 < dist2_min){ dist2_min = d2; rq_proche = rq; }
        }
        if(rq_proche){
            Vector fuite = vec_normalize(
                vec_sub(fish->position, rq_proche->position));
            return _clamp_each(vec_mul(fuite, fish->peur * 3.0));
        }
    }

    if(!bande->chef || !bande->chef->alive) return (Vector){0,0};
    // Suivre le chef
    Vector dir_chef = vec_sub(bande->chef->position, fish->position);
    double d_chef   = vec_norm(dir_chef);
    Vector f_chef   = {0,0};
    if(d_chef >= 30.0){
        double force = (d_chef - 50.0) / 3200.0;
        if(force > 0.045) force = 0.045;
        f_chef = vec_mul(vec_normalize(dir_chef), force * d_chef);
    }
    Vector cm     = bande->direction_groupe;
    Vector dir_cm = vec_sub(cm, fish->position);
    double d_cm   = vec_norm(dir_cm);
    Vector f_masse = {0,0};
    if(d_cm > 25.0){
        double force = (d_cm - 30.0) / 4000.0;
        if(force > 0.03) force = 0.03;
        f_masse = vec_mul(vec_normalize(dir_cm), force * d_cm);
    }

    Vector result = vec_add(
        vec_mul(f_chef,  1.0 - COHESION_MASSE_W),
        vec_mul(f_masse, COHESION_MASSE_W));
    return _clamp_each(result);
}

Vector boids_separation(Fish *fish, Bande *bande)
{
    double sep  = TYPES_POISSONS[fish->type].distance_separation;
    double sep2 = sep * sep;
    Vector c    = {0,0};

    //meme Bande
    for(Fish *f = bande->poissons; f; f = f->next){
        if(f == fish || !f->alive) continue;
        double d2 = vec_dist2(fish->position, f->position);
        if(d2 < sep2 && d2 > 0.0001){
            double d    = sqrt(d2);
            Vector diff = vec_normalize(vec_sub(fish->position, f->position));
            double force = sep / d;
            if(force > SEP_FORCE_MAX) force = SEP_FORCE_MAX;
            c = vec_add(c, vec_mul(diff, force));
        }
    }
    //Autres bandes
    double dist_rep  = sep * 3.5;
    double dist_rep2 = dist_rep * dist_rep;
    for(Bande *b = App->bandes; b; b = b->next){
        if(b == bande) continue;
        Vector bc = b->direction_groupe;
        double d2 = vec_dist2(fish->position, bc);
        if(d2 < dist_rep2 && d2 > 0.0001){
            double d     = sqrt(d2);
            Vector diff  = vec_normalize(vec_sub(fish->position, bc));
            double force = (dist_rep - d) / dist_rep;
            c = vec_add(c, vec_mul(diff, force * 0.9));
        }
    }
    // Obstacles
    for(Obstacle *o = App->obstacles; o; o = o->next){
        Vector closest   = _rect_closest(o->x, o->y,
                                         o->largeur, o->hauteur,
                                         fish->position);
        double rayon     = (o->largeur + o->hauteur) * 0.45;
        double detection = rayon + sep * 6.0;
        double det2      = detection * detection;
        double d2        = vec_dist2(fish->position, closest);

        if(d2 < det2 && d2 > 0.0001){
            double d     = sqrt(d2);
            Vector fuite = vec_normalize(vec_sub(fish->position, closest));
            double force = (detection - d) / detection;
            c = vec_add(c, vec_mul(fuite, force * OBS_FORCE_BASE));

            Vector tang   = _tangent_obstacle(fuite, fish->velocity);
            c = vec_add(c, vec_mul(tang, force * OBS_FORCE_BASE * 0.8));

            double urgence_r2 = (rayon + sep) * (rayon + sep);
            if(d2 < urgence_r2){
                double urgence = (rayon + sep - d) / (rayon + sep)
                                 * OBS_FORCE_URGENCE;
                c = vec_add(c, vec_mul(fuite, urgence));
                c = vec_add(c, vec_mul(tang,  urgence * 0.5));
            }
        }
    }

    //Prédateur
    if(App->predateur.actif){
        double detection  = sep * 7.0;
        double detection2 = detection * detection;
        double d2         = vec_dist2(fish->position, App->predateur.position);

        if(d2 < detection2){
            double d     = sqrt(d2);
            Vector fuite = vec_normalize(
                vec_sub(fish->position, App->predateur.position));
            double nouvelle_peur = 1.0 - (d / detection);
            if(nouvelle_peur < 0.0) nouvelle_peur = 0.0;
            if(nouvelle_peur > 1.0) nouvelle_peur = 1.0;
            if(nouvelle_peur > fish->peur)
                fish->peur = fish->peur*(1.0-PEUR_SMOOTH)
                           + nouvelle_peur*PEUR_SMOOTH;
            if(fish->sprint_timer <= 0.0)
                fish->sprint_timer = 60.0;

            double accel = PRED_ACCEL_BASE + fish->peur * PRED_ACCEL_PEUR;
            c = vec_add(c, vec_mul(fuite, accel * 1.4));

            if(App->predateur.chasse && d2 < sep*sep)
                fish->alive = 0;
        }
    }
    // ── Requins autonomes ─────────────────────────────────────────
    {
        double detection  = sep * 7.0;
        double detection2 = detection * detection;
        for(Requin *rq = requins_liste; rq; rq = rq->next){
            if(!rq->actif) continue;
            double d2 = vec_dist2(fish->position, rq->position);
            if(d2 < detection2){
                double d     = sqrt(d2);
                Vector fuite = vec_normalize(
                    vec_sub(fish->position, rq->position));
                double nouvelle_peur = 1.0 - (d / detection);
                if(nouvelle_peur < 0.0) nouvelle_peur = 0.0;
                if(nouvelle_peur > 1.0) nouvelle_peur = 1.0;
                if(nouvelle_peur > fish->peur)
                    fish->peur = fish->peur*(1.0-PEUR_SMOOTH)
                               + nouvelle_peur*PEUR_SMOOTH;
                if(fish->sprint_timer <= 0.0)
                    fish->sprint_timer = 60.0;
                double accel = PRED_ACCEL_BASE + fish->peur * PRED_ACCEL_PEUR;
                c = vec_add(c, vec_mul(fuite, accel * 1.4));
                /* Le requin mange le poisson s'il est assez proche */
                if(d2 < sep*sep) {
                    fish->alive = 0;
                    App->poissons_manges++;
                }
            }
        }
    }
    return c;
}

Vector boids_alignement(Fish *fish, Bande *bande)
{
    double rayon  = TYPES_POISSONS[fish->type].distance_separation * 5.0;
    double rayon2 = rayon * rayon;
    Vector moy    = {0,0};
    double poids_total = 0.0;
    int    n      = 0;

    for(Fish *f = bande->poissons; f; f = f->next){
        if(f == fish || !f->alive) continue;
        double d2 = vec_dist2(fish->position, f->position);
        if(d2 > rayon2) continue;
        double d     = sqrt(d2);
        double poids = 1.0 - (d / rayon);
        moy = vec_add(moy, vec_mul(f->velocity, poids));
        poids_total += poids;
        n++;
    }
    if(n == 0 || poids_total < 0.0001) return (Vector){0,0};

    moy = vec_div(moy, poids_total);
    return vec_div(vec_sub(moy, fish->velocity), 20.0);
}

Vector boids_zigzag(Fish *fish)
{
    double amp  = TYPES_POISSONS[fish->type].zigzag_amplitude;
    double freq = TYPES_POISSONS[fish->type].zigzag_frequence;

    fish->zigzag_phase += freq;
    if(fish->zigzag_phase > 2.0 * M_PI)
        fish->zigzag_phase -= 2.0 * M_PI;

    double n = vec_norm(fish->velocity);
    Vector dir;
    if(n > 0.001){
        dir = vec_mul(fish->velocity, 1.0/n);
        fish->last_direction = dir;
    } else {
        dir = fish->last_direction;
        if(vec_norm(dir) < 0.0001) return (Vector){0,0};
    }

    Vector perp = { -dir.y, dir.x };
    return vec_mul(perp, sin(fish->zigzag_phase) * amp);
}

Vector boids_forward_drive(Fish *fish)
{
    double vmax = TYPES_POISSONS[fish->type].vitesse_max * App->vitesse_globale;
    double vmin = vmax * 0.45;
    double n    = vec_norm(fish->velocity);

    if(n < 0.001){
        double angle = ((double)rand()/RAND_MAX) * 2.0 * M_PI;
        return (Vector){ cos(angle)*vmin, sin(angle)*vmin };
    }
    if(n < vmin)
        return vec_mul(vec_normalize(fish->velocity), (vmin - n) * 0.30);
    return (Vector){0,0};
}

void boids_limiter_vitesse(Fish *fish, Bande *bande)
{
    double vmax = TYPES_POISSONS[fish->type].vitesse_max
                * App->vitesse_globale
                * bande->ralentissement
                * bande->vitesse_propre;

    if(fish->peur > 0.0){
        vmax *= (1.0 + fish->peur * 1.8);
    } else if(fish->sprint_timer > 0.0){
        vmax *= 2.0;
        fish->sprint_timer -= 1.0;
        if(fish->sprint_timer < 0.0) fish->sprint_timer = 0.0;
    }

    if(App->predateur.actif){
        double d2 = vec_dist2(fish->position, App->predateur.position);
        if(d2 < 250.0*250.0) vmax *= 1.4;
    }
    /* Boost de vitesse si un requin autonome est proche */
    for(Requin *rq = requins_liste; rq; rq = rq->next){
        if(!rq->actif) continue;
        double d2 = vec_dist2(fish->position, rq->position);
        if(d2 < 250.0*250.0){ vmax *= 1.4; break; }
    }

    double n = vec_norm(fish->velocity);
    if(n > vmax)
        fish->velocity = vec_mul(vec_normalize(fish->velocity), vmax);
}

void boids_wrap_bords(Fish *fish)
{
    double L = (App->largeur  > 0) ? (double)App->largeur  : 1100.0;
    double H = (App->hauteur  > 0) ? (double)App->hauteur  : 600.0;

    if(fish->position.x < 0) fish->position.x = L;
    if(fish->position.x > L) fish->position.x = 0;
    if(fish->position.y < 0) fish->position.y = H;
    if(fish->position.y > H) fish->position.y = 0;
}

void boids_update_fish(Fish *fish, Bande *bande)
{
    if(!fish->alive) return;
    if(fish->type < 0 || fish->type >= NB_TYPES) {
        fish->alive = 0;
        return;
    }

    Vector v1 = boids_cohesion  (fish, bande);
    Vector v2 = boids_separation(fish, bande);
    Vector v3 = boids_alignement(fish, bande);
    /* zigzag desactive pour poisson seul (bande de 1) : evite la rotation */
    Vector vz = (bande->taille > 1) ? boids_zigzag(fish) : (Vector){0,0};
    Vector vf = boids_forward_drive(fish);
    Vector vc = _carnivore_force(fish);

    Vector steering = {0,0};
    steering = vec_add(steering, vec_mul(_clamp_each(v1), COHESION_W));
    steering = vec_add(steering, vec_mul(_clamp_each(v2), SEPARATION_W));
    steering = vec_add(steering, vec_mul(_clamp_each(v3), ALIGNMENT_W));
    steering = vec_add(steering, vec_mul(_clamp_each(vz), ZIGZAG_W));
    steering = vec_add(steering, vec_mul(_clamp_each(vf), FORWARD_W));
    steering = vec_add(steering, vec_mul(_clamp_each(vc), 1.6));
    steering = _clamp_global(steering);
    fish->velocity = vec_add(fish->velocity, steering);

    /* Amortissement adaptatif */
    double amort = 0.97 - (fish->peur * 0.04);
    if(amort < 0.93)  amort = 0.93;
    if(amort > 0.975) amort = 0.975;
    fish->velocity = vec_mul(fish->velocity, amort);
    if(fish->peur > 0.0){
        fish->peur *= PEUR_DECAY;
        if(fish->peur < 0.001) fish->peur = 0.0;
    }

    // Anti-blocage
    double n = vec_norm(fish->velocity);
    double vmin_type = TYPES_POISSONS[fish->type].vitesse_max
                     * App->vitesse_globale * 0.15;
    if(n < 0.3 || n < vmin_type * 0.3){
        double angle = ((double)rand()/RAND_MAX) * 2.0 * M_PI;
        Vector nudge = { cos(angle)*vmin_type*0.5,
                         sin(angle)*vmin_type*0.5 };
        fish->velocity = vec_add(fish->velocity, nudge);
    }

    boids_limiter_vitesse(fish, bande);

    for(Obstacle *o = App->obstacles; o; o = o->next){
        if(_segment_rect(fish->position,
                         vec_add(fish->position, fish->velocity),
                         o->x, o->y, o->largeur, o->hauteur))
        {
            Vector centre = { o->x + o->largeur * 0.5,
                              o->y + o->hauteur * 0.5 };
            Vector sortie = vec_normalize(
                vec_sub(fish->position, centre));
            double proj = fish->velocity.x * sortie.x
                        + fish->velocity.y * sortie.y;
            if(proj < 0.0){
                fish->velocity.x -= proj * sortie.x;
                fish->velocity.y -= proj * sortie.y;
            }
        }
    }

    fish->position = vec_add(fish->position, fish->velocity);
    boids_wrap_bords(fish);
}
