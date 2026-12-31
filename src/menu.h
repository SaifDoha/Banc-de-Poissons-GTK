#ifndef MENU_H_INCLUDED
#define MENU_H_INCLUDED

#include <gtk/gtk.h>
#include "sousmenu.h"
#include "textstyle.h"
#include "layout.h"

/* ── Valeurs par défaut ─────────────────────────────────────── */
#define MENU_COULEUR_FOND         "#65a7cf"
#define MENU_COULEUR_TEXTE        "#ffffff"
#define MENU_COULEUR_FOND_SURVOL  "#1e90ff"
#define MENU_COULEUR_TEXTE_SURVOL "#ffffff"
#define MENU_COULEUR_ACTIF        "#00c896"
#define MENU_COULEUR_TEXTE_ACTIF  "#ffffff"
#define MENU_TAILLE_BARRE_HORIZ    38
#define MENU_TAILLE_BARRE_VERTI   200

/* ── Orientation ────────────────────────────────────────────── */
typedef enum {
    MENU_HORIZONTAL = 0,
    MENU_VERTICAL   = 1,
} MenuOrientation;

/* ── Position dans la fenêtre ───────────────────────────────── */
typedef enum {
    MENU_EN_HAUT  = 0,
    MENU_EN_BAS   = 1,
    MENU_A_GAUCHE = 2,
    MENU_A_DROITE = 3,
} MenuPosition;

/* ── Macros combinées ───────────────────────────────────────── */
#define MENU_NAVBAR(m) \
    do { Set_Menu_Orientation(m, MENU_HORIZONTAL); \
         Set_Menu_Position   (m, MENU_EN_HAUT);    } while(0)

#define MENU_BOTTOMBAR(m) \
    do { Set_Menu_Orientation(m, MENU_HORIZONTAL); \
         Set_Menu_Position   (m, MENU_EN_BAS);     } while(0)

#define MENU_SIDEBAR_GAUCHE(m) \
    do { Set_Menu_Orientation(m, MENU_VERTICAL); \
         Set_Menu_Position   (m, MENU_A_GAUCHE); } while(0)

#define MENU_SIDEBAR_DROITE(m) \
    do { Set_Menu_Orientation(m, MENU_VERTICAL); \
         Set_Menu_Position   (m, MENU_A_DROITE); } while(0)

/* ============================================================
   Structure BarreMenu
   NOTE : on utilise "BarreMenu" en interne pour éviter le
   conflit avec le type GMenu / Menu défini par GIO sur Windows.
   Le typedef "Menu" ci-dessous permet d'écrire Menu* partout
   dans le code utilisateur sans rien changer.
   ============================================================ */
typedef struct {
    GtkWidget      *Widget;
    GtkCssProvider *Css;
    gchar          *Id;
    GList          *SousMenus;
    gint            NbSousMenus;
    MenuOrientation  Orientation;
    MenuPosition     Position;
    gint             TailleBarre;
    gchar           *IdActif;
    gchar          *CouleurFond;
    gchar          *CouleurTexte;
    gchar          *CouleurFondSurvol;
    gchar          *CouleurTexteSurvol;
    gchar          *CouleurActif;
    gchar          *CouleurTexteActif;
    TextStyle      *StyleTexte;
    Layout         *lay;
} BarreMenu;

/* Alias transparent — rien à changer dans le code existant */
typedef BarreMenu Menu;

/* ── Création / Destruction ─────────────────────────────────── */
Menu* Creer_Menu    (const gchar *id);
void  Construire_Menu(Menu *m);
void  Detruire_Menu  (Menu *m);

/* ── Ajout de sous-menus ────────────────────────────────────── */
void Ajouter_SousMenu_Menu(Menu *m, SousMenu *sm);

/* ── Configuration ──────────────────────────────────────────── */
void Set_Menu_Orientation (Menu *m, MenuOrientation orientation);
void Set_Menu_Position    (Menu *m, MenuPosition    position);
void Set_Menu_TailleBarre (Menu *m, gint            taille);

/* ── Item actif ─────────────────────────────────────────────── */
void         Set_Menu_Actif(Menu *m, const gchar *id);
const gchar* Get_Menu_Actif(Menu *m);

/* ── Style ──────────────────────────────────────────────────── */
void Set_Menu_CouleurFond      (Menu *m, const gchar *couleur);
void Set_Menu_CouleurTexte     (Menu *m, const gchar *couleur);
void Set_Menu_CouleurSurvol    (Menu *m, const gchar *couleur);
void Set_Menu_CouleurActif     (Menu *m, const gchar *couleur);
void Set_Menu_StyleTexte       (Menu *m, TextStyle   *style);

/* ── Intégration ────────────────────────────────────────────── */
void       Attacher_Menu_Box(Menu *m, GtkWidget *box);
GtkWidget* Get_Menu_Widget  (Menu *m);

#endif /* MENU_H_INCLUDED */
