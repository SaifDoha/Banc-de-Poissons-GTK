/* ============================================================
   actions.c — Actions predefinies utilisables dans le XML
   Utilise dialogbox.h et app.h de la bibliotheque.
   ============================================================ */

#include "actions.h"
#include "ui_callbacks.h"
#include "dialogbox.h"
#include "app.h"
#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ============================================================
   HELPER INTERNE
   ============================================================ */
static GtkWindow* _fenetre_active(void)
{
    GList *l = gtk_window_list_toplevels();
    GtkWindow *result = NULL;
    for (GList *it = l; it; it = it->next) {
        GtkWidget *w = GTK_WIDGET(it->data);
        if (GTK_IS_WINDOW(w) && !GTK_IS_DIALOG(w) && gtk_widget_is_visible(w)) {
            result = GTK_WINDOW(w);
            break;
        }
    }
    g_list_free(l);
    return result;
}

/* ============================================================
   ACTIONS APPLICATION
   ============================================================ */
static void _quitter(gpointer data)
{
    (void)data;
    App_Quitter();
}

static void _plein_ecran(gpointer data)
{
    (void)data;
    GtkWindow *win = _fenetre_active();
    if (!win) return;
    GdkWindowState state = gdk_window_get_state(
        gtk_widget_get_window(GTK_WIDGET(win)));
    if (state & GDK_WINDOW_STATE_FULLSCREEN)
        gtk_window_unfullscreen(win);
    else
        gtk_window_fullscreen(win);
}

/* ============================================================
   ACTIONS DIALOGUE
   ============================================================ */
static void _dialog_info(gpointer data)
{
    (void)data;
    Afficher_Dialog_Info(NULL, "Information",
        "Cette action est declenchee par votre interface.");
}

static void _dialog_ok(gpointer data)
{
    (void)data;
    Afficher_Dialog_Info(NULL, "OK !", "Action executee avec succes.");
}

static void _dialog_question(gpointer data)
{
    (void)data;
    gint rep = Afficher_Dialog_Question(NULL,
                   "Voulez-vous continuer cette action ?");
    if (rep == DIALOG_OUI)
        Afficher_Dialog_Info(NULL, "Reponse", "Vous avez repondu : Oui.");
    else if (rep == DIALOG_NON)
        Afficher_Dialog_Info(NULL, "Reponse", "Vous avez repondu : Non.");
}

static void _dialog_erreur(gpointer data)
{
    (void)data;
    Afficher_Dialog_Erreur(NULL, "Une erreur est survenue.");
}

static void _dialog_image(gpointer data)
{
    (void)data;
    gint rep = Afficher_Dialog_Question(NULL,
                   "Voulez-vous afficher une image ?");
    if (rep == DIALOG_OUI)
        Afficher_Dialog_Info(NULL, "Image", "Affichage de l'image...");
    else if (rep == DIALOG_NON)
        Afficher_Dialog_Info(NULL, "Info", "Operation annulee.");
}

/* ============================================================
   ACTIONS FENETRE
   ============================================================ */
static void _minimiser(gpointer data)
{
    (void)data;
    GtkWindow *w = _fenetre_active();
    if (w) gtk_window_iconify(w);
}

static void _maximiser(gpointer data)
{
    (void)data;
    GtkWindow *w = _fenetre_active();
    if (w) gtk_window_maximize(w);
}

static void _restaurer(gpointer data)
{
    (void)data;
    GtkWindow *w = _fenetre_active();
    if (w) gtk_window_unmaximize(w);
}

/* ============================================================
   ACTIONS THEME
   ============================================================ */
static void _theme_sombre(gpointer data)
{
    (void)data;
    GtkSettings *s = gtk_settings_get_default();
    g_object_set(s, "gtk-application-prefer-dark-theme", TRUE, NULL);
}

