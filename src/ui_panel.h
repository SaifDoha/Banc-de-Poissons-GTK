#ifndef UI_PANEL_H
#define UI_PANEL_H

#include <gtk/gtk.h>
#include "structures.h"

/* Forward declaration pour éviter l'include circulaire */
typedef struct _SousMenu SousMenu;

/* Widgets globaux du panneau */
extern GtkWidget *g_panel_list;       /* GtkListBox des bandes         */
extern GtkWidget *g_panel_window;     /* GtkScrolledWindow du panneau  */

/* Initialise et construit le panneau latéral.
   Retourne le widget racine à insérer dans la fenêtre principale.    */
GtkWidget *ui_panel_creer(void);

/* Rafraîchit la liste des bandes (à appeler après chaque tick).      */
void ui_panel_rafraichir(void);

/* ── Dialogue : ajouter un groupe ─────────────────────────────────── */
void ui_dialog_ajouter_groupe(GtkWidget *parent);

/* ── Dialogue : statistiques ──────────────────────────────────────── */
void ui_dialog_stats(GtkWidget *parent);

/* ── Dialogue : vider avec confirmation ──────────────────────────── */
void ui_dialog_vider(GtkWidget *parent);

/* ── Popup contextuel (clic sur canvas) ──────────────────────────── */
void ui_popup_bande(GtkWidget *parent, Bande *b, double cx, double cy);

/* ── Indicateur fusion chef ───────────────────────────────────────── */
void ui_fusion_notifier (Bande *gagnante, Bande *perdante);
const char *ui_fusion_get_msg(void);   /* NULL si pas de message actif */

/* ── Signal row-activated (appeler après avoir la fenêtre) ───────── */
void ui_panel_connecter_signaux(GtkWidget *parent);

/* ── Nouvelle espèce (dialogue) ───────────────────────────────────── */
void ui_dialog_nouvelle_espece(GtkWidget *parent);

/* ── Référence vers le sous-menu types (pour ajout dynamique) ──────── */
void ui_panel_set_menu_types(struct _SousMenu *sm);
void ui_panel_sync_types(void);
void ui_panel_reconstruire_menu_types(void);
void ui_panel_reconstruire_onglets(void);

#endif /* UI_PANEL_H */
