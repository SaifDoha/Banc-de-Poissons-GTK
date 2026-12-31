#ifndef SCROLL_H_INCLUDED
#define SCROLL_H_INCLUDED

#include <gtk/gtk.h>
#include "box.h"
#include "layout.h"

/* --- Politiques de défilement --- */
#define SCROLL_AUTO     GTK_POLICY_AUTOMATIC   //La barre apparaît seulement si le contenu dépasse la taille
#define SCROLL_JAMAIS   GTK_POLICY_NEVER      //La barre n'apparaît jamais, même si le contenu dépasse
#define SCROLL_TOUJOURS GTK_POLICY_ALWAYS   //La barre est toujours visible, même si pas nécessaire

/* ============================================================
   Structure Scroll
   ============================================================ */
typedef struct {

    /* GTK interne */
    GtkWidget *Widget;       /* GtkScrolledWindow                  */

    /* Identification */
    gchar     *Id;

    /* Contenu */
    Box       *box;          /* Box verticale interne              */

    /* Mise en page */
    Layout    *lay;          /* Alignement, marges du ScrolledWindow */

} Scroll;

/* ── Création / Destruction ─────────────────────────────── */
Scroll* Creer_Scroll    (const gchar *id);
void    Detruire_Scroll (Scroll *s);

/* ── Configuration ──────────────────────────────────────── */
void Set_Scroll_Policy  (Scroll *s, GtkPolicyType hpolicy, GtkPolicyType vpolicy);
void Set_Scroll_Size    (Scroll *s, gint width, gint height);

/* ── Contenu ────────────────────────────────────────────── */
void Ajouter_Scroll     (Scroll *s, GtkWidget *widget);

/* ── Application + Utilitaires ─────────────────────────── */
void       Appliquer_Scroll_Style (Scroll *s);
GtkWidget* Get_Scroll_Widget      (Scroll *s);

#endif /* SCROLL_H_INCLUDED */