static void _theme_clair(gpointer data)
{
    (void)data;
    GtkSettings *s = gtk_settings_get_default();
    g_object_set(s, "gtk-application-prefer-dark-theme", FALSE, NULL);
}

static void _theme_basculer(gpointer data)
{
    (void)data;
    GtkSettings *s = gtk_settings_get_default();
    gboolean dark;
    g_object_get(s, "gtk-application-prefer-dark-theme", &dark, NULL);
    g_object_set(s, "gtk-application-prefer-dark-theme", !dark, NULL);
}

/* ============================================================
   ACTIONS PRESSE-PAPIER
   ============================================================ */
static void _presse_copier(gpointer data)
{
    (void)data;
    GtkWindow *w = _fenetre_active();
    if (!w) return;
    GtkWidget *focused = gtk_window_get_focus(w);
    if (!focused) return;
    if (GTK_IS_EDITABLE(focused))
        gtk_editable_copy_clipboard(GTK_EDITABLE(focused));
    else if (GTK_IS_TEXT_VIEW(focused))
        gtk_text_buffer_copy_clipboard(
            gtk_text_view_get_buffer(GTK_TEXT_VIEW(focused)),
            gtk_clipboard_get(GDK_SELECTION_CLIPBOARD));
}

static void _presse_coller(gpointer data)
{
    (void)data;
    GtkWindow *w = _fenetre_active();
    if (!w) return;
    GtkWidget *focused = gtk_window_get_focus(w);
    if (!focused) return;
    if (GTK_IS_EDITABLE(focused))
        gtk_editable_paste_clipboard(GTK_EDITABLE(focused));
    else if (GTK_IS_TEXT_VIEW(focused))
        gtk_text_buffer_paste_clipboard(
            gtk_text_view_get_buffer(GTK_TEXT_VIEW(focused)),
            gtk_clipboard_get(GDK_SELECTION_CLIPBOARD),
            NULL, TRUE);
}

static void _presse_couper(gpointer data)
{
    (void)data;
    GtkWindow *w = _fenetre_active();
    if (!w) return;
    GtkWidget *focused = gtk_window_get_focus(w);
    if (!focused) return;
    if (GTK_IS_EDITABLE(focused))
        gtk_editable_cut_clipboard(GTK_EDITABLE(focused));
    else if (GTK_IS_TEXT_VIEW(focused))
        gtk_text_buffer_cut_clipboard(
            gtk_text_view_get_buffer(GTK_TEXT_VIEW(focused)),
            gtk_clipboard_get(GDK_SELECTION_CLIPBOARD), TRUE);
}

/* ============================================================
   ACTIONS FICHIER
   ============================================================ */
static void _fichier_ouvrir(gpointer data)
{
    (void)data;
    GtkWindow *parent = _fenetre_active();
    GtkWidget *dlg = gtk_file_chooser_dialog_new(
        "Ouvrir un fichier", parent,
        GTK_FILE_CHOOSER_ACTION_OPEN,
        "Annuler", GTK_RESPONSE_CANCEL,
        "Ouvrir",  GTK_RESPONSE_ACCEPT,
        NULL);
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        gchar *nom = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        gchar *msg = g_strdup_printf("Fichier selectionne :\n%s", nom);
        Afficher_Dialog_Info(GTK_WIDGET(parent), "Fichier ouvert", msg);
        g_free(msg);
        g_free(nom);
    }
    gtk_widget_destroy(dlg);
}

static void _fichier_sauver(gpointer data)
{
    (void)data;
    GtkWindow *parent = _fenetre_active();
    GtkWidget *dlg = gtk_file_chooser_dialog_new(
        "Sauvegarder", parent,
        GTK_FILE_CHOOSER_ACTION_SAVE,
        "Annuler",     GTK_RESPONSE_CANCEL,
        "Sauvegarder", GTK_RESPONSE_ACCEPT,
        NULL);
    gtk_file_chooser_set_do_overwrite_confirmation(
        GTK_FILE_CHOOSER(dlg), TRUE);
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        gchar *nom = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        gchar *msg = g_strdup_printf("Fichier sauvegarde :\n%s", nom);
        Afficher_Dialog_Info(GTK_WIDGET(parent), "Sauvegarde", msg);
        g_free(msg);
        g_free(nom);
    }
    gtk_widget_destroy(dlg);
}

