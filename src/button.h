#ifndef BUTTON_H_INCLUDED
#define BUTTON_H_INCLUDED

#include <gtk/gtk.h>
#include "textstyle.h"
#include "layout.h"

/**
Set_Button_Action(btn, "quitter");
Set_Button_Action(btn, "plein_ecran");

//Dialogue
Set_Button_Action(btn, "dialog_info");
Set_Button_Action(btn, "dialog_ok");
Set_Button_Action(btn, "dialog_question");
Set_Button_Action(btn, "dialog_erreur");
Set_Button_Action(btn, "dialog_image");

//Fenetre
Set_Button_Action(btn, "minimiser");
Set_Button_Action(btn, "maximiser");
Set_Button_Action(btn, "restaurer");

//Fenetre
Set_Button_Action(btn, "theme_sombre");
Set_Button_Action(btn, "theme_clair");
Set_Button_Action(btn, "theme_basculer");

//PResse papier
Set_Button_Action(btn, "presse_copier");
Set_Button_Action(btn, "presse_coller");
Set_Button_Action(btn, "presse_couper");

Set_Button_Action(btn, "fichier_ouvrir");
Set_Button_Action(btn, "fichier_sauver");
Set_Button_Action(btn, "fichier_imprimer");


Set_Button_Action(btn, "debug_info");
Set_Button_Action(btn, "debug_print");

Set_Button_Action(btn, "nav_dashboard");
Set_Button_Action(btn, "nav_employes");
Set_Button_Action(btn, "nav_formulaire");
Set_Button_Action(btn, "nav_formulaire_cdi");
Set_Button_Action(btn, "nav_formulaire_anapec");
Set_Button_Action(btn, "nav_notes");
Set_Button_Action(btn, "nav_contrats");
Set_Button_Action(btn, "nav_conges");
Set_Button_Action(btn, "nav_calendrier_conges");
Set_Button_Action(btn, "nav_paie");
Set_Button_Action(btn, "nav_bulletins");
Set_Button_Action(btn, "nav_evaluations");
Set_Button_Action(btn, "nav_objectifs");
Set_Button_Action(btn, "nav_departements");
Set_Button_Action(btn, "nav_competences");
Set_Button_Action(btn, "nav_type_de_contrat");

Set_Button_Action(btn, "ajouter_employe");
Set_Button_Action(btn, "effacer_form");
Set_Button_Action(btn, "sauver_evaluation");
Set_Button_Action(btn, "effacer_eval");
Set_Button_Action(btn, "generer_bulletins");
Set_Button_Action(btn, "imprimer_bulletin");
Set_Button_Action(btn, "envoyer_bulletin_email");

Set_Button_Action(btn, "nav_textstyle_label");
Set_Button_Action(btn, "nav_conteneurs");
Set_Button_Action(btn, "nav_saisie_image");
Set_Button_Action(btn, "nav_boutons_switch");
Set_Button_Action(btn, "nav_table_search");
Set_Button_Action(btn, "nav_toolbar_progress");
Set_Button_Action(btn, "nav_menu_sousmenu");
Set_Button_Action(btn, "nav_calendrier");

*/





/* ── Actions prédéfinies ────────────────────────────────────── */
#define BTN_QUITTER  "btn_quitter"
#define BTN_VALIDER  "btn_valider" //Détruit la fenêtre liée
#define BTN_ANNULER  "btn_annuler"  //Cache la fenêtre liée
#define BTN_EFFACER  "btn_effacer"   //Vide tous les champs Entry du conteneur parent
#define BTN_SUIVANT  "btn_suivant"//Cache la fenêtre courante → affiche la suivante
#define BTN_RETOUR   "btn_retour" //Cache la fenêtre courante → affiche la précédente

/* ── Valeurs par défaut ─────────────────────────────────────── */
#define BTN_BG_DEFAULT           "#f2f2f2"
#define BTN_BORDER_DEFAULT       "#cccccc"
#define BTN_WIDTH_DEFAULT         120
#define BTN_HEIGHT_DEFAULT         36
#define BTN_RADIUS_DEFAULT          6
#define BTN_BORDER_SIZE_DEFAULT     1

/* ============================================================
   Structure Button
   ============================================================ */
typedef struct {

    GtkWidget      *Widget;
    GtkCssProvider *Css;

    gchar          *Id;
    gchar          *Label;

    gchar          *ColorBg;
    gchar          *ColorBorder;
    gint            BorderSize;
    gint            BorderRadius;

    gint            Width;
    gint            Height;
     gchar          *BgImage;

    gboolean        Sensible;

    TextStyle      *text;
    Layout         *lay;

    GtkWidget      *Fenetre;
    GtkWidget      *FenetreSuivante;
    GtkWidget      *FenetrePrecedente;

} Button;

/* ── Création / Destruction ─────────────────────────────────── */
Button* Creer_Button   (const gchar *id, const gchar *label);
void    Detruire_Button(Button *b);

/* ── Label ──────────────────────────────────────────────────── */
void Set_Button_Label (Button *b, const gchar *label);

/* ── Apparence ──────────────────────────────────────────────── */
void Set_Button_BgColor      (Button *b, const gchar *color);
void Set_Button_BorderColor  (Button *b, const gchar *color);
void Set_Button_BorderRadius (Button *b, gint radius);
void Set_Button_BorderSize   (Button *b, gint size);
void Set_Button_Size         (Button *b, gint width, gint height);
void Set_Button_Background(Button *b, const gchar *image_path);
/* ── État ───────────────────────────────────────────────────── */
void Set_Button_Sensible (Button *b, gboolean sensible);

/* ── Liens externes ─────────────────────────────────────────── */
void Set_Button_Fenetre            (Button *b, GtkWidget *fenetre);
void Set_Button_Fenetre_Suivante   (Button *b, GtkWidget *fenetre);
void Set_Button_Fenetre_Precedente (Button *b, GtkWidget *fenetre);
/* ── Action ─────────────────────────────────────────────────── */
void Set_Button_Action (Button *b, const gchar *nom_action);
/* ── Style + Affichage ──────────────────────────────────────── */
void Appliquer_Button_Style (Button *b);
void Afficher_Button        (Button *b);

#endif /* BUTTON_H_INCLUDED */
