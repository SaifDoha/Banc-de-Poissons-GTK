#ifndef RADIO_H_INCLUDED
#define RADIO_H_INCLUDED

#include <gtk/gtk.h>
#include "textstyle.h"
#include "layout.h"
#include "box.h"

/* ================================================================
   RADIOBUTTON  —  Bouton radio individuel
   ================================================================ */

/* ── Valeurs par défaut ──────────────────────────────────────── */
#define RADIO_BG_DEFAULT    "transparent"
#define RADIO_COLOR_DEFAULT "#2c3e50"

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
} RadioButton;

/* ── Création / Destruction ──────────────────────────────────── */
RadioButton* Creer_RadioButton   (const gchar *id, const gchar *label);
void         Detruire_RadioButton(RadioButton *rb);

/* ── État ────────────────────────────────────────────────────── */
void     Set_RadioButton_Active  (RadioButton *rb, gboolean active);
gboolean Get_RadioButton_Active  (RadioButton *rb);
void     Set_RadioButton_Sensible(RadioButton *rb, gboolean sensible);

/* ── Apparence ───────────────────────────────────────────────── */
void Set_RadioButton_Label     (RadioButton *rb, const gchar *label);
void Set_RadioButton_BgColor   (RadioButton *rb, const gchar *color);
void Set_RadioButton_LabelColor(RadioButton *rb, const gchar *color);

/* ── Style ───────────────────────────────────────────────────── */
void Appliquer_RadioButton_Style(RadioButton *rb);


/* ================================================================
   GROUPE RADIO  —  Un seul choix possible parmi plusieurs
   ================================================================ */

typedef struct {
    gchar  *Nom;
    GSList *Items;      /* liste de RadioButton* */
} GroupeRadio;

/* ── Création / Destruction ──────────────────────────────────── */
GroupeRadio* Creer_Groupe_Radio   (const gchar *nom);
void         Detruire_Groupe_Radio(GroupeRadio *g);

/* ── Ajout ───────────────────────────────────────────────────── */
void Ajouter_RadioButton(GroupeRadio *g, RadioButton *rb);

/* ── Consultation ────────────────────────────────────────────── */
RadioButton* Get_Radio_Actif   (GroupeRadio *g);
RadioButton* Get_Radio_Par_Id  (GroupeRadio *g, const gchar *id);
const gchar* Get_Radio_Id_Actif(GroupeRadio *g);

/* ── Actions groupées ────────────────────────────────────────── */
void Set_Groupe_Radio_Actif   (GroupeRadio *g, const gchar *id);
void Set_Groupe_Radio_Sensible(GroupeRadio *g, gboolean sensible);

/* ── Affichage ───────────────────────────────────────────────── */
void Appliquer_Groupe_Radio_Style(GroupeRadio *g);
GtkWidget* Get_GroupeRadio_Widget(GroupeRadio   *g,
                                  GtkOrientation orientation,
                                  gint           espacement);void Afficher_Groupe_Radio_Etat  (GroupeRadio *g);

#endif /* RADIO_H_INCLUDED */
