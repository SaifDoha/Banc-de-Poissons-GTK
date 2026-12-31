#ifndef FRAME_H_INCLUDED
#define FRAME_H_INCLUDED

#include <gtk/gtk.h>
#include "layout.h"
#include "textstyle.h"

/* --- Alignement du titre --- */
#define FRAME_LABEL_GAUCHE   0.0f
#define FRAME_LABEL_CENTRE   0.5f
#define FRAME_LABEL_DROITE   1.0f

/* --- Alias intuitifs --- */
#define LEFT    GTK_ALIGN_START
#define RIGHT   GTK_ALIGN_END

/*Set_Frame_Label_Align(FR, LEFT);    // gauche
Set_Frame_Label_Align(FR, CENTER);  // centre
Set_Frame_Label_Align(FR, RIGHT);   // droite*/

/* --- Valeurs par défaut --- */
#define FRAME_BG_DEFAULT            "#ffffff"
#define FRAME_BORDER_COLOR_DEFAULT  "#cccccc"

/* --- Bordure --- */
#define FRAME_BORDURE_AUCUNE   0
#define FRAME_BORDURE_FINE     1
#define FRAME_BORDURE_NORMALE  2
#define FRAME_BORDURE_EPAISSE  4

/* --- Border radius --- */
#define FRAME_COINS_DROITS        0
#define FRAME_COINS_ARRONDIS      6
#define FRAME_COINS_TRES_ARRONDIS 12

/* ============================================================
   Structure Frame
   ============================================================ */
typedef struct {

    /* GTK interne */
    GtkWidget       *Widget;
    GtkCssProvider  *Css;
    GtkWidget       *ScrollContainer;

    /* Identification */
    gchar           *Id;

    /* Titre */
    gchar           *Label;
    gfloat           LabelAlign;

    /* Apparence */
    gchar           *ColorBg;
    gint             BorderRadius;
    gint             BorderWidth;
    gchar           *BorderColor;

    /* Mise en page */
    Layout          *lay;

} Frame;

/* ── Création / Destruction ─────────────────────────────── */
Frame* Creer_Frame    (const gchar *id, const gchar *label);
void   Detruire_Frame (Frame *f);

/* ── Titre ──────────────────────────────────────────────── */
void   Set_Frame_Label       (Frame *f, const gchar *label);
void   Set_Frame_Label_Align (Frame *f, GtkAlign align);

/* ── Enfant unique ──────────────────────────────────────── */
void   Set_Frame_Child (Frame *f, GtkWidget *widget);

/* ── Apparence ──────────────────────────────────────────── */
void   Set_Frame_BgColor     (Frame *f, const gchar *color);
void   Set_Frame_Border      (Frame *f, gint width, gint radius, const gchar *color);
void   Set_Frame_Scrollable  (Frame *f, gboolean scrollable);
void   Set_Frame_Size        (Frame *f, gint width, gint height);
void   Set_Frame_Layout      (Frame *f, Layout *l);

/* ── Application CSS + Layout + Utilitaires ─────────────── */
void       Appliquer_Frame_Style (Frame *f);
GtkWidget* Get_Frame_Container   (Frame *f);
void       Afficher_Frame        (Frame *f);

#endif /* FRAME_H_INCLUDED */
