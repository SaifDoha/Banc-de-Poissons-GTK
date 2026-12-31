#include "entryfield.h"

EntryField* Creer_EntryField(const gchar *id)
{
    if (!id) return NULL;

    EntryField *e = g_malloc0(sizeof(EntryField));
    if (!e) return NULL;

    e->Widget       = gtk_entry_new();
    e->Id           = g_strdup(id);
    e->text         = Init_TextStyle_Default();  /* BUG 5 CORRIGE : indentation alignee */
    e->Placeholder  = NULL;
    e->MaxLength    = 0;
    e->Visible      = TRUE;
    e->Editable     = TRUE;
    e->Width        = -1;
    e->Height       = -1;
    e->BorderRadius = 0;
    e->BorderSize   = 1;
    e->BorderColor  = g_strdup("#000000");
    e->BgColor      = g_strdup("#FFFFFF");
    e->lay          = Creer_Layout();

    /* BUG 1 CORRIGE : initialisation du CssProvider (comme Button) */
    e->Css = gtk_css_provider_new();

    /* BUG 4 CORRIGE : nommer le widget pour que le CSS #id fonctionne */
    gtk_widget_set_name(e->Widget, id);

    if (!e->Widget || !e->lay || !e->Css) {
        Detruire_EntryField(e);
        return NULL;
    }
    return e;
}

void Detruire_EntryField(EntryField *e)
{
    if (!e) return;
    if (e->Id)          g_free(e->Id);
    if (e->Placeholder) g_free(e->Placeholder);
    if (e->BorderColor) g_free(e->BorderColor);
    if (e->BgColor)     g_free(e->BgColor);
    if (e->lay)         Detruire_Layout(e->lay);
    if (e->text)        Detruire_TextStyle(e->text);
    if (e->Css)         g_object_unref(e->Css);
    g_free(e);
}

int Set_EntryField_Placeholder(EntryField *e, const gchar *placeholder)
{
    if (!e || !e->Widget || !placeholder) return -1;

    if (e->Placeholder) g_free(e->Placeholder);
    e->Placeholder = g_strdup(placeholder);
    gtk_entry_set_placeholder_text(GTK_ENTRY(e->Widget), e->Placeholder);
    return 0;
}

int Set_EntryField_Text(EntryField *e, const gchar *text)
{
    if (!e || !e->Widget || !text) return -1;

    gtk_entry_set_text(GTK_ENTRY(e->Widget), text);
    return 0;
}

int Set_EntryField_MaxLength(EntryField *e, gint max)
{
    if (!e || !e->Widget || max < 0) return -1;

    e->MaxLength = max;
    gtk_entry_set_max_length(GTK_ENTRY(e->Widget), max);
    return 0;
}

int Set_EntryField_Visible(EntryField *e, gboolean visible)
{
    if (!e || !e->Widget) return -1;

    e->Visible = visible;
    gtk_entry_set_visibility(GTK_ENTRY(e->Widget), visible);
    return 0;
}

int Set_EntryField_Editable(EntryField *e, gboolean editable)
{
    if (!e || !e->Widget) return -1;

    e->Editable = editable;
    gtk_editable_set_editable(GTK_EDITABLE(e->Widget), editable);
    return 0;
}

int Set_EntryField_Size(EntryField *e, gint width, gint height)
{
    if (!e || !e->Widget || width < -1 || height < -1) return -1;

    e->Width  = width;
    e->Height = height;
    gtk_widget_set_size_request(e->Widget, width, height);
    return 0;
}

int Set_EntryField_Border(EntryField *e, gint size, gint radius, const gchar *color)
{
    if (!e || size < 0 || radius < 0) return -1;

    e->BorderSize   = size;
    e->BorderRadius = radius;

    if (color) {
        if (e->BorderColor) g_free(e->BorderColor);
        e->BorderColor = g_strdup(color);
    }

    return 0;
}

int Set_EntryField_BgColor(EntryField *e, const gchar *color)
{
    if (!e || !color) return -1;

    if (e->BgColor) g_free(e->BgColor);
    e->BgColor = g_strdup(color);
    return 0;
}

int Set_EntryField_Layout(EntryField *e, Layout *l)
{
    if (!e || !l) return -1;
    if (e->lay) Detruire_Layout(e->lay);
    e->lay = l;
    return 0;
}

/*
 * BUG 2 & 3 CORRIGES :
 *   - Suppression de _appliquer_style_natif() qui utilisait les fonctions
 *     gtk_widget_override_*() : deprecated depuis GTK 3.16, ignorees sous
 *     GTK 3.20+ et surtout incapables d'appliquer bordure/border-radius.
 *   - Remplacement par _apply_css() sur le meme modele que Button,
 *     ce qui applique TOUS les styles (fond, texte, police, bordure)
 *     via le moteur CSS GTK.
 */
static void _apply_css(EntryField *e)
{
    if (!e || !e->Widget || !e->Css) return;

    GString *css = g_string_new("");

    /* Selecteur par nom de widget (#id) - fonctionne grace a gtk_widget_set_name() */
    g_string_append_printf(css, "#%s {\n", e->Id);

    /* Fond */
    if (e->BgColor)
        g_string_append_printf(css, "  background-color: %s;\n", e->BgColor);

    /* Bordure */
    g_string_append_printf(css, "  border-width: %dpx;\n",  e->BorderSize);
    g_string_append_printf(css, "  border-radius: %dpx;\n", e->BorderRadius);
    g_string_append        (css, "  border-style: solid;\n");
    if (e->BorderColor)
        g_string_append_printf(css, "  border-color: %s;\n", e->BorderColor);

    /* Texte / police */
    if (e->text) {
        if (e->text->Font)
            g_string_append_printf(css, "  font-family: %s;\n", e->text->Font);
        if (e->text->FontSize > 0)
            g_string_append_printf(css, "  font-size: %dpx;\n", e->text->FontSize);
        if (e->text->Color)
            g_string_append_printf(css, "  color: %s;\n", e->text->Color);
        if (e->text->Bold)
            g_string_append(css, "  font-weight: bold;\n");
        if (e->text->Italic)
            g_string_append(css, "  font-style: italic;\n");
        if (e->text->Underline)
            g_string_append(css, "  text-decoration: underline;\n");
    }

    g_string_append(css, "}\n");

    gtk_css_provider_load_from_data(e->Css, css->str, -1, NULL);
    gtk_style_context_add_provider_for_screen(
        gdk_screen_get_default(),
        GTK_STYLE_PROVIDER(e->Css),
        GTK_STYLE_PROVIDER_PRIORITY_USER);

    g_string_free(css, TRUE);
}

void Appliquer_EntryField_Style(EntryField *e)
{
    if (!e || !e->Widget) return;

    /* Marges / alignement via Layout */
    if (e->lay) {
        gtk_widget_set_halign      (e->Widget, e->lay->HAlign);
        gtk_widget_set_valign      (e->Widget, e->lay->VAlign);
        gtk_widget_set_margin_top  (e->Widget, e->lay->MarginTop);
        gtk_widget_set_margin_bottom(e->Widget, e->lay->MarginBottom);
        gtk_widget_set_margin_start(e->Widget, e->lay->MarginLeft);
        gtk_widget_set_margin_end  (e->Widget, e->lay->MarginRight);
    }

    /* Taille */
    if (e->Width > 0 || e->Height > 0)
        gtk_widget_set_size_request(e->Widget, e->Width, e->Height);

    /* Tous les styles visuels via CSS */
    _apply_css(e);
}
