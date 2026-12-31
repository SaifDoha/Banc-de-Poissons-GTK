#ifndef SOUSMENU_H_INCLUDED
#define SOUSMENU_H_INCLUDED

#include <gtk/gtk.h>
#include "textstyle.h"
#include "layout.h"

/* ── Valeurs par défaut ─────────────────────────────────────── */
#define SOUSMENU_COULEUR_FOND         "#ffffff"
#define SOUSMENU_COULEUR_TEXTE        "#222222"
#define SOUSMENU_COULEUR_FOND_SURVOL  "#3a7bd5"
#define SOUSMENU_COULEUR_TEXTE_SURVOL "#ffffff"
#define SOUSMENU_LARGEUR_HORIZ_DEF    300   /* largeur visible par défaut (px) */

/* ── Mode d'affichage des items ─────────────────────────────── */
typedef enum {
    SOUSMENU_MODE_VERTI  = 0,   /* items empilés (défaut)        */
    SOUSMENU_MODE_HORIZ  = 1,   /* items côte à côte + scroll    */
} SousMenuMode;

/* ── Direction de déroulement ───────────────────────────────── */
typedef enum {
    SOUSMENU_VERS_BAS    = 0,
    SOUSMENU_VERS_HAUT   = 1,
    SOUSMENU_VERS_DROITE = 2,
    SOUSMENU_VERS_GAUCHE = 3,
} SousMenuDirection;

/* ── Macros mode horizontal / vertical ──────────────────────── */
/*
 * SM_MODE_HORIZ(sm)  - items affichés côte à côte avec défilement
 * SM_MODE_VERTI(sm)  - items empilés (comportement normal)
 *
 * A appeler AVANT Ajouter_Item_SousMenu().
 */
#define SM_MODE_HORIZ(sm)  Set_SousMenu_Mode(sm, SOUSMENU_MODE_HORIZ)
#define SM_MODE_VERTI(sm)  Set_SousMenu_Mode(sm, SOUSMENU_MODE_VERTI)

/* ── Largeur de la fenêtre de défilement horizontale ────────── */
/*
 * SM_LARGEUR_HORIZ(sm, px) : fixe la largeur visible du panneau
 * de défilement en mode HORIZ (défaut : 300 px).
 *
 * Exemple :
 *   SM_MODE_HORIZ(sm);
 *   SM_LARGEUR_HORIZ(sm, 500);
 */
#define SM_LARGEUR_HORIZ(sm, px)  Set_SousMenu_LargeurHoriz(sm, px)

/* ── Contrôle du défilement (scroll) ───────────────────────── */
#define SM_SCROLL_VERTI_OFF(sm)  Set_SousMenu_Scroll_Verti(sm, FALSE)
#define SM_SCROLL_VERTI_ON(sm)   Set_SousMenu_Scroll_Verti(sm, TRUE)
#define SM_SCROLL_HORIZ_OFF(sm)  Set_SousMenu_Scroll_Horiz(sm, FALSE)
#define SM_SCROLL_HORIZ_ON(sm)   Set_SousMenu_Scroll_Horiz(sm, TRUE)
#define SM_SCROLL_OFF(sm)        do { SM_SCROLL_VERTI_OFF(sm); \
                                      SM_SCROLL_HORIZ_OFF(sm); } while(0)
#define SM_SCROLL_ON(sm)         do { SM_SCROLL_VERTI_ON(sm);  \
                                      SM_SCROLL_HORIZ_ON(sm);  } while(0)

/* ── Macros de direction (déroulement) ──────────────────────── */
#define SM_DEROULER_BAS(sm)    Set_SousMenu_Direction(sm, SOUSMENU_VERS_BAS)
#define SM_DEROULER_HAUT(sm)   Set_SousMenu_Direction(sm, SOUSMENU_VERS_HAUT)
#define SM_DEROULER_DROITE(sm) Set_SousMenu_Direction(sm, SOUSMENU_VERS_DROITE)
#define SM_DEROULER_GAUCHE(sm) Set_SousMenu_Direction(sm, SOUSMENU_VERS_GAUCHE)

