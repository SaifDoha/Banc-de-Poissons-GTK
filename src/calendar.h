#ifndef CALENDAR_H_INCLUDED
#define CALENDAR_H_INCLUDED

#include <gtk/gtk.h>
#include <time.h>

/* ── Valeurs par défaut ─────────────────────────────────────── */
#define CALENDAR_LARGEUR_DEFAUT      800
#define CALENDAR_HAUTEUR_DEFAUT      650

#define CALENDAR_LARGEUR_CASE        100
#define CALENDAR_HAUTEUR_CASE         80

#define CALENDAR_COULEUR_AUJOURD_HUI "#FF6B6B"
#define CALENDAR_COULEUR_WEEKEND     "#888888"
#define CALENDAR_COULEUR_FERIE       "#2E8B57"

#define CALENDAR_ANNEE_MIN           1900
#define CALENDAR_ANNEE_MAX           2100

#define CALENDAR_FORMAT_DATE         "%02d/%02d/%04d"

#define CALENDAR_ICONE_ENTREE        "x-office-calendar"
#define CALENDAR_TOOLTIP_ICONE       "Choisir une date"

/* ── Callback ───────────────────────────────────────────────── */
typedef struct _Calendar Calendar;
typedef void (*CalendarCallback)(Calendar *c, const gchar *date, gpointer data);

/* ============================================================
   Structure Calendar
   ============================================================ */
struct _Calendar {

   GtkWidget *Window;
GtkWidget *Widget;
GtkWidget *Frame;

    GtkWidget      *Grille;
    GtkWidget      *ComboMois;
    GtkWidget      *SpinAnnee;

    GtkWidget      *BoutonJours[42];

    GtkWidget      *LabelInfo;

    GtkCssProvider *CssJours[42];

    GtkWidget        *CibleWidget;

    CalendarCallback  Callback;
    gpointer          CallbackData;

    int  Mois, Annee;

    int  AujourdD;
    int  AujourdM;
    int  AujourdY;

    int  SelD;
    int  SelM;
    int  SelY;

    int  ModeIntegre;
};

/* ── Création / Destruction ─────────────────────────────────── */

Calendar *Creer_Calendar(void);

Calendar *Creer_Calendar_Integre(
    GtkWidget *parent,
    CalendarCallback cb,
    gpointer data
);

void Detruire_Calendar(Calendar *c);

/* ── Taille ─────────────────────────────────────────────────── */

void Calendar_Set_Size(Calendar *c, int largeur, int hauteur);

/* ── Navigation ─────────────────────────────────────────────── */

void Afficher_Calendar(Calendar *c, int mois, int annee);

void Calendar_Mois_Suivant(Calendar *c);

void Calendar_Mois_Precedent(Calendar *c);

/* ── Résultat ───────────────────────────────────────────────── */

void Get_Calendar_Date(Calendar *c, int *j, int *m, int *a);

/* ── Liaison popup ↔ Widget ─────────────────────────────────── */

void Attacher_Calendar_Entree(
    Calendar *c,
    GtkWidget *cible,
    CalendarCallback cb,
    gpointer data
);
Calendar *Creer_Calendar_Integre(
    GtkWidget *parent,
    CalendarCallback cb,
    gpointer data
);

#endif
