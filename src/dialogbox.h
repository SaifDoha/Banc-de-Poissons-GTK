#ifndef DIALOGBOX_H_INCLUDED
#define DIALOGBOX_H_INCLUDED

#include <gtk/gtk.h>

/* ── Types ──────────────────────────────────────────────────── */
#define DIALOG_INFO      0
#define DIALOG_WARNING   1
#define DIALOG_ERREUR    2
#define DIALOG_QUESTION  3

/* ── Réponses ───────────────────────────────────────────────── */
#define DIALOG_OUI       1
#define DIALOG_NON       2
#define DIALOG_ANNULER   3
#define DIALOG_OK        4

/* ────────────────────────────────────────────────────────────── */
/* Dialogue générique — retourne DIALOG_OUI/NON/ANNULER/OK       */
gint Afficher_Dialog(gint type,
                     GtkWidget *parent,
                     const gchar *titre,
                     const gchar *message,
                     gboolean avec_annuler);

/* Raccourcis */
void Afficher_Dialog_Info     (GtkWidget *parent,
                               const gchar *titre,
                               const gchar *message);

gint Afficher_Dialog_Question (GtkWidget *parent,
                               const gchar *message);

void Afficher_Dialog_Erreur   (GtkWidget *parent,
                               const gchar *message);

#endif
