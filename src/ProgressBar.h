#ifndef PROGRESSBAR_H
#define PROGRESSBAR_H

#include <gtk/gtk.h>

/* ============================================================
   Macros de controle
   ============================================================ */
#define VITESSE_FLUIDE   10
#define VITESSE_STANDARD 50
#define VITESSE_LENTE    100
#define PAS_ANIMATION    0.01

/* ============================================================
   Types de barre
   ============================================================ */
typedef enum {
    PROGRESSBAR_HORIZONTAL = 0,
    PROGRESSBAR_VERTICAL,
    PROGRESSBAR_PULSE
} ProgressBarType;

/* ============================================================
   Enumeration des actions finales
   ============================================================ */
typedef enum {
    ACTION_AUCUNE = 0,
    ACTION_QUITTER,
    ACTION_MESSAGE,
    ACTION_FERMER_FENETRE,
    ACTION_AFFICHER_WIDGET,
    ACTION_CHANGER_FENETRE
} TypeAction;

/* ============================================================
   Structure pour la transition de fenetre
   ============================================================ */
typedef struct {
    gpointer FenetreActuelle;
    gpointer FenetreSuivante;
} TransitionFenetre;

/* ============================================================
   Structure principale
   ============================================================ */
typedef struct {
    GtkWidget        *Widget;
    GtkCssProvider   *Provider;
    gchar            *Id;
    gdouble           Valeur;
    TypeAction        ActionFinale;
    gpointer          Target;
    ProgressBarType   Type;
    gint              Width;
    gint              Height;
    guint             TimerAnim;
} ProgressBar;

/* ── Cycle de vie ───────────────────────────────────────── */
ProgressBar* Creer_ProgressBar    (const gchar *id);
void         Detruire_ProgressBar (ProgressBar *p);

/* ── Type et taille ─────────────────────────────────────── */
void Set_ProgressBar_Type (ProgressBar *p, ProgressBarType type);
void Set_ProgressBar_Size (ProgressBar *p, gint width, gint height);

/* ── Controle ───────────────────────────────────────────── */
void Set_ProgressBar_Value  (ProgressBar *p, gdouble val);
void Set_ProgressBar_Action (ProgressBar *p, TypeAction action, gpointer target);
void Pulse_ProgressBar      (ProgressBar *p);
void Animer_ProgressBar     (ProgressBar *p, guint vitesse_ms);

/* ── Affichage / Style ──────────────────────────────────── */
void Set_ProgressBar_Text      (ProgressBar *p, const gchar *text);
void Set_ProgressBar_ShowText  (ProgressBar *p, gboolean show);
void Set_ProgressBar_Color     (ProgressBar *p, const gchar *bar_color,
                                                 const gchar *bg_color);
void Appliquer_ProgressBar_Style (ProgressBar *p);

#endif /* PROGRESSBAR_H */