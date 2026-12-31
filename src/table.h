#ifndef TABLE_H_INCLUDED
#define TABLE_H_INCLUDED

#include <gtk/gtk.h>
#include "textstyle.h"
#include "layout.h"

/*COL_TEXT Texte simple
COL_EDIT Texte éditable
COL_CHECK Case à cocher
COL_ICONI cône*/

/* ── Macro CRUD ─────────────────────────────────────────────── */
#define TABLE_CRUD(t) \
    Afficher_Barre_Actions(t, TRUE, TRUE, TRUE, TRUE)

/* ── Macro ligne ────────────────────────────────────────────── */
typedef struct {
    const gchar *cellules[64];
} TableRow;

#define TABLE_ROW(...) ((TableRow){{ __VA_ARGS__, NULL }})

/* ── Types de colonnes ──────────────────────────────────────── */
typedef enum {
    COL_TEXT  = 0,
    COL_EDIT  = 1,
    COL_CHECK = 2,
    COL_ICON  = 3,
} ColType;

/* ============================================================
   Structure Table
   ============================================================ */
typedef struct {

    /* GTK interne */
    GtkWidget      *Widget;        /* GtkBox verticale              */
    GtkWidget      *BarreActions;  /* GtkBox horizontale — boutons  */
    GtkWidget      *ScrollWindow;  /* GtkScrolledWindow             */
    GtkWidget      *VueTableau;    /* GtkTreeView                   */
    GtkListStore   *Modele;
    GtkCssProvider *Css;

    /* Boutons barre */
    GtkWidget      *BtnAjouter;
    GtkWidget      *BtnModifier;
    GtkWidget      *BtnSupprimer;
    GtkWidget      *BtnVider;

    /* Configuration */
    gchar          *Id;
    GList          *Colonnes;
    gint            NbColonnes;

    /* Style */
    TextStyle      *StyleEntete;
    TextStyle      *StyleCellule;
    gchar          *CouleurEntete;
    gchar          *CouleurZebra;
    gint            Largeur;
    gint            Hauteur;

    /* État */
    gboolean        BarreVisible;

} Table;

/* ── Création / Destruction ─────────────────────────────────── */
Table* Creer_Table    (const gchar *id);
void   Construire_Table(Table *t);
void   Detruire_Table  (Table *t);

/* ── Colonnes (avant Construire_Table) ──────────────────────── */
gint Ajouter_Colonne(Table *t, const gchar *titre, ColType type);

/* ── Barre d'actions (avant Construire_Table) ───────────────── */
void Afficher_Barre_Actions(Table *t,
                             gboolean ajouter,
                             gboolean modifier,
                             gboolean supprimer,
                             gboolean vider);

/* ── Lignes ─────────────────────────────────────────────────── */
gint Ajouter_Ligne  (Table *t, const TableRow *ligne);
void Supprimer_Ligne(Table *t, gint index);
void Vider_Table    (Table *t);

/* ── Actions CRUD ───────────────────────────────────────────── */
void Action_Ajouter  (Table *t);
void Action_Modifier (Table *t);
void Action_Supprimer(Table *t);
void Action_Vider    (Table *t);

/* ── Taille ─────────────────────────────────────────────────── */
void Set_Table_Taille(Table *t, gint largeur, gint hauteur);

/* ── Accesseurs ─────────────────────────────────────────────── */
GtkWidget* Get_Table_Widget            (Table *t);
gint       Get_Table_Ligne_Selectionnee(Table *t);

#endif /* TABLE_H_INCLUDED */
