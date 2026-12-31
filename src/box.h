#ifndef BOX_H_INCLUDED
#define BOX_H_INCLUDED

#include <gtk/gtk.h>
#include "layout.h"
#define ORIENT_HORIZ          GTK_ORIENTATION_HORIZONTAL
#define ORIENT_VERT           GTK_ORIENTATION_VERTICAL
#define SPACING_AUCUN         0
#define SPACING_PETIT         5
#define SPACING_NORMAL        10
#define SPACING_GRAND         20

/* --- Opacité --- */
#define BOX_OPAQUE            1.0
#define BOX_SEMI_TRANSPARENT  0.5
#define BOX_TRANSPARENT       0.0

/* --- Valeurs par défaut --- */
#define BOX_SPACING_DEFAULT      0
#define BOX_BG_DEFAULT           "#ffffff"
#define BOX_BORDER_COLOR_DEFAULT "#cccccc"
#define BOX_OPACITY_DEFAULT      1.0

/* ============================================================
   Structure Box
   ============================================================ */
typedef struct {

    /* GTK interne */
    GtkWidget       *Widget;
    GtkCssProvider  *Css;
    GtkWidget       *ScrollContainer;

    /* Identification */
    gchar           *Id;

    /* Structure */
    GtkOrientation   Orientation;
    gint             Spacing;
    gboolean         Homogeneous;

    /* Apparence */
    gchar           *ColorBg;
    gint             BorderRadius;
    gint             BorderWidth;
    gchar           *BorderColor;
    gint              ReqWidth;
    gint                 ReqHeight;
    gdouble          Opacity;

    /* Mise en page */
    Layout          *layout;

} Box;

/* ── Création / Destruction ─────────────────────────────── */
Box*  Creer_Box    (const gchar *id, GtkOrientation orientation, gint spacing);
void  Detruire_Box (Box *b);

/* ── Ajout d'enfants ────────────────────────────────────── */
void  Ajouter_Box         (Box *b, GtkWidget *widget);
void  Ajouter_Box_Complet (Box *b, GtkWidget *widget,
                           gboolean expand, gboolean fill, gint padding);

/* ── Mise en page ───────────────────────────────────────── */
void  Set_Box_Size       (Box *b, gint width, gint height);

/* ── Apparence ──────────────────────────────────────────── */
void  Set_Box_BgColor    (Box *b, const gchar *color);
void  Set_Box_Border     (Box *b, gint width, gint radius, const gchar *color);
void  Set_Box_Opacity    (Box *b, gdouble opacity);
void  Set_Box_Scrollable (Box *b, gboolean scrollable);

/* ── Application CSS + Utilitaires ─────────────────────── */
void       Appliquer_Box_Style (Box *b);
GtkWidget* Get_Box_Container   (Box *b);

#endif /* BOX_H_INCLUDED */
