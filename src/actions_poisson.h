#ifndef ACTIONS_POISSON_H
#define ACTIONS_POISSON_H

#include <gtk/gtk.h>

void Actions_Poisson_Init      (void);
void timer_demarrer            (void);
void stats_update              (void);
void poisson_type_enregistrer  (int idx);  /* enregistre callback poisson_type_N */
void simulation_sauvegarder    (void);     /* sauvegarde l'etat dans un fichier  */
void simulation_charger        (void);     /* recharge depuis le fichier         */
void simulation_sauvegarder_dialogue (gpointer d); /* sauvegarde avec choix du fichier  */
void simulation_charger_dialogue     (gpointer d); /* chargement avec choix du fichier  */
#endif