static void _fichier_imprimer(gpointer data)
{
    (void)data;
    GtkWindow *parent = _fenetre_active();
    GtkPrintOperation *op = gtk_print_operation_new();
    gtk_print_operation_set_n_pages(op, 1);
    gtk_print_operation_run(op,
        GTK_PRINT_OPERATION_ACTION_PRINT_DIALOG,
        parent, NULL);
    g_object_unref(op);
}

/* ============================================================
   ACTIONS DEBUG
   ============================================================ */
static void _debug_info(gpointer data)
{
    (void)data;

    // 1. On récupère les dimensions de l'écran de manière moderne (GTK3)
    GdkDisplay *display = gdk_display_get_default();
    GdkMonitor *monitor = gdk_display_get_primary_monitor(display);
    GdkRectangle geom;
    gdk_monitor_get_geometry(monitor, &geom);

    // 2. On construit le message avec geom.width et geom.height
    gchar *msg = g_strdup_printf(
        "GTK+ version : %d.%d.%d\n"
        "GLib version : %d.%d.%d\n"
        "Ecran        : %dx%d px",
        GTK_MAJOR_VERSION, GTK_MINOR_VERSION, GTK_MICRO_VERSION,
        GLIB_MAJOR_VERSION, GLIB_MINOR_VERSION, GLIB_MICRO_VERSION,
        geom.width, geom.height);

    // 3. On affiche et on libère la mémoire
    Afficher_Dialog_Info(NULL, "Informations systeme", msg);
    g_free(msg);
}

static void _debug_print(gpointer data)
{
    (void)data;
    printf("[action] Action declenchee\n");
    fflush(stdout);
}

/* ============================================================
   ACTIONS NAVIGATION GRH — pages du stack
   ============================================================ */
#include "ui_loader.h"

static void _nav_page(const char *nom)
{
    if (ui_stack_global)
        gtk_stack_set_visible_child_name(GTK_STACK(ui_stack_global), nom);
}

static void _nav_dashboard  (gpointer d) { (void)d; _nav_page("dashboard");  }
static void _nav_employes   (gpointer d) { (void)d; _nav_page("employes");   }
static void _nav_formulaire (gpointer d) { (void)d; _nav_page("formulaire"); }
static void _nav_notes      (gpointer d) { (void)d; _nav_page("notes");      }
static void _nav_contrats   (gpointer d) { (void)d; _nav_page("contrats");   }

static void _ajouter_employe(gpointer d) { (void)d; _nav_page("employes"); }

/* Parcourt recursivement tous les enfants d'un conteneur
   et vide chaque GtkEntry trouve (GTK 3 : gtk_entry_set_text) */
static void _vider_entries(GtkWidget *widget)
{
    if (GTK_IS_ENTRY(widget)) {
        gtk_entry_set_text(GTK_ENTRY(widget), "");
    } else if (GTK_IS_CONTAINER(widget)) {
        GList *children = gtk_container_get_children(GTK_CONTAINER(widget));
        for (GList *l = children; l; l = l->next)
            _vider_entries(GTK_WIDGET(l->data));
        g_list_free(children);
    }
}

static void _effacer_form(gpointer d)
{
    (void)d;
    GtkWindow *win = _fenetre_active();
    if (!win) return;
    _vider_entries(GTK_WIDGET(win));
    printf("[GRH] Formulaire reinitialise\n");
}

/* ============================================================
   ACTIONS MÉTIER GRH
   ============================================================ */
