#include "switch.h"
#include "ui_callbacks.h"
#include <stdlib.h>

/* ============================================================
   Callback interne
   ============================================================ */
static gboolean _on_state_changed(GtkSwitch *widget,
                                   gboolean   state,
                                   gpointer   data)
{
    (void)widget;
    SwitchButton *sw = (SwitchButton *)data;
    sw->Actif = state;
    g_print("[SwitchButton] '%s' → %s\n",
            sw->Id, state ? "ON" : "OFF");
    return FALSE;
}

/* ============================================================
   CSS
   ============================================================ */
static void _apply_css(SwitchButton *sw)
{
    if (!sw->Css) sw->Css = gtk_css_provider_new();

    const gchar *c_on  = sw->CouleurOn      ? sw->CouleurOn      : SWITCH_COULEUR_ON;
    const gchar *c_off = sw->CouleurOff     ? sw->CouleurOff     : SWITCH_COULEUR_OFF;
    const gchar *c_cur = sw->CouleurCurseur ? sw->CouleurCurseur : SWITCH_COULEUR_CURSEUR;
    const gchar *c_lbl = sw->CouleurLabel   ? sw->CouleurLabel   : SWITCH_COULEUR_LABEL;

    gint larg = sw->Largeur > 0 ? sw->Largeur : SWITCH_LARGEUR_DEFAUT;
    gint haut = sw->Hauteur > 0 ? sw->Hauteur : SWITCH_HAUTEUR_DEFAUT;

    GString *css = g_string_new("");

    g_string_append_printf(css,
        "#%s switch {\n"
        "  background-color: %s;\n"
        "  border-radius: %dpx;\n"
        "  min-width: %dpx;\n"
        "  min-height: %dpx;\n"
        "  border: none;\n"
        "  transition: background-color 200ms ease;\n"
        "}\n",
        sw->Id, c_off, haut / 2, larg, haut);

    g_string_append_printf(css,
        "#%s switch:checked {\n"
        "  background-color: %s;\n"
        "}\n",
        sw->Id, c_on);

    g_string_append_printf(css,
        "#%s switch slider {\n"
        "  background-color: %s;\n"
        "  border-radius: %dpx;\n"
        "  min-width: %dpx;\n"
        "  min-height: %dpx;\n"
        "  margin: 2px;\n"
        "  box-shadow: 0 1px 3px rgba(0,0,0,0.3);\n"
        "  border: none;\n"
        "}\n",
        sw->Id, c_cur,
        (haut - 4) / 2,
        haut - 4, haut - 4);

    if (sw->LabelWidget) {
        g_string_append_printf(css,
            "#%s_label {\n"
            "  color: %s;\n"
            "  margin: 0 6px;\n"
            "}\n",
            sw->Id, c_lbl);

        if (sw->StyleTexte) {
            g_string_append_printf(css, "#%s_label {\n", sw->Id);
            if (sw->StyleTexte->Font)
                g_string_append_printf(css, "  font-family: %s;\n",
                                       sw->StyleTexte->Font);
            if (sw->StyleTexte->FontSize > 0)
                g_string_append_printf(css, "  font-size: %dpx;\n",
                                       sw->StyleTexte->FontSize);
            if (sw->StyleTexte->Bold)
                g_string_append(css, "  font-weight: bold;\n");
            if (sw->StyleTexte->Italic)
                g_string_append(css, "  font-style: italic;\n");
            g_string_append(css, "}\n");
        }
    }

    gtk_css_provider_load_from_data(sw->Css, css->str, -1, NULL);
    gtk_style_context_add_provider_for_screen(
        gdk_screen_get_default(),
        GTK_STYLE_PROVIDER(sw->Css),
        GTK_STYLE_PROVIDER_PRIORITY_USER);

    g_string_free(css, TRUE);
}

/* ============================================================
   Création / Destruction
   ============================================================ */
SwitchButton* Creer_SwitchButton(const gchar *id)
{
    if (!id) return NULL;

    SwitchButton *sw   = malloc(sizeof(SwitchButton));
    if (!sw) return NULL;

    sw->Widget         = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    sw->Switch         = gtk_switch_new();
    sw->LabelWidget    = NULL;
    sw->Css            = gtk_css_provider_new();
    sw->Id             = g_strdup(id);
    sw->LabelTexte     = NULL;
    sw->LabelPosition  = SWITCH_LABEL_GAUCHE;
    sw->Actif          = FALSE;
    sw->Largeur        = SWITCH_LARGEUR_DEFAUT;
    sw->Hauteur        = SWITCH_HAUTEUR_DEFAUT;
    sw->CouleurOn      = g_strdup(SWITCH_COULEUR_ON);
    sw->CouleurOff     = g_strdup(SWITCH_COULEUR_OFF);
    sw->CouleurCurseur = g_strdup(SWITCH_COULEUR_CURSEUR);
    sw->CouleurLabel   = g_strdup(SWITCH_COULEUR_LABEL);
    sw->StyleTexte     = NULL;
    sw->lay            = Creer_Layout();

    gtk_widget_set_name(sw->Widget, sw->Id);
    gtk_widget_set_name(sw->Switch, sw->Id);
    return sw;
}

