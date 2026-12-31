#include "checkbox.h"
#include <stdlib.h>

/* ================================================================
   INTERNE — CSS
   ================================================================ */

static void _apply_css(CheckBox *cb)
{
    if (!cb || !cb->Css) return;

    GString *css = g_string_new("");

    /* Fond du checkbox */
    g_string_append_printf(css,
        "checkbutton#%s {"
        "  background-color: %s;"
        "  padding: 2px 6px;"
        "}",
        cb->Id,
        cb->ColorBg ? cb->ColorBg : CHECKBOX_BG_DEFAULT);

    /* Texte du label */
    g_string_append_printf(css, "checkbutton#%s label {", cb->Id);

    if (cb->text) {
        if (cb->text->Font)
            g_string_append_printf(css, "font-family: %s;", cb->text->Font);
        if (cb->text->FontSize > 0)
            g_string_append_printf(css, "font-size: %dpx;", cb->text->FontSize);
        if (cb->text->Color)
            g_string_append_printf(css, "color: %s;", cb->text->Color);
        else if (cb->ColorLabel)
            g_string_append_printf(css, "color: %s;", cb->ColorLabel);
        if (cb->text->Bold)
            g_string_append(css, "font-weight: bold;");
        if (cb->text->Italic)
            g_string_append(css, "font-style: italic;");
    } else if (cb->ColorLabel) {
        g_string_append_printf(css, "color: %s;", cb->ColorLabel);
    }

    g_string_append(css, "}");

    gtk_css_provider_load_from_data(cb->Css, css->str, -1, NULL);
    gtk_style_context_add_provider(
        gtk_widget_get_style_context(cb->Widget),
        GTK_STYLE_PROVIDER(cb->Css),
        GTK_STYLE_PROVIDER_PRIORITY_USER);

    g_string_free(css, TRUE);
}

/* ── Callback toggle ─────────────────────────────────────────── */
static void _on_toggled(GtkToggleButton *toggle, gpointer data)
{
    CheckBox *cb = (CheckBox *)data;
    cb->Active   = gtk_toggle_button_get_active(toggle);
}


/* ================================================================
   CHECKBOX — Création / Destruction
   ================================================================ */

CheckBox* Creer_CheckBox(const gchar *id, const gchar *label)
{
    if (!id || !label) return NULL;

    CheckBox *cb   = g_malloc0(sizeof(CheckBox));
    if (!cb) return NULL;

    cb->Widget     = gtk_check_button_new_with_label(label);
    cb->Css        = gtk_css_provider_new();
    cb->Id         = g_strdup(id);
    cb->Label      = g_strdup(label);
    cb->text       = Init_TextStyle_Default();
    cb->lay        = Creer_Layout();
    cb->Active     = FALSE;
    cb->Sensible   = TRUE;
    cb->ColorBg    = g_strdup(CHECKBOX_BG_DEFAULT);
    cb->ColorLabel = g_strdup(CHECKBOX_COLOR_DEFAULT);

    gtk_widget_set_name(cb->Widget, id);
    g_signal_connect(cb->Widget, "toggled", G_CALLBACK(_on_toggled), cb);

    return cb;
}

void Detruire_CheckBox(CheckBox *cb)
{
    if (!cb) return;
    g_free(cb->Id);
    g_free(cb->Label);
    g_free(cb->ColorBg);
    g_free(cb->ColorLabel);
    if (cb->text) Detruire_TextStyle(cb->text);
    if (cb->lay)  Detruire_Layout(cb->lay);
    if (cb->Css)  g_object_unref(cb->Css);
    g_free(cb);
}


/* ================================================================
   CHECKBOX — État
   ================================================================ */

void Set_CheckBox_Active(CheckBox *cb, gboolean active)
{
    if (!cb) return;
    cb->Active = active;
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(cb->Widget), active);
}

gboolean Get_CheckBox_Active(CheckBox *cb)
{
    if (!cb) return FALSE;
    return gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(cb->Widget));
}

void Set_CheckBox_Sensible(CheckBox *cb, gboolean sensible)
{
    if (!cb) return;
    cb->Sensible = sensible;
    gtk_widget_set_sensitive(cb->Widget, sensible);
}


/* ================================================================
   CHECKBOX — Apparence
   ================================================================ */

void Set_CheckBox_Label(CheckBox *cb, const gchar *label)
{
    if (!cb || !label) return;
    g_free(cb->Label);
    cb->Label = g_strdup(label);
    gtk_button_set_label(GTK_BUTTON(cb->Widget), label);
}

void Set_CheckBox_BgColor(CheckBox *cb, const gchar *color)
{
    if (!cb || !color) return;
    g_free(cb->ColorBg);
    cb->ColorBg = g_strdup(color);
}

