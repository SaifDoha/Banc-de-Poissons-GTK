#include "radio.h"
#include <stdlib.h>

/* ================================================================
   INTERNE — CSS
   ================================================================ */

static void _apply_css(RadioButton *rb)
{
    if (!rb || !rb->Css) return;

    GString *css = g_string_new("");

    /* Fond du radio */
    g_string_append_printf(css,
        "radiobutton#%s {"
        "  background-color: %s;"
        "  padding: 2px 6px;"
        "}",
        rb->Id,
        rb->ColorBg ? rb->ColorBg : RADIO_BG_DEFAULT);

    /* Texte du label */
    g_string_append_printf(css, "radiobutton#%s label {", rb->Id);

    if (rb->text) {
        if (rb->text->Font)
            g_string_append_printf(css, "font-family: %s;", rb->text->Font);
        if (rb->text->FontSize > 0)
            g_string_append_printf(css, "font-size: %dpx;", rb->text->FontSize);
        if (rb->text->Color)
            g_string_append_printf(css, "color: %s;", rb->text->Color);
        else if (rb->ColorLabel)
            g_string_append_printf(css, "color: %s;", rb->ColorLabel);
        if (rb->text->Bold)
            g_string_append(css, "font-weight: bold;");
        if (rb->text->Italic)
            g_string_append(css, "font-style: italic;");
    } else if (rb->ColorLabel) {
        g_string_append_printf(css, "color: %s;", rb->ColorLabel);
    }

    g_string_append(css, "}");

    gtk_css_provider_load_from_data(rb->Css, css->str, -1, NULL);
    gtk_style_context_add_provider(
        gtk_widget_get_style_context(rb->Widget),
        GTK_STYLE_PROVIDER(rb->Css),
        GTK_STYLE_PROVIDER_PRIORITY_USER);

    g_string_free(css, TRUE);
}

/* ── Callback toggle ─────────────────────────────────────────── */
static void _on_toggled(GtkToggleButton *toggle, gpointer data)
{
    RadioButton *rb = (RadioButton *)data;
    rb->Active      = gtk_toggle_button_get_active(toggle);
}


/* ================================================================
   RADIOBUTTON — Création / Destruction
   ================================================================ */

RadioButton* Creer_RadioButton(const gchar *id, const gchar *label)
{
    if (!id || !label) return NULL;

    RadioButton *rb = g_malloc0(sizeof(RadioButton));
    if (!rb) return NULL;

    /* Widget créé sans groupe — le groupe est défini dans Ajouter_RadioButton */
    rb->Widget     = gtk_radio_button_new_with_label(NULL, label);
    rb->Css        = gtk_css_provider_new();
    rb->Id         = g_strdup(id);
    rb->Label      = g_strdup(label);
    rb->text       = Init_TextStyle_Default();
    rb->lay        = Creer_Layout();
    rb->Active     = FALSE;
    rb->Sensible   = TRUE;
    rb->ColorBg    = g_strdup(RADIO_BG_DEFAULT);
    rb->ColorLabel = g_strdup(RADIO_COLOR_DEFAULT);

    gtk_widget_set_name(rb->Widget, id);
    g_signal_connect(rb->Widget, "toggled", G_CALLBACK(_on_toggled), rb);

    return rb;
}

void Detruire_RadioButton(RadioButton *rb)
{
    if (!rb) return;
    g_free(rb->Id);
    g_free(rb->Label);
    g_free(rb->ColorBg);
    g_free(rb->ColorLabel);
    if (rb->text) Detruire_TextStyle(rb->text);
    if (rb->lay)  Detruire_Layout(rb->lay);
    if (rb->Css)  g_object_unref(rb->Css);
    g_free(rb);
}


/* ================================================================
   RADIOBUTTON — État
   ================================================================ */

void Set_RadioButton_Active(RadioButton *rb, gboolean active)
{
    if (!rb) return;
    rb->Active = active;
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(rb->Widget), active);
}

gboolean Get_RadioButton_Active(RadioButton *rb)
{
    if (!rb) return FALSE;
    return gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(rb->Widget));
}

void Set_RadioButton_Sensible(RadioButton *rb, gboolean sensible)
{
    if (!rb) return;
    rb->Sensible = sensible;
    gtk_widget_set_sensitive(rb->Widget, sensible);
}


/* ================================================================
   RADIOBUTTON — Apparence
   ================================================================ */

void Set_RadioButton_Label(RadioButton *rb, const gchar *label)
{
    if (!rb || !label) return;
    g_free(rb->Label);
    rb->Label = g_strdup(label);
    gtk_button_set_label(GTK_BUTTON(rb->Widget), label);
}

void Set_RadioButton_BgColor(RadioButton *rb, const gchar *color)
{
    if (!rb || !color) return;
    g_free(rb->ColorBg);
    rb->ColorBg = g_strdup(color);
}

