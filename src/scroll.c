#include "scroll.h"

/* ============================================================
   Création / Destruction
   ============================================================ */

Scroll* Creer_Scroll(const gchar *id)
{
    Scroll *s = g_malloc0(sizeof(Scroll));
    if (!s) return NULL;

    s->Widget = gtk_scrolled_window_new(NULL, NULL);
    s->Id     = g_strdup(id ? id : "scroll");
    s->lay    = Creer_Layout();

    /* Politique par défaut */
    gtk_scrolled_window_set_policy(
        GTK_SCROLLED_WINDOW(s->Widget),
        GTK_POLICY_AUTOMATIC,
        GTK_POLICY_AUTOMATIC);

    /* Le scroll remplit toujours tout l'espace disponible */
    gtk_widget_set_hexpand(s->Widget, TRUE);
    gtk_widget_set_vexpand(s->Widget, TRUE);

    /* Box interne verticale */
    s->box = Creer_Box(id, ORIENT_VERT, SPACING_PETIT);
    Set_Layout_Padding(s->box->layout, PADDING_NORMAL, PADDING_NORMAL,
                                        PADDING_NORMAL, PADDING_NORMAL);
    gtk_container_add(GTK_CONTAINER(s->Widget),
                      Get_Box_Container(s->box));
    return s;
}

void Detruire_Scroll(Scroll *s)
{
    if (!s) return;
    g_free(s->Id);
    if (s->lay) Detruire_Layout(s->lay);
    if (s->Widget && GTK_IS_WIDGET(s->Widget))
        gtk_widget_destroy(s->Widget);
    g_free(s);
}

/* ============================================================
   Configuration
   ============================================================ */

void Set_Scroll_Policy(Scroll *s, GtkPolicyType hpolicy, GtkPolicyType vpolicy)
{
    if (!s || !s->Widget) return;
    gtk_scrolled_window_set_policy(
        GTK_SCROLLED_WINDOW(s->Widget),
        hpolicy, vpolicy);
}

void Set_Scroll_Size(Scroll *s, gint width, gint height)
{
    if (!s || !s->Widget) return;
    gtk_widget_set_size_request(s->Widget, width, height);
}

/* ============================================================
   Contenu — accepte N'IMPORTE QUEL widget
   ============================================================ */

void Ajouter_Scroll(Scroll *s, GtkWidget *widget)
{
    if (!s || !widget) return;

    /* Retirer l'enfant actuel */
    GtkWidget *enfant = gtk_bin_get_child(GTK_BIN(s->Widget));
    if (enfant)
        gtk_container_remove(GTK_CONTAINER(s->Widget), enfant);

    /* L'enfant ET le scroll s'étirent */
    gtk_widget_set_hexpand(widget,    TRUE);
    gtk_widget_set_vexpand(widget,    TRUE);
    gtk_widget_set_hexpand(s->Widget, TRUE);
    gtk_widget_set_vexpand(s->Widget, TRUE);

    gtk_container_add(GTK_CONTAINER(s->Widget), widget);
}

/* ============================================================
   Application + Utilitaires
   ============================================================ */

void Appliquer_Scroll_Style(Scroll *s)
{
    if (!s) return;
    Appliquer_Layout(s->lay, s->Widget);
}

GtkWidget* Get_Scroll_Widget(Scroll *s)
{
    if (!s) return NULL;
    return s->Widget;
}