static void _sauver_evaluation(gpointer d)
{
    (void)d;
    Afficher_Dialog_Info(NULL, "Evaluation",
        "Evaluation enregistree avec succes.");
    printf("[GRH] Evaluation sauvegardee\n");
}

static void _effacer_eval(gpointer d)
{
    (void)d;
    Afficher_Dialog_Info(NULL, "Reinitialiser",
        "Formulaire d evaluation reinitialise.");
    printf("[GRH] Evaluation reinitalisee\n");
}

static void _generer_bulletins(gpointer d)
{
    (void)d;
    Afficher_Dialog_Info(NULL, "Bulletins",
        "Bulletins de paie generes avec succes.");
    printf("[GRH] Bulletins de paie generes\n");
}

static void _imprimer_bulletin(gpointer d)
{
    (void)d;
    GtkWindow *parent = _fenetre_active();
    GtkPrintOperation *op = gtk_print_operation_new();
    gtk_print_operation_set_n_pages(op, 1);
    gtk_print_operation_run(op,
        GTK_PRINT_OPERATION_ACTION_PRINT_DIALOG,
        parent, NULL);
    g_object_unref(op);
}

static void _envoyer_bulletin_email(gpointer d)
{
    (void)d;
    Afficher_Dialog_Info(NULL, "Email",
        "Bulletin envoye par email avec succes.");
    printf("[GRH] Bulletin envoye par email\n");
}

static void _nav_conges(gpointer d)             { (void)d; _nav_page("conges"); }
static void _nav_calendrier_conges(gpointer d)  { (void)d; _nav_page("calendrier_conges"); }
static void _nav_paie(gpointer d)               { (void)d; _nav_page("paie"); }
static void _nav_bulletins(gpointer d)          { (void)d; _nav_page("bulletins"); }
static void _nav_evaluations(gpointer d)        { (void)d; _nav_page("evaluations"); }
static void _nav_objectifs(gpointer d)          { (void)d; _nav_page("objectifs"); }
static void _nav_formulaire_cdi(gpointer d) {
    (void)d;
    _nav_page("formulaire");
}

static void _nav_formulaire_anapec(gpointer d)
{
    (void)d;
    _nav_page("formulaire");
    printf("[GRH] Navigation : Nouveau formulaire initié pour ANAPEC\n");
}

static void _nav_departements(gpointer d) { (void)d; _nav_page("departements"); }
static void _nav_competences(gpointer d)  { (void)d; _nav_page("competences"); }
static void _nav_type_de_contrat(gpointer d)  { (void)d; _nav_page("type_de_contrat"); }

/* ============================================================
   ENREGISTREMENT — appele automatiquement par UI_Charger_Fichier
   ============================================================ */

/* ============================================================
   ACTIONS NAVIGATION DEMO — pages du stack demo_interface.txt
   ============================================================ */
static void _nav_textstyle_label  (gpointer d) { (void)d; _nav_page("textstyle_label");   }
static void _nav_conteneurs       (gpointer d) { (void)d; _nav_page("conteneurs");        }
static void _nav_saisie_image     (gpointer d) { (void)d; _nav_page("saisie_image");      }
static void _nav_boutons_switch   (gpointer d) { (void)d; _nav_page("boutons_switch");    }
static void _nav_table_search     (gpointer d) { (void)d; _nav_page("table_search");      }
static void _nav_toolbar_progress (gpointer d) { (void)d; _nav_page("toolbar_progress"); }
static void _nav_menu_sousmenu    (gpointer d) { (void)d; _nav_page("menu_sousmenu");     }
static void _nav_calendrier_demo  (gpointer d) { (void)d; _nav_page("calendrier");        }