void Set_CheckBox_LabelColor(CheckBox *cb, const gchar *color)
{
    if (!cb || !color) return;
    g_free(cb->ColorLabel);
    cb->ColorLabel = g_strdup(color);
}

void Appliquer_CheckBox_Style(CheckBox *cb)
{
    if (!cb) return;
    Appliquer_Layout(cb->lay, cb->Widget);
    _apply_css(cb);
}


/* ================================================================
   GROUPE CHECKBOX — Création / Destruction
   ================================================================ */

GroupeCheckBox* Creer_Groupe_CheckBox(const gchar *nom)
{
    GroupeCheckBox *g = g_malloc0(sizeof(GroupeCheckBox));
    if (!g) return NULL;
    g->Nom   = g_strdup(nom ? nom : "groupe");
    g->Items = NULL;
    return g;
}

void Detruire_Groupe_CheckBox(GroupeCheckBox *g)
{
    if (!g) return;
    for (GSList *l = g->Items; l; l = l->next)
        Detruire_CheckBox((CheckBox *)l->data);
    g_slist_free(g->Items);
    g_free(g->Nom);
    g_free(g);
}


/* ================================================================
   GROUPE CHECKBOX — Ajout
   ================================================================ */

void Ajouter_CheckBox(GroupeCheckBox *g, CheckBox *cb)
{
    if (!g || !cb) return;
    g->Items = g_slist_append(g->Items, cb);
}


/* ================================================================
   GROUPE CHECKBOX — Consultation
   ================================================================ */

CheckBox* Get_CheckBox_Par_Id(GroupeCheckBox *g, const gchar *id)
{
    if (!g || !id) return NULL;
    for (GSList *l = g->Items; l; l = l->next) {
        CheckBox *cb = (CheckBox *)l->data;
        if (g_strcmp0(cb->Id, id) == 0)
            return cb;
    }
    return NULL;
}

GSList* Get_CheckBox_Coches(GroupeCheckBox *g)
{
    if (!g) return NULL;
    GSList *coches = NULL;
    for (GSList *l = g->Items; l; l = l->next) {
        CheckBox *cb = (CheckBox *)l->data;
        if (Get_CheckBox_Active(cb))
            coches = g_slist_append(coches, cb);
    }
    return coches;
}

gboolean Get_CheckBox_Est_Coche(GroupeCheckBox *g, const gchar *id)
{
    CheckBox *cb = Get_CheckBox_Par_Id(g, id);
    return cb ? Get_CheckBox_Active(cb) : FALSE;
}


/* ================================================================
   GROUPE CHECKBOX — Actions groupées
   ================================================================ */

void Set_Groupe_CheckBox_Tout_Cocher(GroupeCheckBox *g)
{
    if (!g) return;
    for (GSList *l = g->Items; l; l = l->next)
        Set_CheckBox_Active((CheckBox *)l->data, TRUE);
}

void Set_Groupe_CheckBox_Tout_Decocher(GroupeCheckBox *g)
{
    if (!g) return;
    for (GSList *l = g->Items; l; l = l->next)
        Set_CheckBox_Active((CheckBox *)l->data, FALSE);
}

void Set_Groupe_CheckBox_Sensible(GroupeCheckBox *g, gboolean sensible)
{
    if (!g) return;
    for (GSList *l = g->Items; l; l = l->next)
        Set_CheckBox_Sensible((CheckBox *)l->data, sensible);
}


/* ================================================================
   GROUPE CHECKBOX — Affichage
   ================================================================ */

void Appliquer_Groupe_CheckBox_Style(GroupeCheckBox *g)
{
    if (!g) return;
    for (GSList *l = g->Items; l; l = l->next)
        Appliquer_CheckBox_Style((CheckBox *)l->data);
}

GtkWidget* Get_GroupeCheckBox_Widget(GroupeCheckBox *g,
                                     GtkOrientation  orientation,
                                     gint            espacement)
{
    if (!g) return NULL;

    GtkWidget *box = gtk_box_new(orientation, espacement);

    for (GSList *l = g->Items; l; l = l->next) {
        CheckBox *cb = (CheckBox *)l->data;
        gtk_box_pack_start(GTK_BOX(box), cb->Widget, FALSE, FALSE, 0);
    }

    return box;
}
void Afficher_Groupe_CheckBox_Etat(GroupeCheckBox *g)
{
    if (!g) return;
    g_print("[GroupeCheckBox] '%s' :\n", g->Nom);
    for (GSList *l = g->Items; l; l = l->next) {
        CheckBox *cb = (CheckBox *)l->data;
        g_print("  [%s] %-20s → %s\n",
                cb->Id, cb->Label,
                Get_CheckBox_Active(cb) ? "✔ COCHÉ" : "○ décoché");
    }
}
