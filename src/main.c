#include "app.h"
#include "actions.h"
#include "actions_poisson.h"
#include "ui_poisson.h"
#include "structures.h"
#include "types_poissons.h"
#include "bandes.h"
#include "tortue.h"
#include "baleine.h"
#include "requins.h"

#include <stdlib.h>
#include <time.h>

AppState *App = NULL;
int main(int argc, char **argv)
{
    srand((unsigned)time(NULL));
    /* 1. Init GTK */
    App_Init(&argc, &argv);
    /* 2. Init état simulation */
    App = calloc(1, sizeof(AppState));
    App->vitesse_globale  = 1.0;
    App->seuil_fusion     = 80.0;
    App->type_actif       = 0;
    App->predateur.actif  = 0;
    App->predateur.chasse = 1;

    /* 3. Initialiser les espèces de poissons (doit être avant Actions_Init) */
    especes_init();
    requins_init();

    /* 4. Enregistrer les actions GTKprojet + nos actions métier */
    Actions_Init();
    Actions_Poisson_Init();

    /* 5. Construire toute l'interface (dans ui_poisson.c) */
    UI_Construire_Poisson();

    /* 5. Spawner des bandes de démo */
    for (int t = 0; t < NB_TYPES; t++)
        for (int i = 0; i < 6; i++)
            bandes_spawner_poisson(
                100 + rand() % (App->largeur - 200),
                100 + rand() % (App->hauteur - 200), t);

    /* 6. Démarrer la simulation */
    timer_demarrer();

    /* 7. Boucle GTK */
    App_Lancer();

    /* Nettoyage */
    bandes_vider_tout();

    /* BUG 1 CORRIGÉ : libérer la liste des obstacles */
    Obstacle *o = App->obstacles;
    while (o) { Obstacle *n = o->next; free(o); o = n; }
    App->obstacles = NULL;

    tortue_liberer();
    baleine_liberer();
    requins_liberer();

    if (App->fond) cairo_surface_destroy(App->fond);
    free(App);
    return 0;
}
