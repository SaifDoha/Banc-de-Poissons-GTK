#ifndef CHECKBOX_H_INCLUDED
#define CHECKBOX_H_INCLUDED

#include <gtk/gtk.h>
#include "textstyle.h"
#include "layout.h"
#include "box.h"

/* ================================================================
   CHECKBOX  —  Case à cocher individuelle
   ================================================================ */

/* ── Valeurs par défaut ──────────────────────────────────────── */
#define CHECKBOX_BG_DEFAULT     "transparent"
#define CHECKBOX_COLOR_DEFAULT  "#2c3e50"

/* ── Structure ───────────────────────────────────────────────── */
typedef struct {
    GtkWidget      *Widget;
    GtkCssProvider *Css;
    gchar          *Id;
    gchar          *Label;
    gboolean        Active;
    gboolean        Sensible;
    gchar          *ColorBg;
    gchar          *ColorLabel;
    TextStyle      *text;
    Layout         *lay;
} CheckBox;

/* ── Création / Destruction ──────────────────────────────────── */
CheckBox* Creer_CheckBox   (const gchar *id, const gchar *label);
void      Detruire_CheckBox(CheckBox *cb);

/* ── État ────────────────────────────────────────────────────── */
void     Set_CheckBox_Active  (CheckBox *cb, gboolean active);
gboolean Get_CheckBox_Active  (CheckBox *cb);
void     Set_CheckBox_Sensible(CheckBox *cb, gboolean sensible);

/* ── Apparence ───────────────────────────────────────────────── */
void Set_CheckBox_Label     (CheckBox *cb, const gchar *label);
void Set_CheckBox_BgColor   (CheckBox *cb, const gchar *color);
void Set_CheckBox_LabelColor(CheckBox *cb, const gchar *color);

/* ── Style ───────────────────────────────────────────────────── */
void Appliquer_CheckBox_Style(CheckBox *cb);


/* ================================================================
   GROUPE CHECKBOX  —  Collection de cases à cocher
   ================================================================ */

typedef struct {
    gchar  *Nom;
    GSList *Items;      /* liste de CheckBox* */
} GroupeCheckBox;

/* ── Création / Destruction ──────────────────────────────────── */
GroupeCheckBox* Creer_Groupe_CheckBox   (const gchar *nom);
void            Detruire_Groupe_CheckBox(GroupeCheckBox *g);

/* ── Ajout ───────────────────────────────────────────────────── */
void Ajouter_CheckBox(GroupeCheckBox *g, CheckBox *cb);

/* ── Consultation ────────────────────────────────────────────── */
CheckBox* Get_CheckBox_Par_Id   (GroupeCheckBox *g, const gchar *id);
GSList*   Get_CheckBox_Coches   (GroupeCheckBox *g);   /* retourne liste des cochés */
gboolean  Get_CheckBox_Est_Coche(GroupeCheckBox *g, const gchar *id);

/* ── Actions groupées ────────────────────────────────────────── */
void Set_Groupe_CheckBox_Tout_Cocher  (GroupeCheckBox *g);
void Set_Groupe_CheckBox_Tout_Decocher(GroupeCheckBox *g);
void Set_Groupe_CheckBox_Sensible     (GroupeCheckBox *g, gboolean sensible);

/* ── Affichage ───────────────────────────────────────────────── */
void Appliquer_Groupe_CheckBox_Style(GroupeCheckBox *g);
GtkWidget* Get_GroupeCheckBox_Widget(GroupeCheckBox *g,
                                     GtkOrientation  orientation,
                                     gint            espacement);
void Afficher_Groupe_CheckBox_Etat  (GroupeCheckBox *g);

#endif /* CHECKBOX_H_INCLUDED */