/* ── Alias courts ───────────────────────────────────────────── */
#define SM_BAS    SOUSMENU_VERS_BAS
#define SM_HAUT   SOUSMENU_VERS_HAUT
#define SM_DROITE SOUSMENU_VERS_DROITE
#define SM_GAUCHE SOUSMENU_VERS_GAUCHE
#define Set_SousMenu_Defilement(sm, dir) Set_SousMenu_Direction(sm, dir)

/* ============================================================
   Structure SousMenu
   ============================================================ */
typedef struct _SousMenu {

    /* GTK interne */
    GtkWidget      *Widget;    /* GtkMenu (popup)                          */
    GtkWidget      *Entree;    /* GtkMenuItem titre dans parent            */
    GtkWidget      *Barre;     /* GtkBox horiz (mode HORIZ)                */
    GtkWidget      *ScrollWin; /* GtkScrolledWindow autour de Barre        */
    GtkCssProvider *Css;

    /* Identification */
    gchar          *Id;
    gchar          *Titre;

    /* Items */
    GList          *Items;

    /* Mode d'affichage */
    SousMenuMode    Mode;

    /* Direction */
    SousMenuDirection Direction;

    /* Contrôle du défilement (mode VERTI) */
    gboolean        ScrollVerti;
    gboolean        ScrollHoriz;

    /* Largeur visible du panneau de défilement horizontal */
    gint            LargeurHoriz;

    /* Style */
    gchar          *CouleurFond;
    gchar          *CouleurTexte;
    gchar          *CouleurFondSurvol;
    gchar          *CouleurTexteSurvol;
    TextStyle      *StyleTexte;

    /* Mise en page */
    Layout         *lay;

} SousMenu;

/* ── Création / Destruction ─────────────────────────────────── */
SousMenu* Creer_SousMenu     (const gchar *id, const gchar *titre);
void      Construire_SousMenu(SousMenu *sm);
void      Detruire_SousMenu  (SousMenu *sm);
void      Vider_Items_SousMenu(SousMenu *sm);

/* ── Ajout d'items ──────────────────────────────────────────── */
void Ajouter_Item_SousMenu    (SousMenu *sm, const gchar *id,
                                const gchar *label,
                                GCallback cb, gpointer data);
void Ajouter_Item_SousMenu_Nom(SousMenu *sm, const gchar *id,
                                const gchar *label,
                                const gchar *action_nom,
                                gpointer data);
void Ajouter_Item_SousMenu_Espece (SousMenu *sm, const gchar *id,
                                   const gchar *nom,
                                   const gchar *chemin_image,
                                   const gchar *couleur_fond,
                                   GCallback cb, gpointer data);
void Ajouter_Sep_SousMenu     (SousMenu *sm);
void Ajouter_Lien_SousMenu    (SousMenu *sm, const gchar *id,
                                const gchar *label,
                                GtkWidget *fenetre_cible);

/* ── Ajout d'un sous-menu imbriqué ─────────────────────────── */
void Ajouter_SousMenu_SousMenu(SousMenu *parent, SousMenu *enfant);

/* ── Mode d'affichage ───────────────────────────────────────── */
void Set_SousMenu_Mode        (SousMenu *sm, SousMenuMode mode);
void Set_SousMenu_LargeurHoriz(SousMenu *sm, gint largeur_px);

/* ── Direction ──────────────────────────────────────────────── */
void Set_SousMenu_Direction(SousMenu *sm, SousMenuDirection direction);

/* ── Contrôle du défilement ─────────────────────────────────── */
void Set_SousMenu_Scroll_Verti(SousMenu *sm, gboolean actif);
void Set_SousMenu_Scroll_Horiz(SousMenu *sm, gboolean actif);

/* ── Style ──────────────────────────────────────────────────── */
void Set_SousMenu_CouleurFond   (SousMenu *sm, const gchar *couleur);
void Set_SousMenu_CouleurTexte  (SousMenu *sm, const gchar *couleur);
void Set_SousMenu_CouleurSurvol (SousMenu *sm, const gchar *couleur);
void Set_SousMenu_StyleTexte    (SousMenu *sm, TextStyle   *style);

/* ── Accesseurs ─────────────────────────────────────────────── */
GtkWidget* Get_SousMenu_Widget(SousMenu *sm);
GtkWidget* Get_SousMenu_Entree(SousMenu *sm);

#endif /* SOUSMENU_H_INCLUDED */
