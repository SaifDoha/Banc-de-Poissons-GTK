#ifndef UI_POISSON_H
#define UI_POISSON_H

/* Construit toute l'interface GTKprojet et initialise App->drawing_area,
   App->label_stats, App->fond, App->largeur, App->hauteur.
   À appeler après App_Init() et Actions_Poisson_Init().               */
void UI_Construire_Poisson(void);

/* Callbacks canvas — déclarés ici pour que main.c puisse les passer
   à g_signal_connect si besoin (utilisés en interne par ui_poisson.c) */
#include <gtk/gtk.h>
gboolean canvas_clic   (GtkWidget *w, GdkEventButton *e, gpointer d);
gboolean canvas_souris (GtkWidget *w, GdkEventMotion  *e, gpointer d);

#endif
