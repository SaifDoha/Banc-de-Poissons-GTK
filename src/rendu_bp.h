#ifndef RENDU_BP_H
#define RENDU_BP_H
#include "structures.h"
#include <gtk/gtk.h>
#include <cairo.h>

void     rendu_bp_dessiner_poisson  (cairo_t *cr, Fish *fish, double echelle);
void     rendu_bp_dessiner_bandes   (cairo_t *cr);
void     rendu_bp_dessiner_obstacles(cairo_t *cr);
void     rendu_bp_dessiner_predateur(cairo_t *cr);
gboolean rendu_bp_frame             (GtkWidget *w, cairo_t *cr, gpointer data);
void     rendu_bp_rafraichir        (void);

/* Force le rechargement du cache images (après ajout d'une nouvelle espèce) */
void     rendu_bp_recharger_cache   (void);
#endif