void Set_RadioButton_LabelColor(RadioButton *rb, const gchar *color)
{
    if (!rb || !color) return;
    g_free(rb->ColorLabel);
    rb->ColorLabel = g_strdup(color);
}

void Appliquer_RadioButton_Style(RadioButton *rb)
{
    if (!rb) return;
    Appliquer_Layout(rb->lay, rb->Widget);
    _apply_css(rb);
}


/* ================================================================
   GROUPE RADIO — Création / Destruction
   ================================================================ */

GroupeRadio* Creer_Groupe_Radio(const gchar *nom)
{
    GroupeRadio *g = g_malloc0(sizeof(GroupeRadio));
    if (!g) return NULL;
    g->Nom   = g_strdup(nom ? nom : "groupe_radio");
    g->Items = NULL;
    return g;
}

void Detruire_Groupe_Radio(GroupeRadio *g)
{
    if (!g) return;
    for (GSList *l = g->Items; l; l = l->next)
        Detruire_RadioButton((RadioButton *)l->data);
    g_slist_free(g->Items);
    g_free(g->Nom);
    g_free(g);
}


/* ================================================================
   GROUPE RADIO — Ajout
   Le PREMIER radio ajouté est actif par défaut.
   Chaque radio suivant est automatiquement lié au groupe GTK.
   ================================================================ */

void Ajouter_RadioButton(GroupeRadio *g, RadioButton *rb)
{
    if (!g || !rb) return;

    if (g->Items) {
        /* Lier au groupe GTK du premier radio */
        RadioButton *premier = (RadioButton *)g->Items->data;
        GSList *gtk_group = gtk_radio_button_get_group(
                                GTK_RADIO_BUTTON(premier->Widget));
        gtk_radio_button_set_group(GTK_RADIO_BUTTON(rb->Widget), gtk_group);
    }

    g->Items = g_slist_append(g->Items, rb);
}


/* ================================================================
   GROUPE RADIO — Consultation
   ================================================================ */

RadioButton* Get_Radio_Actif(GroupeRadio *g)
{
    if (!g) return NULL;
    for (GSList *l = g->Items; l; l = l->next) {
        RadioButton *rb = (RadioButton *)l->data;
        if (Get_RadioButton_Active(rb))
            return rb;
    }
    return NULL;
}

RadioButton* Get_Radio_Par_Id(GroupeRadio *g, const gchar *id)
{
    if (!g || !id) return NULL;
    for (GSList *l = g->Items; l; l = l->next) {
        RadioButton *rb = (RadioButton *)l->data;
        if (g_strcmp0(rb->Id, id) == 0)
            return rb;
    }
    return NULL;
}

const gchar* Get_Radio_Id_Actif(GroupeRadio *g)
{
    RadioButton *rb = Get_Radio_Actif(g);
    return rb ? rb->Id : NULL;
}


/* ================================================================
   GROUPE RADIO — Actions groupées
   ================================================================ */

void Set_Groupe_Radio_Actif(GroupeRadio *g, const gchar *id)
{
    RadioButton *rb = Get_Radio_Par_Id(g, id);
    if (rb) Set_RadioButton_Active(rb, TRUE);
}

void Set_Groupe_Radio_Sensible(GroupeRadio *g, gboolean sensible)
{
    if (!g) return;
    for (GSList *l = g->Items; l; l = l->next)
        Set_RadioButton_Sensible((RadioButton *)l->data, sensible);
}


/* ================================================================
   GROUPE RADIO — Affichage
   ================================================================ */

void Appliquer_Groupe_Radio_Style(GroupeRadio *g)
{
    if (!g) return;
    for (GSList *l = g->Items; l; l = l->next)
        Appliquer_RadioButton_Style((RadioButton *)l->data);
}

GtkWidget* Get_GroupeRadio_Widget(GroupeRadio   *g,
                                  GtkOrientation orientation,
                                  gint           espacement)
{
    if (!g) return NULL;

    GtkWidget *box = gtk_box_new(orientation, espacement);

    for (GSList *l = g->Items; l; l = l->next) {
        RadioButton *rb = (RadioButton *)l->data;
        gtk_box_pack_start(GTK_BOX(box), rb->Widget, FALSE, FALSE, 0);
    }

    return box;
}
void Afficher_Groupe_Radio_Etat(GroupeRadio *g)
{
    if (!g) return;
    g_print("[GroupeRadio] '%s' :\n", g->Nom);
    for (GSList *l = g->Items; l; l = l->next) {
        RadioButton *rb = (RadioButton *)l->data;
        g_print("  [%s] %-20s → %s\n",
                rb->Id, rb->Label,
                Get_RadioButton_Active(rb) ? "● ACTIF" : "○ inactif");
    }
}
