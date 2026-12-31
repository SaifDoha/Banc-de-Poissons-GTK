#include "layout.h"

void Init_Layout(Layout *l)
{
    if (!l) return;
    l->HAlign        = GTK_ALIGN_START;   /* corrige : FILL etirait tous les widgets par defaut */
    l->VAlign        = GTK_ALIGN_START;
    l->MarginTop     = 0;
    l->MarginBottom  = 0;
    l->MarginLeft    = 0;
    l->MarginRight   = 0;
    l->PaddingTop    = 0;
    l->PaddingBottom = 0;
    l->PaddingLeft   = 0;
    l->PaddingRight  = 0;
}

Layout* Creer_Layout(void)
{
    Layout *l = g_malloc0(sizeof(Layout));
    if (!l) return NULL;
    Init_Layout(l);
    return l;
}

void Detruire_Layout(Layout *l)
{
    if (!l) return;
    g_free(l);
}

int Set_Layout_HAlign(Layout *l, GtkAlign align)
{
    if (!l) return -1;
    l->HAlign = align;
    return 0;
}

int Set_Layout_VAlign(Layout *l, GtkAlign align)
{
    if (!l) return -1;
    l->VAlign = align;
    return 0;
}

int Set_Layout_Margins(Layout *l, gint top, gint bottom, gint left, gint right)
{
    if (!l || top < 0 || bottom < 0 || left < 0 || right < 0) return -1;

    l->MarginTop    = top;
    l->MarginBottom = bottom;
    l->MarginLeft   = left;
    l->MarginRight  = right;
    return 0;
}

int Set_Layout_MarginTop(Layout *l, gint val)
{
    if (!l || val < 0) return -1;
    l->MarginTop = val;
    return 0;
}

int Set_Layout_MarginBottom(Layout *l, gint val)
{
    if (!l || val < 0) return -1;
    l->MarginBottom = val;
    return 0;
}

int Set_Layout_MarginLeft(Layout *l, gint val)
{
    if (!l || val < 0) return -1;
    l->MarginLeft = val;
    return 0;
}

int Set_Layout_MarginRight(Layout *l, gint val)
{
    if (!l || val < 0) return -1;
    l->MarginRight = val;
    return 0;
}

int Set_Layout_Padding(Layout *l, gint top, gint bottom, gint left, gint right)
{
    if (!l || top < 0 || bottom < 0 || left < 0 || right < 0) return -1;

    l->PaddingTop    = top;
    l->PaddingBottom = bottom;
    l->PaddingLeft   = left;
    l->PaddingRight  = right;
    return 0;
}

int Set_Layout_PaddingTop(Layout *l, gint val)
{
    if (!l || val < 0) return -1;
    l->PaddingTop = val;
    return 0;
}

int Set_Layout_PaddingBottom(Layout *l, gint val)
{
    if (!l || val < 0) return -1;
    l->PaddingBottom = val;
    return 0;
}

int Set_Layout_PaddingLeft(Layout *l, gint val)
{
    if (!l || val < 0) return -1;
    l->PaddingLeft = val;
    return 0;
}

int Set_Layout_PaddingRight(Layout *l, gint val)
{
    if (!l || val < 0) return -1;
    l->PaddingRight = val;
    return 0;
}

int Appliquer_Layout(Layout *l, GtkWidget *widget)
{
    if (!l || !widget) return -1;

    gtk_widget_set_halign(widget, l->HAlign);
    gtk_widget_set_valign(widget, l->VAlign);

    gtk_widget_set_margin_top    (widget, l->MarginTop);
    gtk_widget_set_margin_bottom (widget, l->MarginBottom);
    gtk_widget_set_margin_start  (widget, l->MarginLeft);
    gtk_widget_set_margin_end    (widget, l->MarginRight);

    GtkStyleContext *context  = gtk_widget_get_style_context(widget);
    GtkCssProvider  *provider = gtk_css_provider_new();
    GString         *css      = g_string_new("* {");

    g_string_append_printf(css, " padding-top: %dpx;",    l->PaddingTop);
    g_string_append_printf(css, " padding-bottom: %dpx;", l->PaddingBottom);
    g_string_append_printf(css, " padding-left: %dpx;",   l->PaddingLeft);
    g_string_append_printf(css, " padding-right: %dpx;",  l->PaddingRight);

    g_string_append(css, " }");

    gtk_css_provider_load_from_data(provider, css->str, -1, NULL);
    gtk_style_context_add_provider(context, GTK_STYLE_PROVIDER(provider),
                                   GTK_STYLE_PROVIDER_PRIORITY_USER);

    g_string_free(css, TRUE);
    g_object_unref(provider);
    return 0;
}
