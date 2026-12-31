#ifndef LABEL_H_INCLUDED
#define LABEL_H_INCLUDED

#include <gtk/gtk.h>
#include "textstyle.h"
#include "layout.h"

/* --- Justification --- */
#define JUSTIFY_GAUCHE   GTK_JUSTIFY_LEFT
#define JUSTIFY_CENTRE   GTK_JUSTIFY_CENTER
#define JUSTIFY_DROITE   GTK_JUSTIFY_RIGHT
#define JUSTIFY_REMPLIR  GTK_JUSTIFY_FILL

/* ============================================================
   Structure MonLabel
   ============================================================ */
typedef struct {

    /* GTK interne */
    GtkWidget      *Widget;        /* GtkLabel                        */
    GtkCssProvider *Css;           /* Gestionnaire de style CSS       */

    /* Identification */
    gchar          *Id;            /* Identifiant unique              */

    /* Contenu */
    gchar          *texte;         /* Texte affiché                   */

    /* Style du texte */
    TextStyle      *style;         /* Police, taille, couleur, gras.. */

    /* Mise en page */
    Layout         *lay;           /* Alignement, marges, padding     */

    /* Comportement */
    gboolean        Selectable;    /* TRUE = texte sélectionnable     */
    gboolean        Wrap;          /* TRUE = retour à la ligne auto   */

    /* Justification */
    GtkJustification Justify;      /* Alignement du texte multiligne  */

} MonLabel;

/* ── Création / Destruction ─────────────────────────────── */
MonLabel* Creer_Label    (const gchar *texte);
void      Detruire_Label (MonLabel *l);

/* ── Contenu ────────────────────────────────────────────── */
void Set_Label_Texte (MonLabel *l, const gchar *texte);

/* ── Comportement ───────────────────────────────────────── */
void Set_Label_Selectable    (MonLabel *l, gboolean active);
void Set_Label_Wrap          (MonLabel *l, gboolean active);
void Set_Label_Justification (MonLabel *l, GtkJustification justify);

/* ── Application style + utilitaires ───────────────────── */
void       Appliquer_Label_Style (MonLabel *l);
GtkWidget* Get_Label_Widget      (MonLabel *l);

#endif /* LABEL_H_INCLUDED */