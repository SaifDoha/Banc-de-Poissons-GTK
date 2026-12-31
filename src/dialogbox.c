#include "dialogbox.h"

gint Afficher_Dialog(gint type, GtkWidget *parent,
                     const gchar *titre, const gchar *message,
                     gboolean avec_annuler)
{
    GtkMessageType mtype;
    switch (type) {
        case DIALOG_WARNING:  mtype = GTK_MESSAGE_WARNING;  break;
        case DIALOG_ERREUR:   mtype = GTK_MESSAGE_ERROR;    break;
        case DIALOG_QUESTION: mtype = GTK_MESSAGE_QUESTION; break;
        default:              mtype = GTK_MESSAGE_INFO;     break;
    }

    GtkWidget *dlg = gtk_message_dialog_new(
        parent ? GTK_WINDOW(parent) : NULL,
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        mtype,
        GTK_BUTTONS_NONE,
        "%s", message);

    if (titre)
        gtk_window_set_title(GTK_WINDOW(dlg), titre);

    if (type == DIALOG_QUESTION) {
        gtk_dialog_add_button(GTK_DIALOG(dlg), "Oui",    GTK_RESPONSE_YES);
        gtk_dialog_add_button(GTK_DIALOG(dlg), "Non",    GTK_RESPONSE_NO);
        if (avec_annuler)
            gtk_dialog_add_button(GTK_DIALOG(dlg), "Annuler", GTK_RESPONSE_CANCEL);
    } else {
        gtk_dialog_add_button(GTK_DIALOG(dlg), "OK", GTK_RESPONSE_OK);
    }

    gint rep = gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);

    switch (rep) {
        case GTK_RESPONSE_YES:    return DIALOG_OUI;
        case GTK_RESPONSE_NO:     return DIALOG_NON;
        case GTK_RESPONSE_CANCEL: return DIALOG_ANNULER;
        default:                  return DIALOG_OK;
    }
}

void Afficher_Dialog_Info(GtkWidget *parent, const gchar *titre, const gchar *message)
{
    Afficher_Dialog(DIALOG_INFO, parent, titre, message, FALSE);
}

gint Afficher_Dialog_Question(GtkWidget *parent, const gchar *message)
{
    return Afficher_Dialog(DIALOG_QUESTION, parent,
                           "Confirmation", message, TRUE);
}

void Afficher_Dialog_Erreur(GtkWidget *parent, const gchar *message)
{
    Afficher_Dialog(DIALOG_ERREUR, parent, "Erreur", message, FALSE);
}