void Actions_Init(void)
{
    /* Application */
    CB_Enregistrer("quitter",          _quitter);
    CB_Enregistrer("plein_ecran",      _plein_ecran);

    /* Dialogue */
    CB_Enregistrer("dialog_info",      _dialog_info);
    CB_Enregistrer("dialog_ok",        _dialog_ok);
    CB_Enregistrer("dialog_question",  _dialog_question);
    CB_Enregistrer("dialog_erreur",    _dialog_erreur);
    CB_Enregistrer("dialog_image",     _dialog_image);

    /* Fenetre */
    CB_Enregistrer("minimiser",        _minimiser);
    CB_Enregistrer("maximiser",        _maximiser);
    CB_Enregistrer("restaurer",        _restaurer);

    /* Theme */
    CB_Enregistrer("theme_sombre",     _theme_sombre);
    CB_Enregistrer("theme_clair",      _theme_clair);
    CB_Enregistrer("theme_basculer",   _theme_basculer);

    /* Presse-papier */
    CB_Enregistrer("presse_copier",    _presse_copier);
    CB_Enregistrer("presse_coller",    _presse_coller);
    CB_Enregistrer("presse_couper",    _presse_couper);

    /* Fichier */
    CB_Enregistrer("fichier_ouvrir",   _fichier_ouvrir);
    CB_Enregistrer("fichier_sauver",   _fichier_sauver);
    CB_Enregistrer("fichier_imprimer", _fichier_imprimer);

    /* Debug */
    CB_Enregistrer("debug_info",       _debug_info);
    CB_Enregistrer("debug_print",      _debug_print);

    /* Navigation GRH */
    CB_Enregistrer("nav_dashboard",    _nav_dashboard);
    CB_Enregistrer("nav_employes",     _nav_employes);
    CB_Enregistrer("nav_formulaire",   _nav_formulaire);
    CB_Enregistrer("nav_notes",        _nav_notes);
    CB_Enregistrer("nav_contrats",     _nav_contrats);
    CB_Enregistrer("nav_formulaire_cdi",    _nav_formulaire_cdi);
    CB_Enregistrer("nav_formulaire_anapec", _nav_formulaire_anapec);
    CB_Enregistrer("ajouter_employe",  _ajouter_employe);
    CB_Enregistrer("effacer_form",     _effacer_form);
    CB_Enregistrer("nav_conges",            _nav_conges);
    CB_Enregistrer("nav_calendrier_conges", _nav_calendrier_conges);
    CB_Enregistrer("nav_paie",              _nav_paie);
    CB_Enregistrer("nav_bulletins",         _nav_bulletins);
    CB_Enregistrer("nav_evaluations",       _nav_evaluations);
    CB_Enregistrer("nav_objectifs",         _nav_objectifs);
    CB_Enregistrer("nav_departements",      _nav_departements);
    CB_Enregistrer("nav_competences",       _nav_competences);
    CB_Enregistrer("nav_type_de_contrat",   _nav_type_de_contrat);

    /* Actions metier GRH */
    CB_Enregistrer("sauver_evaluation",     _sauver_evaluation);
    CB_Enregistrer("effacer_eval",          _effacer_eval);
    CB_Enregistrer("generer_bulletins",     _generer_bulletins);
    CB_Enregistrer("imprimer_bulletin",     _imprimer_bulletin);
    CB_Enregistrer("envoyer_bulletin_email",_envoyer_bulletin_email);
    /* Navigation demo */
    CB_Enregistrer("nav_textstyle_label",   _nav_textstyle_label);
    CB_Enregistrer("nav_conteneurs",        _nav_conteneurs);
    CB_Enregistrer("nav_saisie_image",      _nav_saisie_image);
    CB_Enregistrer("nav_boutons_switch",    _nav_boutons_switch);
    CB_Enregistrer("nav_table_search",      _nav_table_search);
    CB_Enregistrer("nav_toolbar_progress",  _nav_toolbar_progress);
    CB_Enregistrer("nav_menu_sousmenu",     _nav_menu_sousmenu);
    CB_Enregistrer("nav_calendrier",        _nav_calendrier_demo);
}
