#ifndef DROPBUTTON_H_INCLUDED
#define DROPBUTTON_H_INCLUDED

#include <gtk/gtk.h>

/* ── Valeurs par défaut ─────────────────────────────────── */
#define DROPBUTTON_BG_DEFAULT      "#f0f0f0"
#define DROPBUTTON_FG_DEFAULT      "#333333"
#define DROPBUTTON_BORDER_DEFAULT  "#bbbbbb"
#define DROPBUTTON_WIDTH_DEFAULT   180
#define DROPBUTTON_HEIGHT_DEFAULT  34

/* ═══════════════════════════════════════════════════════════
   Structure DropButton
   ═══════════════════════════════════════════════════════════ */
typedef struct {
    GtkWidget  *Widget;       /* Conteneur principal (HBox)      */
    GtkWidget  *Combo;        /* GtkComboBoxText interne         */
    gchar      *Id;
    gchar      *Label;        /* Texte par défaut affiché        */
    gchar      *BgColor;
    gchar      *FgColor;
    gchar      *BorderColor;
    gint        Largeur;
    gint        Hauteur;
} DropButton;

/* ── Création ───────────────────────────────────────────── */
DropButton* Creer_DropButton (const gchar *id, const gchar *label);

/* ── Configuration ──────────────────────────────────────── */
void Set_DropButton_BgColor     (DropButton *db, const gchar *color);
void Set_DropButton_FgColor     (DropButton *db, const gchar *color);
void Set_DropButton_BorderColor (DropButton *db, const gchar *color);
void Set_DropButton_Size        (DropButton *db, gint largeur, gint hauteur);

/* ── Gestion des items ──────────────────────────────────── */
void        DropButton_Ajouter_Item   (DropButton *db, const gchar *item);
void        DropButton_Vider          (DropButton *db);
void        DropButton_Supprimer_Item (DropButton *db, gint index);

/* ── Valeur ─────────────────────────────────────────────── */
/* Retourne le texte sélectionné — libérer avec g_free() */
gchar*      Get_DropButton_Valeur     (DropButton *db);
gint        Get_DropButton_Index      (DropButton *db);
void        Set_DropButton_Index      (DropButton *db, gint index);

/* ── Callback sur changement de sélection ───────────────── */
/*
 * Exemple :
 *   void on_choix(const gchar *valeur, gpointer data) {
 *       g_print("Choisi : %s\n", valeur);
 *   }
 *   Set_DropButton_OnChange(db, on_choix, NULL);
 */
typedef void (*DropButtonCallback)(const gchar *valeur, gpointer data);
void Set_DropButton_OnChange (DropButton *db,
                              DropButtonCallback callback,
                              gpointer data);

/* ── Affichage ──────────────────────────────────────────── */
void Appliquer_DropButton_Style (DropButton *db);

#endif /* DROPBUTTON_H_INCLUDED */
