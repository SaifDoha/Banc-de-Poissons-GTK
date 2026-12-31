#ifndef HEADERBAR_H_INCLUDED
#define HEADERBAR_H_INCLUDED

#include <gtk/gtk.h>
#include "textstyle.h"
#include "layout.h"

/* ============================================================
   Constantes & Icônes
   ============================================================ */

/* Icônes symboliques standards GTK */
#define ICON_RETOUR           "go-previous-symbolic"
#define ICON_SUIVANT          "go-next-symbolic"
#define ICON_HOME             "go-home-symbolic"
#define ICON_CHERCHER         "system-search-symbolic"
#define ICON_SUPPRIMER        "edit-delete-symbolic"
#define ICON_THEME            "display-brightness-symbolic"

/* Valeurs par défaut */
#define HEADERBAR_HEIGHT_DEFAULT  46
#define HEADERBAR_BG_DEFAULT      "white"

typedef enum {
    ICON_GAUCHE,
    ICON_DROITE
} IconPosition;

/* ============================================================
   Structure HeaderBar
   ============================================================ */
typedef struct {
    GtkWidget      *Widget;
    GtkCssProvider *Css;

    gchar          *Id;
    gchar          *Titre;
    gchar          *SousTitre;
    TextStyle      *TitleStyle;

    gint            Height;
    gchar          *BgColor;
    gchar          *Icon;          /* chemin de l'icône                        */
    GtkWidget      *IconWidget;    /* GtkImage affiché dans la barre           */
    Layout         *lay;

    GtkWidget      *Stack;
    GtkWidget      *SearchBar;

    gboolean        Toggle_Min;
    gboolean        Toggle_Max;
    gboolean        Toggle_Close;

} HeaderBar;

/* ── Création / Destruction ─────────────────────────────── */
HeaderBar* Creer_HeaderBar    (const gchar *id, const gchar *titre);
void       Detruire_HeaderBar (HeaderBar *hb);

/* ── Contenu textuel ────────────────────────────────────── */
void Set_HeaderBar_Titre      (HeaderBar *hb, const gchar *titre);
void Set_HeaderBar_SousTitre  (HeaderBar *hb, const gchar *sous_titre);
void Set_HeaderBar_TitleStyle (HeaderBar *hb, TextStyle *ts);

/* ── Apparence ──────────────────────────────────────────── */
void Set_HeaderBar_BgColor    (HeaderBar *hb, const gchar *color);
void Set_HeaderBar_Height     (HeaderBar *hb, gint height);
void Set_HeaderBar_Toggles    (HeaderBar *hb, gboolean min, gboolean max, gboolean close);

/*
 * Set_HeaderBar_Icon
 * ──────────────────────────────────────────────────────
 * Affiche l'image dans la barre ET l'applique comme
 * icône de la fenêtre (barre des tâches / taskbar).
 *
 * taille → taille en pixels de l'image dans la barre
 *          (0 = taille par défaut : 28px)
 *
 * Exemple :
 *   Set_HeaderBar_Icon(HB, "mon_image.png", 32);
 */
void Set_HeaderBar_Icon       (HeaderBar *hb, const gchar *icon_path, gint taille );//32

/* ── Liaisons de widgets ────────────────────────────────── */
void Set_HeaderBar_Stack      (HeaderBar *hb, GtkWidget *stack);
void Set_HeaderBar_SearchBar  (HeaderBar *hb, GtkWidget *search_bar);

/* ── Boutons ────────────────────────────────────────────── */
void HeaderBar_Add_Button     (HeaderBar *hb, const gchar *icon_name, IconPosition position);

/* ── Application + Affichage ───────────────────────────── */
void Appliquer_HeaderBar_Style (HeaderBar *hb);
void Afficher_HeaderBar        (HeaderBar *hb);

#endif /* HEADERBAR_H_INCLUDED */
