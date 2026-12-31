#include "frame.h"

/* ============================================================
   CrÃ©ation / Destruction
   ============================================================ */

Frame* Creer_Frame(const gchar *id, const gchar *label)
{
    Frame *f = g_malloc0(sizeof(Frame));
    if (!f) return NULL;

    f->Widget          = gtk_frame_new(label);
    f->Css             = gtk_css_provider_new();
    f->ScrollContainer = NULL;

    f->Id         = g_strdup(id);
    f->Label      = g_strdup(label);
    f->LabelAlign = FRAME_LABEL_GAUCHE;

    f->ColorBg      = g_strdup(FRAME_BG_DEFAULT);
    f->BorderRadius = 0;
    f->BorderWidth  = 1;
    f->BorderColor  = g_strdup(FRAME_BORDER_COLOR_DEFAULT);

    f->lay = Creer_Layout();

    if (id) gtk_widget_set_name(f->Widget, id);

    return f;
}

void Detruire_Frame(Frame *f)
{
    if (!f) return;

    g_free(f->Id);
    g_free(f->Label);
    g_free(f->ColorBg);
    g_free(f->BorderColor);

    Detruire_Layout(f->lay);
    if (f->Css) g_object_unref(f->Css);

    GtkWidget *root = f->ScrollContainer ? f->ScrollContainer : f->Widget;
    if (root && GTK_IS_WIDGET(root))
        gtk_widget_destroy(root);

    g_free(f);
}

/* ============================================================
   Titre
   ============================================================ */

void Set_Frame_Label(Frame *f, const gchar *label)
{
    if (!f) return;
    g_free(f->Label);
    f->Label = g_strdup(label);
    gtk_frame_set_label(GTK_FRAME(f->Widget), label);
}

void Set_Frame_Label_Align(Frame *f, GtkAlign align)
{
    if (!f) return;

    gfloat xalign;
    switch (align) {
        case GTK_ALIGN_START:  xalign = 0.0f; break;
        case GTK_ALIGN_CENTER: xalign = 0.5f; break;
        case GTK_ALIGN_END:    xalign = 1.0f; break;
        default:               xalign = 0.0f; break;
    }

    f->LabelAlign = xalign;
    gtk_frame_set_label_align(GTK_FRAME(f->Widget), xalign, 0.5f);
}

/* ============================================================
   Enfant unique
   ============================================================ */

void Set_Frame_Child(Frame *f, GtkWidget *widget)
{
    if (!f || !widget) return;
    GtkWidget *current = gtk_bin_get_child(GTK_BIN(f->Widget));
    if (current)
        gtk_container_remove(GTK_CONTAINER(f->Widget), current);
    gtk_container_add(GTK_CONTAINER(f->Widget), widget);
}

/* ============================================================
   Apparence
   ============================================================ */

void Set_Frame_BgColor(Frame *f, const gchar *color)
{
    if (!f || !color) return;
    g_free(f->ColorBg);
    f->ColorBg = g_strdup(color);
}

void Set_Frame_Border(Frame *f, gint width, gint radius, const gchar *color)
{
    if (!f) return;
    f->BorderWidth  = width;
    f->BorderRadius = radius;
    g_free(f->BorderColor);
    f->BorderColor = g_strdup(color ? color : FRAME_BORDER_COLOR_DEFAULT);
}

void Set_Frame_Scrollable(Frame *f, gboolean scrollable)
{
    if (!f) return;

    if (scrollable && !f->ScrollContainer) {
        f->ScrollContainer = gtk_scrolled_window_new(NULL, NULL);
        gtk_scrolled_window_set_policy(
            GTK_SCROLLED_WINDOW(f->ScrollContainer),
            GTK_POLICY_NEVER,
            GTK_POLICY_AUTOMATIC);
        gtk_container_add(GTK_CONTAINER(f->ScrollContainer), f->Widget);

    } else if (!scrollable && f->ScrollContainer) {
        g_object_ref(f->Widget);
        gtk_container_remove(GTK_CONTAINER(f->ScrollContainer), f->Widget);
        gtk_widget_destroy(f->ScrollContainer);
        f->ScrollContainer = NULL;
    }
}

void Set_Frame_Size(Frame *f, gint width, gint height)
{
    if (!f) return;
    gtk_widget_set_size_request(f->Widget, width, height);
}

void Set_Frame_Layout(Frame *f, Layout *l)
{
    if (!f || !l) return;
    if (f->lay) Detruire_Layout(f->lay);
    f->lay = l;
}

/* ============================================================
   Application CSS + Layout
   ============================================================ */

void Appliquer_Frame_Style(Frame *f)
{
    if (!f) return;

    gchar css[512];
    g_snprintf(css, sizeof(css),
        "frame#%s {"
        "  background-color: %s;"
        "  border-radius: %dpx;"
        "  border: %dpx solid %s;"
        "  padding: %dpx %dpx %dpx %dpx;"
        "}",
        f->Id ? f->Id : "frame",
        f->ColorBg     ? f->ColorBg     : FRAME_BG_DEFAULT,
        f->BorderRadius,
        f->BorderWidth,
        f->BorderColor ? f->BorderColor : FRAME_BORDER_COLOR_DEFAULT,
        f->lay->PaddingTop,    f->lay->PaddingRight,
        f->lay->PaddingBottom, f->lay->PaddingLeft);

    gtk_css_provider_load_from_data(f->Css, css, -1, NULL);
    gtk_style_context_add_provider(
        gtk_widget_get_style_context(f->Widget),
        GTK_STYLE_PROVIDER(f->Css),
        GTK_STYLE_PROVIDER_PRIORITY_USER);

    GtkWidget *root = f->ScrollContainer ? f->ScrollContainer : f->Widget;
    Appliquer_Layout(f->lay, root);
}

/* ============================================================
   Utilitaires
   ============================================================ */

GtkWidget* Get_Frame_Container(Frame *f)
{
    if (!f) return NULL;
    return f->ScrollContainer ? f->ScrollContainer : f->Widget;
}

void Afficher_Frame(Frame *f)
{
    if (!f) return;
    gtk_widget_show_all(Get_Frame_Container(f));
}
