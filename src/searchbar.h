#ifndef SEARCHBAR_H_INCLUDED
#define SEARCHBAR_H_INCLUDED

#include <gtk/gtk.h>
#include "textstyle.h"
#include "layout.h"

/* ── Valeurs par défaut ─────────────────────────────────────── */
#define SEARCH_COULEUR_FOND       "#ffffff"
#define SEARCH_COULEUR_TEXTE      "#222222"
#define SEARCH_COULEUR_FOND_FOCUS "#eaf4fb"
#define SEARCH_COULEUR_BORDURE    "#3498db"
#define SEARCH_LARGEUR_DEFAUT      300
#define SEARCH_HAUTEUR_DEFAUT       36
#define SEARCH_RAYON_DEFAUT          6

/* ============================================================
   Structure SearchBar
   ============================================================ */
typedef struct {

    GtkWidget      *Widget;    /* GtkBox conteneur        */
    GtkWidget      *Entree;    /* GtkSearchEntry          */
    GtkCssProvider *Css;

    gchar          *Id;
    gchar          *Placeholder;

    gint            Largeur;
    gint            Hauteur;

    GtkWidget      *Conteneur; /* cible du filtre en temps réel */

    gchar          *CouleurFond;
    gchar          *CouleurTexte;
    gchar          *CouleurBordure;
    gint            RayonBordure;

    TextStyle      *StyleTexte;
    Layout         *lay;

} SearchBar;

/* ── Création / Destruction ─────────────────────────────────── */
SearchBar* Creer_SearchBar   (const gchar *id);
void       Construire_SearchBar(SearchBar *sb);
void       Detruire_SearchBar  (SearchBar *sb);

/* ── Configuration ──────────────────────────────────────────── */
void Set_SearchBar_Placeholder(SearchBar *sb, const gchar *texte);
void Set_SearchBar_Taille     (SearchBar *sb, gint largeur, gint hauteur);
void Set_SearchBar_Conteneur  (SearchBar *sb, GtkWidget *conteneur);

/* ── Texte saisi ────────────────────────────────────────────── */
const gchar* Get_SearchBar_Texte(SearchBar *sb);
void         Vider_SearchBar    (SearchBar *sb);

/* ── Style ──────────────────────────────────────────────────── */
void Set_SearchBar_CouleurFond   (SearchBar *sb, const gchar *couleur);
void Set_SearchBar_CouleurTexte  (SearchBar *sb, const gchar *couleur);
void Set_SearchBar_CouleurBordure(SearchBar *sb, const gchar *couleur);
void Set_SearchBar_RayonBordure  (SearchBar *sb, gint rayon);

/* ── Intégration ────────────────────────────────────────────── */
void Attacher_SearchBar_Box(SearchBar *sb, GtkWidget *box);

#endif /* SEARCHBAR_H_INCLUDED */