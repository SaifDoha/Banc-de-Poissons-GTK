/* ============================================================
   datepicker.c — Widget sélecteur Jour / Mois / Année
   ============================================================ */

#include "datepicker.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* ── Helper : crée un spin + label dans une hbox ── */
static GtkWidget* _spin_avec_label(const gchar *label_txt,
                                   gdouble min, gdouble max,
                                   GtkWidget **out_spin)
{
    GtkWidget *hbox  = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    GtkWidget *label = gtk_label_new(label_txt);
    GtkWidget *spin  = gtk_spin_button_new_with_range(min, max, 1.0);

    gtk_spin_button_set_numeric(GTK_SPIN_BUTTON(spin), TRUE);
    gtk_spin_button_set_wrap(GTK_SPIN_BUTTON(spin), FALSE);
    gtk_widget_set_size_request(spin, 60, -1);

    gtk_box_pack_start(GTK_BOX(hbox), label, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox), spin,  FALSE, FALSE, 0);

    if (out_spin) *out_spin = spin;
    return hbox;
}

/* ── Creer_DatePicker ── */
DatePicker* Creer_DatePicker(const gchar *id)
{
    DatePicker *dp = g_malloc0(sizeof(DatePicker));
    if (!dp) return NULL;

    dp->Id          = g_strdup(id);
    dp->Titre       = g_strdup(DATEPICKER_TITRE_DEFAULT);
    dp->BgColor     = g_strdup(DATEPICKER_BG_DEFAULT);
    dp->BorderColor = g_strdup(DATEPICKER_BORDER_DEFAULT);

    /* ── Frame extérieure ── */
    dp->Widget = gtk_frame_new(dp->Titre);
    gtk_frame_set_label_align(GTK_FRAME(dp->Widget), 0.04f, 0.5f);
    gtk_container_set_border_width(GTK_CONTAINER(dp->Widget), 6);

    /* ── Boîte horizontale interne ── */
    GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_container_set_border_width(GTK_CONTAINER(hbox), 8);
    gtk_container_add(GTK_CONTAINER(dp->Widget), hbox);

    /* ── Jour / Mois / Année ── */
    GtkWidget *w_jour  = _spin_avec_label("Jour",  1,    31,   &dp->SpinJour);
    GtkWidget *w_mois  = _spin_avec_label("mois",  1,    12,   &dp->SpinMois);
    GtkWidget *w_annee = _spin_avec_label("année", 1900, 2100, &dp->SpinAnnee);

    gtk_box_pack_start(GTK_BOX(hbox), w_jour,  FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox), w_mois,  FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox), w_annee, FALSE, FALSE, 0);

    /* Valeurs initiales : aujourd'hui */
    GDateTime *now = g_date_time_new_now_local();
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(dp->SpinJour),
                              g_date_time_get_day_of_month(now));
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(dp->SpinMois),
                              g_date_time_get_month(now));
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(dp->SpinAnnee),
                              g_date_time_get_year(now));
    g_date_time_unref(now);

    gtk_widget_set_hexpand(dp->Widget, FALSE);
    gtk_widget_set_halign(dp->Widget, GTK_ALIGN_START);
    gtk_widget_show_all(dp->Widget);
    return dp;
}

/* ── Setters ── */
void Set_DatePicker_Titre(DatePicker *dp, const gchar *titre)
{
    if (!dp) return;
    g_free(dp->Titre);
    dp->Titre = g_strdup(titre);
    gtk_frame_set_label(GTK_FRAME(dp->Widget), titre);
}

void Set_DatePicker_BgColor(DatePicker *dp, const gchar *color)
{
    if (!dp) return;
    g_free(dp->BgColor);
    dp->BgColor = g_strdup(color);
}

void Set_DatePicker_BorderColor(DatePicker *dp, const gchar *color)
{
    if (!dp) return;
    g_free(dp->BorderColor);
    dp->BorderColor = g_strdup(color);
}

void Set_DatePicker_Size(DatePicker *dp, gint largeur, gint hauteur)
{
    if (!dp) return;
    gtk_widget_set_size_request(dp->Widget, largeur, hauteur);
    gtk_widget_set_hexpand(dp->Widget, FALSE);
    gtk_widget_set_halign(dp->Widget, GTK_ALIGN_START);
}

void Set_DatePicker_Jour (DatePicker *dp, gint jour)
{ if (dp) gtk_spin_button_set_value(GTK_SPIN_BUTTON(dp->SpinJour),  jour); }

void Set_DatePicker_Mois (DatePicker *dp, gint mois)
{ if (dp) gtk_spin_button_set_value(GTK_SPIN_BUTTON(dp->SpinMois),  mois); }

void Set_DatePicker_Annee(DatePicker *dp, gint annee)
{ if (dp) gtk_spin_button_set_value(GTK_SPIN_BUTTON(dp->SpinAnnee), annee); }

/* ── Getters ── */
gint Get_DatePicker_Jour (DatePicker *dp)
{ return dp ? gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(dp->SpinJour))  : 0; }

gint Get_DatePicker_Mois (DatePicker *dp)
{ return dp ? gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(dp->SpinMois))  : 0; }

gint Get_DatePicker_Annee(DatePicker *dp)
{ return dp ? gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(dp->SpinAnnee)) : 0; }

gchar* Get_DatePicker_Texte(DatePicker *dp)
{
    if (!dp) return g_strdup("00/00/0000");
    return g_strdup_printf("%02d/%02d/%04d",
                           Get_DatePicker_Jour(dp),
                           Get_DatePicker_Mois(dp),
                           Get_DatePicker_Annee(dp));
}

/* ── Appliquer_DatePicker_Style ── */
void Appliquer_DatePicker_Style(DatePicker *dp)
{
    if (!dp) return;

    GtkCssProvider *css = gtk_css_provider_new();
    gchar *rule = g_strdup_printf(
        "frame { background-color: %s; border: 1px solid %s; border-radius: 4px; }"
        "spinbutton { min-width: 60px; }",
        dp->BgColor, dp->BorderColor);

    gtk_css_provider_load_from_data(css, rule, -1, NULL);
    gtk_style_context_add_provider(
        gtk_widget_get_style_context(dp->Widget),
        GTK_STYLE_PROVIDER(css),
        GTK_STYLE_PROVIDER_PRIORITY_USER);

    g_free(rule);
    g_object_unref(css);
}