void Construire_SwitchButton(SwitchButton *sw)
{
    if (!sw) return;

    if (sw->LabelTexte && sw->LabelPosition != SWITCH_LABEL_AUCUN) {
        sw->LabelWidget = gtk_label_new(sw->LabelTexte);

        gchar *label_id = g_strdup_printf("%s_label", sw->Id);
        gtk_widget_set_name(sw->LabelWidget, label_id);
        g_free(label_id);

        if (sw->LabelPosition == SWITCH_LABEL_GAUCHE) {
            gtk_box_pack_start(GTK_BOX(sw->Widget),
                               sw->LabelWidget, FALSE, FALSE, 0);
            gtk_box_pack_start(GTK_BOX(sw->Widget),
                               sw->Switch, FALSE, FALSE, 0);
        } else {
            gtk_box_pack_start(GTK_BOX(sw->Widget),
                               sw->Switch, FALSE, FALSE, 0);
            gtk_box_pack_start(GTK_BOX(sw->Widget),
                               sw->LabelWidget, FALSE, FALSE, 0);
        }
    } else {
        gtk_box_pack_start(GTK_BOX(sw->Widget),
                           sw->Switch, FALSE, FALSE, 0);
    }

    gtk_switch_set_active(GTK_SWITCH(sw->Switch), sw->Actif);

    g_signal_connect(sw->Switch, "state-set",
                     G_CALLBACK(_on_state_changed), sw);

    _apply_css(sw);

    if (sw->lay) Appliquer_Layout(sw->lay, sw->Widget);
    gtk_widget_show_all(sw->Widget);
}

void Detruire_SwitchButton(SwitchButton *sw)
{
    if (!sw) return;
    g_free(sw->Id);
    g_free(sw->LabelTexte);
    g_free(sw->CouleurOn);
    g_free(sw->CouleurOff);
    g_free(sw->CouleurCurseur);
    g_free(sw->CouleurLabel);
    if (sw->StyleTexte) Detruire_TextStyle(sw->StyleTexte);
    if (sw->Css)        g_object_unref(sw->Css);
    if (sw->lay)        Detruire_Layout(sw->lay);
    sw->Widget = NULL;
    free(sw);
}

/* ============================================================
   Configuration
   ============================================================ */
void Set_SwitchButton_Label(SwitchButton *sw, const gchar *texte,
                                               SwitchLabelPos position)
{
    if (!sw) return;
    g_free(sw->LabelTexte);
    sw->LabelTexte    = texte ? g_strdup(texte) : NULL;
    sw->LabelPosition = position;
}

void Set_SwitchButton_Actif(SwitchButton *sw, gboolean actif)
{
    if (!sw) return;
    sw->Actif = actif;
    if (sw->Switch)
        gtk_switch_set_active(GTK_SWITCH(sw->Switch), actif);
}

void Set_SwitchButton_Taille(SwitchButton *sw, gint largeur, gint hauteur)
{
    if (!sw) return;
    sw->Largeur = largeur;
    sw->Hauteur = hauteur;
}

/* ============================================================
   État
   ============================================================ */
gboolean Get_SwitchButton_Actif(SwitchButton *sw)
{
    if (!sw || !sw->Switch) return FALSE;
    return gtk_switch_get_active(GTK_SWITCH(sw->Switch));
}

/* ============================================================
   Style
   ============================================================ */
void Set_SwitchButton_CouleurOn(SwitchButton *sw, const gchar *couleur)
{
    if (!sw || !couleur) return;
    g_free(sw->CouleurOn);
    sw->CouleurOn = g_strdup(couleur);
}

void Set_SwitchButton_CouleurOff(SwitchButton *sw, const gchar *couleur)
{
    if (!sw || !couleur) return;
    g_free(sw->CouleurOff);
    sw->CouleurOff = g_strdup(couleur);
}

void Set_SwitchButton_CouleurLabel(SwitchButton *sw, const gchar *couleur)
{
    if (!sw || !couleur) return;
    g_free(sw->CouleurLabel);
    sw->CouleurLabel = g_strdup(couleur);
}

/* ============================================================
   Action (même pattern que Set_Button_Action)
   ============================================================ */

static gboolean _bridge_state_set(GtkSwitch *widget,
                                   gboolean   state,
                                   gpointer   data)
{
    SwitchButton *sw = ((gpointer*)data)[0];
    AppCallback   fn = ((gpointer*)data)[1];

    sw->Actif = state;
    if (fn) fn(NULL);
    return FALSE;
}

void Set_SwitchButton_Action(SwitchButton *sw, const gchar *nom_action)
{
    if (!sw || !nom_action) return;

    AppCallback fn = CB_Resoudre(nom_action);
    if (!fn) {
        g_warning("Set_SwitchButton_Action : action '%s' non trouvée", nom_action);
        return;
    }

    /* Passer sw ET fn au callback via un tableau alloué */
    gpointer *ctx = g_new(gpointer, 2);
    ctx[0] = sw;
    ctx[1] = (gpointer)fn;

    g_signal_connect(sw->Switch, "state-set",
                     G_CALLBACK(_bridge_state_set), ctx);
}

/* ============================================================
   Intégration
   ============================================================ */
void Attacher_SwitchButton_Box(SwitchButton *sw, GtkWidget *box)
{
    if (!sw || !box) return;
    gtk_box_pack_start(GTK_BOX(box), sw->Widget, FALSE, FALSE, 0);
    gtk_widget_show(sw->Widget);
}

GtkWidget* Get_SwitchButton_Widget(SwitchButton *sw)
{
    return sw ? sw->Widget : NULL;
}
