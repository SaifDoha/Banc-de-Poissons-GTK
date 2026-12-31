#ifndef TOOLBAR_H_INCLUDED
#define TOOLBAR_H_INCLUDED

#include <gtk/gtk.h>

/* --- Style des boutons --- */
#define TOOLBAR_ICONES_SEUL  0
#define TOOLBAR_TEXTE_SEUL   1
#define TOOLBAR_ICONE_TEXTE  2
#define TOOLBAR_ICONE_COTE   3

/* --- Orientation --- */
#define TOOLBAR_HORIZ        0
#define TOOLBAR_VERT         1

/* --- Icônes --- */
#ifndef ICON_HOME
#define ICON_HOME      "go-home-symbolic"
#define ICON_RETOUR    "go-previous-symbolic"
#define ICON_SUIVANT   "go-next-symbolic"
#endif
#ifndef ICON_CHERCHER
#define ICON_CHERCHER  "system-search-symbolic"
#endif
#define ICON_SAUVER    "document-save-symbolic"
#define ICON_SETTINGS  "emblem-system-symbolic"
#define ICON_USER      "avatar-default-symbolic"
#define ICON_EDITER    "document-edit-symbolic"
#define ICON_QUITTER   "application-exit-symbolic"
#define ICON_REFRESH   "view-refresh-symbolic"
#define ICON_AJOUTER   "list-add-symbolic"
#define ICON_IMPRIMER  "document-print-symbolic"

/* --- Type callback --- */
typedef void (*ToolbarAction)(void *data);

/* ============================================================
   Structure Toolbar
   ============================================================ */
typedef struct {

    /* GTK interne */
    GtkWidget      *Widget;
    GtkCssProvider *Css;

    /* Identification */
    gchar          *Id;

    /* Configuration */
    int             Style;
    int             Orientation;

    /* Apparence */
    gchar          *ColorBg;

    /* Références pour les actions intégrées */
    GtkWidget      *ParentWindow;  /* fenêtre parente pour les dialogues */
    GtkWidget      *TextView;      /* zone de texte liée                 */

} Toolbar;

/* ── Création / Destruction ─────────────────────────────── */
Toolbar* Creer_Toolbar    (const gchar *id);
void     Detruire_Toolbar (Toolbar *tb);

/* ── Liaisons ───────────────────────────────────────────── */
void Set_Toolbar_ParentWindow (Toolbar *tb, GtkWidget *window);
void Set_Toolbar_TextView     (Toolbar *tb, GtkWidget *textview); // seulement si tu utilises Ouvrir/Sauver

/* ── Ajout d'éléments ───────────────────────────────────── */
void Toolbar_Ajouter_Bouton     (Toolbar *tb,
                                  const gchar *id,
                                  const gchar *label,
                                  const gchar *icon_name,
                                  ToolbarAction action,
                                  void *data,
                                  const gchar *tooltip);
void Toolbar_Ajouter_Separateur (Toolbar *tb);

/* ── Boutons intégrés prêts à l'emploi ─────────────────── */
void Toolbar_Ajouter_Nouveau    (Toolbar *tb);
void Toolbar_Ajouter_Ouvrir     (Toolbar *tb);
void Toolbar_Ajouter_Sauver     (Toolbar *tb);
void Toolbar_Ajouter_Imprimer   (Toolbar *tb);
void Toolbar_Ajouter_Chercher   (Toolbar *tb);
void Toolbar_Ajouter_Quitter    (Toolbar *tb);

/* ── Configuration ──────────────────────────────────────── */
void Set_Toolbar_Style        (Toolbar *tb, int style);
void Set_Toolbar_Orientation  (Toolbar *tb, int orientation);
void Set_Toolbar_BgColor      (Toolbar *tb, const gchar *color);
void Set_Toolbar_Bouton_Actif (Toolbar *tb, const gchar *id, gboolean actif);

/* ── Intégration ────────────────────────────────────────── */
void       Toolbar_Attacher_Box    (Toolbar *tb, GtkWidget *container);
GtkWidget* Get_Toolbar_Widget      (Toolbar *tb);
void       Appliquer_Toolbar_Style (Toolbar *tb);

/* ── Affichage rapide ───────────────────────────────────── */
/*
 * Afficher_ToolBar_Action
 * ────────────────────────────────────────────────────────
 * Ajoute les boutons souhaités en un seul appel.
 * La fenêtre parente est détectée AUTOMATIQUEMENT.
 * À appeler AVANT Appliquer_Toolbar_Style().
 *
 *  tb       → Toolbar créée avec Creer_Toolbar()
 *  fichier  → TRUE : Nouveau + Ouvrir + Sauvegarder
 *  imprimer → TRUE : Imprimer
 *  chercher → TRUE : Rechercher
 *  quitter  → TRUE : Quitter
 *
 * Exemple :
 *   Afficher_ToolBar_Action(t1, TRUE, TRUE, TRUE, TRUE);
 *   Appliquer_Toolbar_Style(t1);
 */
void Afficher_ToolBar_Action (Toolbar  *tb,
                               gboolean  fichier,
                               gboolean  imprimer,
                               gboolean  chercher,
                               gboolean  quitter);

#endif /* TOOLBAR_H_INCLUDED */
