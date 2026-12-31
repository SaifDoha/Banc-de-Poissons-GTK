#ifndef SWITCH_H_INCLUDED
#define SWITCH_H_INCLUDED

#include <gtk/gtk.h>
#include "textstyle.h"
#include "layout.h"
#include "ui_callbacks.h"

/* ── Valeurs par défaut ─────────────────────────────────────── */
#define SWITCH_COULEUR_ON      "#2ecc71"
#define SWITCH_COULEUR_OFF     "#bdc3c7"
#define SWITCH_COULEUR_CURSEUR "#ffffff"
#define SWITCH_COULEUR_LABEL   "#2c3e50"
#define SWITCH_LARGEUR_DEFAUT   60
#define SWITCH_HAUTEUR_DEFAUT   28

/* ── Position du label ──────────────────────────────────────── */
typedef enum {
    SWITCH_LABEL_GAUCHE = 0,
    SWITCH_LABEL_DROITE = 1,
    SWITCH_LABEL_AUCUN  = 2,
} SwitchLabelPos;

/* --- Alias intuitifs --- */
#ifndef LEFT
#define LEFT    SWITCH_LABEL_GAUCHE
#endif
#ifndef RIGHT
#define RIGHT   SWITCH_LABEL_DROITE
#endif
#define NONE    SWITCH_LABEL_AUCUN

/* ============================================================
   Structure SwitchButton
   ============================================================ */
typedef struct {

    GtkWidget      *Widget;       /* GtkBox conteneur label + switch */
    GtkWidget      *Switch;       /* GtkSwitch                       */
    GtkWidget      *LabelWidget;  /* GtkLabel ou NULL                */
    GtkCssProvider *Css;

    gchar          *Id;

    gchar          *LabelTexte;
    SwitchLabelPos  LabelPosition;
    gboolean        Actif;

    gint            Largeur;
    gint            Hauteur;

    gchar          *CouleurOn;
    gchar          *CouleurOff;
    gchar          *CouleurCurseur;
    gchar          *CouleurLabel;
    TextStyle      *StyleTexte;

    Layout         *lay;

} SwitchButton;

/* ── Création / Destruction ─────────────────────────────────── */
SwitchButton* Creer_SwitchButton   (const gchar *id);
void          Construire_SwitchButton(SwitchButton *sw);
void          Detruire_SwitchButton  (SwitchButton *sw);

/* ── Configuration ──────────────────────────────────────────── */
void Set_SwitchButton_Label (SwitchButton *sw, const gchar *texte,
                                                SwitchLabelPos position);
void Set_SwitchButton_Actif (SwitchButton *sw, gboolean actif);
void Set_SwitchButton_Taille(SwitchButton *sw, gint largeur, gint hauteur);

/* ── Action ─────────────────────────────────────────────────── */
void Set_SwitchButton_Action(SwitchButton *sw, const gchar *nom_action);

/* ── État ───────────────────────────────────────────────────── */
gboolean Get_SwitchButton_Actif(SwitchButton *sw);

/* ── Style ──────────────────────────────────────────────────── */
void Set_SwitchButton_CouleurOn   (SwitchButton *sw, const gchar *couleur);
void Set_SwitchButton_CouleurOff  (SwitchButton *sw, const gchar *couleur);
void Set_SwitchButton_CouleurLabel(SwitchButton *sw, const gchar *couleur);

/* ── Intégration ────────────────────────────────────────────── */
void       Attacher_SwitchButton_Box(SwitchButton *sw, GtkWidget *box);
GtkWidget* Get_SwitchButton_Widget  (SwitchButton *sw);

#endif /* SWITCHBUTTON_H_INCLUDED */
