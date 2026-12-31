#ifndef DATEPICKER_H_INCLUDED
#define DATEPICKER_H_INCLUDED

#include <gtk/gtk.h>

/* ── Valeurs par défaut ─────────────────────────────────── */
#define DATEPICKER_BG_DEFAULT        "#ffffff"
#define DATEPICKER_BORDER_DEFAULT    "#cccccc"
#define DATEPICKER_TITRE_DEFAULT     "Choix de date"

/* ═══════════════════════════════════════════════════════════
   Structure DatePicker
   ═══════════════════════════════════════════════════════════ */
typedef struct {
    GtkWidget  *Widget;       /* Conteneur principal (Frame)     */
    GtkWidget  *SpinJour;     /* GtkSpinButton  1 – 31           */
    GtkWidget  *SpinMois;     /* GtkSpinButton  1 – 12           */
    GtkWidget  *SpinAnnee;    /* GtkSpinButton  1900 – 2100      */
    gchar      *Id;
    gchar      *Titre;        /* Titre du cadre                  */
    gchar      *BgColor;
    gchar      *BorderColor;
} DatePicker;

/* ── Création ───────────────────────────────────────────── */
DatePicker* Creer_DatePicker  (const gchar *id);

/* ── Configuration ──────────────────────────────────────── */
void Set_DatePicker_Titre       (DatePicker *dp, const gchar *titre);
void Set_DatePicker_BgColor     (DatePicker *dp, const gchar *color);
void Set_DatePicker_BorderColor (DatePicker *dp, const gchar *color);

/*
 * Set_DatePicker_Size
 * ──────────────────────────────────────────────────────
 * Fixe la taille du widget. Passer -1 pour conserver
 * la valeur actuelle sur un axe.
 *
 * Exemple :
 *   Set_DatePicker_Size(dp, 320, -1);  // largeur fixe, hauteur auto
 */
void Set_DatePicker_Size        (DatePicker *dp, gint largeur, gint hauteur);

/* ── Valeur ─────────────────────────────────────────────── */
void Set_DatePicker_Jour   (DatePicker *dp, gint jour);
void Set_DatePicker_Mois   (DatePicker *dp, gint mois);
void Set_DatePicker_Annee  (DatePicker *dp, gint annee);

gint Get_DatePicker_Jour   (DatePicker *dp);
gint Get_DatePicker_Mois   (DatePicker *dp);
gint Get_DatePicker_Annee  (DatePicker *dp);

/* Retourne "JJ/MM/AAAA" — libérer avec g_free() */
gchar* Get_DatePicker_Texte (DatePicker *dp);

/* ── Affichage ──────────────────────────────────────────── */
void Appliquer_DatePicker_Style (DatePicker *dp);

#endif /* DATEPICKER_H_INCLUDED */
