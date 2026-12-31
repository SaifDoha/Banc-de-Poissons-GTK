#include "textstyle.h"

/* ============================================================
   TextStyle — Implémentation
   ============================================================ */

static gchar* _textstyle_to_css(TextStyle *ts)
{
    if (!ts) return NULL;
    GString *css = g_string_new("* {\n");

    if (ts->Font && ts->Font[0] != '\0')
        g_string_append_printf(css, "  font-family: %s;\n", ts->Font);
    if (ts->FontSize > 0)
        g_string_append_printf(css, "  font-size: %dpt;\n", ts->FontSize);
    if (ts->Color && ts->Color[0] != '\0')
        g_string_append_printf(css, "  color: %s;\n", ts->Color);

    g_string_append_printf(css, "  font-weight: %s;\n", ts->Bold   ? "bold"   : "normal");
    g_string_append_printf(css, "  font-style: %s;\n",  ts->Italic ? "italic" : "normal");
    if (ts->Underline)
        g_string_append(css, "  text-decoration: underline;\n");

    g_string_append(css, "}");
    return g_string_free(css, FALSE);
}

TextStyle* Creer_TextStyle(const gchar *font, gint size)
{
    TextStyle *ts = (TextStyle*)malloc(sizeof(TextStyle));
    if (!ts) { printf("\nCreer_TextStyle -->Erreur allocation\n"); exit(-1); }
    ts->Font      = font ? g_strdup(font) : g_strdup("Sans");
    ts->FontSize  = (size > 0) ? size : 12;
    ts->Color     = g_strdup("#000000");
    ts->Bold      = FALSE;
    ts->Italic    = FALSE;
    ts->Underline = FALSE;
    ts->Visible   = TRUE;
    return ts;
}

TextStyle* Init_TextStyle_Default(void)
{
    return Creer_TextStyle("Sans", 12);
}

void Detruire_TextStyle(TextStyle *ts)
{
    if (!ts) return;
    if (ts->Font)  g_free(ts->Font);
    if (ts->Color) g_free(ts->Color);
    free(ts);
}

int Set_TextStyle_Font(TextStyle *ts, const gchar *font)
{
    if (!ts) { printf("\nSet_TextStyle_Font -->NULL\n"); return 0; }
    if (ts->Font) g_free(ts->Font);
    ts->Font = font ? g_strdup(font) : g_strdup("Sans");
    return 1;
}

int Set_TextStyle_FontSize(TextStyle *ts, gint size)
{
    if (!ts) { printf("\nSet_TextStyle_FontSize -->NULL\n"); return 0; }
    if (size <= 0) { printf("\nSet_TextStyle_FontSize -->Taille invalide\n"); return 0; }
    ts->FontSize = size;
    return 1;
}

int Set_TextStyle_Color(TextStyle *ts, const gchar *color)
{
    if (!ts) { printf("\nSet_TextStyle_Color -->NULL\n"); return 0; }
    if (ts->Color) g_free(ts->Color);
    ts->Color = color ? g_strdup(color) : g_strdup("#000000");
    return 1;
}

int Set_TextStyle_Bold(TextStyle *ts, gboolean bold)
{
    if (!ts) { printf("\nSet_TextStyle_Bold -->NULL\n"); return 0; }
    ts->Bold = bold;
    return 1;
}

int Set_TextStyle_Italic(TextStyle *ts, gboolean italic)
{
    if (!ts) { printf("\nSet_TextStyle_Italic -->NULL\n"); return 0; }
    ts->Italic = italic;
    return 1;
}

int Set_TextStyle_Underline(TextStyle *ts, gboolean underline)
{
    if (!ts) { printf("\nSet_TextStyle_Underline -->NULL\n"); return 0; }
    ts->Underline = underline;
    return 1;
}

int Set_TextStyle_Visible(TextStyle *ts, gboolean visible)
{
    if (!ts) { printf("\nSet_TextStyle_Visible -->NULL\n"); return 0; }
    ts->Visible = visible;
    return 1;
}

int Appliquer_TextStyle(TextStyle *ts, GtkWidget *widget)
{
    if (!ts)                        { printf("\nAppliquer_TextStyle -->TextStyle NULL\n"); return 0; }
    if (!widget || !GTK_IS_WIDGET(widget)) { printf("\nAppliquer_TextStyle -->Widget invalide\n"); return 0; }

    gtk_widget_set_visible(widget, ts->Visible);

    gchar *css = _textstyle_to_css(ts);
    if (!css) return 0;

    GtkCssProvider *provider = gtk_css_provider_new();
    GError *error = NULL;
    gtk_css_provider_load_from_data(provider, css, -1, &error);
    g_free(css);

    if (error) {
        printf("\nAppliquer_TextStyle -->Erreur CSS : %s\n", error->message);
        g_error_free(error);
        g_object_unref(provider);
        return 0;
    }

    GtkStyleContext *context = gtk_widget_get_style_context(widget);
    gtk_style_context_add_provider(context,
                                   GTK_STYLE_PROVIDER(provider),
                                   GTK_STYLE_PROVIDER_PRIORITY_USER);
    g_object_unref(provider);
    return 1;
}