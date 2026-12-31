/* textarea.c */
#include "textarea.h"

TextArea* Creer_TextArea(const gchar *id)
{
    if (!id) return NULL;

    TextArea *ta = g_malloc0(sizeof(TextArea));
    if (!ta) return NULL;

    ta->Widget      = gtk_text_view_new();
    ta->ScrolledWin = gtk_scrolled_window_new(NULL, NULL);
    ta->Buffer      = gtk_text_view_get_buffer(GTK_TEXT_VIEW(ta->Widget));
    ta->Style       = gtk_css_provider_new();
    ta->Id          = g_strdup(id);
    ta->text        = NULL;
    ta->Editable    = TRUE;
    ta->WrapMode    = TRUE;
    ta->Width       = -1;
    ta->Height      = -1;
    ta->BorderRadius = 0;
    ta->BorderSize   = 1;
    ta->BorderColor  = g_strdup("#000000");
    ta->BgColor      = g_strdup("#FFFFFF");
    ta->lay          = Creer_Layout();

    if (!ta->Widget || !ta->ScrolledWin || !ta->lay) {
        Detruire_TextArea(ta);
        return NULL;
    }

    gtk_container_add(GTK_CONTAINER(ta->ScrolledWin), ta->Widget);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(ta->ScrolledWin),
                                   GTK_POLICY_AUTOMATIC,
                                   GTK_POLICY_AUTOMATIC);
    return ta;
}

void Detruire_TextArea(TextArea *ta)
{
    if (!ta) return;
    if (ta->Id)          g_free(ta->Id);
    if (ta->BorderColor) g_free(ta->BorderColor);
    if (ta->BgColor)     g_free(ta->BgColor);
    if (ta->Style)       g_object_unref(ta->Style);
    if (ta->lay)         Detruire_Layout(ta->lay);
    g_free(ta);
}

int Set_TextArea_Text(TextArea *ta, const gchar *text)
{
    if (!ta || !ta->Buffer || !text) return -1;

    gtk_text_buffer_set_text(ta->Buffer, text, -1);
    return 0;
}

int Set_TextArea_Editable(TextArea *ta, gboolean editable)
{
    if (!ta || !ta->Widget) return -1;

    ta->Editable = editable;
    gtk_text_view_set_editable(GTK_TEXT_VIEW(ta->Widget), editable);
    return 0;
}

int Set_TextArea_WrapMode(TextArea *ta, gboolean wrap)
{
    if (!ta || !ta->Widget) return -1;

    ta->WrapMode = wrap;
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(ta->Widget),
                                wrap ? GTK_WRAP_WORD_CHAR : GTK_WRAP_NONE);
    return 0;
}

int Set_TextArea_Size(TextArea *ta, gint width, gint height)
{
    if (!ta || !ta->ScrolledWin || width < -1 || height < -1) return -1;

    ta->Width  = width;
    ta->Height = height;
    gtk_widget_set_size_request(ta->ScrolledWin, width, height);
    return 0;
}

int Set_TextArea_Border(TextArea *ta, gint size, gint radius, const gchar *color)
{
    if (!ta || size < 0 || radius < 0) return -1;

    ta->BorderSize   = size;
    ta->BorderRadius = radius;

    if (color) {
        if (ta->BorderColor) g_free(ta->BorderColor);
        ta->BorderColor = g_strdup(color);
    }

    return 0;
}

int Set_TextArea_BgColor(TextArea *ta, const gchar *color)
{
    if (!ta || !color) return -1;

    if (ta->BgColor) g_free(ta->BgColor);
    ta->BgColor = g_strdup(color);
    return 0;
}
void Appliquer_TextArea_Style(TextArea *ta)
{
    if (!ta || !ta->Widget) return;

    // ── CSS sur le GtkTextView (couleur de fond + texte) ──
    GString *css_view = g_string_new("");
    g_string_append_printf(css_view,
        "textview#%s, textview#%s text {"
        "  background-color: %s;"
        "}",
        ta->Id, ta->Id,
        ta->BgColor ? ta->BgColor : "#FFFFFF");

    if (ta->text) {
        if (ta->text->Font)
            g_string_append_printf(css_view,
                "textview#%s text { font-family: %s; }", ta->Id, ta->text->Font);
        if (ta->text->FontSize > 0)
            g_string_append_printf(css_view,
                "textview#%s text { font-size: %dpx; }", ta->Id, ta->text->FontSize);
        if (ta->text->Color)
            g_string_append_printf(css_view,
                "textview#%s text { color: %s; }", ta->Id, ta->text->Color);
    }

    gtk_widget_set_name(ta->Widget, ta->Id);
    gtk_css_provider_load_from_data(ta->Style, css_view->str, -1, NULL);
    gtk_style_context_add_provider(
        gtk_widget_get_style_context(ta->Widget),
        GTK_STYLE_PROVIDER(ta->Style),
        GTK_STYLE_PROVIDER_PRIORITY_USER);

    g_string_free(css_view, TRUE);

    // ── CSS sur le ScrolledWin (BORDER + BORDER RADIUS) ──
    GtkCssProvider *css_scroll = gtk_css_provider_new();
    gchar *id_scroll = g_strdup_printf("%s_scroll", ta->Id);
    gchar *css_s = g_strdup_printf(
        "scrolledwindow#%s {"
        "  border: %dpx solid %s;"
        "  border-radius: %dpx;"
        "}",
        id_scroll,
        ta->BorderSize,
        ta->BorderColor ? ta->BorderColor : "#000000",
        ta->BorderRadius);

    gtk_widget_set_name(ta->ScrolledWin, id_scroll);
    gtk_css_provider_load_from_data(css_scroll, css_s, -1, NULL);
    gtk_style_context_add_provider(
        gtk_widget_get_style_context(ta->ScrolledWin),
        GTK_STYLE_PROVIDER(css_scroll),
        GTK_STYLE_PROVIDER_PRIORITY_USER);

    g_free(id_scroll);
    g_free(css_s);

    // ── Layout sur le ScrolledWindow ──
    Appliquer_Layout(ta->lay, ta->ScrolledWin);
}

GtkWidget* Get_TextArea_Widget(TextArea *ta)
{
    if (!ta) return NULL;
    return ta->ScrolledWin;  // toujours utiliser le ScrolledWin pour l'ajouter
}

