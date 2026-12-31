#include "box.h"

/* ============================================================
   Création / Destruction
   ============================================================ */

Box* Creer_Box(const gchar *id, GtkOrientation orientation, gint spacing)
{
    Box *b = g_malloc0(sizeof(Box));
    if (!b) return NULL;

    b->Widget          = gtk_box_new(orientation, spacing);
    b->Css             = gtk_css_provider_new();
    b->ScrollContainer = NULL;

    b->Id = g_strdup(id);
    if (id) gtk_widget_set_name(b->Widget, id);

    b->Orientation = orientation;
    b->Spacing     = spacing;
    b->Homogeneous = FALSE;

    b->ColorBg      = g_strdup(BOX_BG_DEFAULT);
    b->BorderRadius = 0;
    b->BorderWidth  = 0;
    b->BorderColor  = g_strdup(BOX_BORDER_COLOR_DEFAULT);
    b->Opacity      = BOX_OPACITY_DEFAULT;
     b->ReqWidth  = 300;
    b->ReqHeight = 300;

    b->layout = Creer_Layout();

    return b;
}

void Detruire_Box(Box *b)
{
    if (!b) return;

    g_free(b->Id);
    g_free(b->ColorBg);
    g_free(b->BorderColor);
    Detruire_Layout(b->layout);

    if (b->Css) g_object_unref(b->Css);

    GtkWidget *root = b->ScrollContainer ? b->ScrollContainer : b->Widget;
    if (root && GTK_IS_WIDGET(root))
        gtk_widget_destroy(root);

    g_free(b);
}

/* ============================================================
   Ajout d'enfants
   ============================================================ */

void Ajouter_Box(Box *b, GtkWidget *widget)
{
    if (!b || !widget) return;
    gtk_box_pack_start(GTK_BOX(b->Widget), widget, FALSE, FALSE, 0);
}

void Ajouter_Box_Complet(Box *b, GtkWidget *widget,
                          gboolean expand, gboolean fill, gint padding)
{
    if (!b || !widget) return;
    gtk_box_pack_start(GTK_BOX(b->Widget), widget, expand, fill, padding);
}

/* ============================================================
   Mise en page
   ============================================================ */

void Set_Box_Size(Box *b, gint width, gint height)
{
    if (!b) return;

    // Stocker la taille demandée
    b->ReqWidth  = width;
    b->ReqHeight = height;

    gtk_widget_set_size_request(b->Widget, width, height);

    // Si le scroll existe déjà, l'appliquer tout de suite
    if (b->ScrollContainer)
        gtk_widget_set_size_request(b->ScrollContainer, width, height);
}

/* ============================================================
   Apparence
   ============================================================ */

void Set_Box_BgColor(Box *b, const gchar *color)
{
    if (!b || !color) return;
    g_free(b->ColorBg);
    b->ColorBg = g_strdup(color);
}

void Set_Box_Border(Box *b, gint width, gint radius, const gchar *color)
{
    if (!b) return;
    b->BorderWidth  = width;
    b->BorderRadius = radius;
    g_free(b->BorderColor);
    b->BorderColor = g_strdup(color ? color : BOX_BORDER_COLOR_DEFAULT);
}

void Set_Box_Opacity(Box *b, gdouble opacity)
{
    if (!b) return;
    b->Opacity = CLAMP(opacity, 0.0, 1.0);
    gtk_widget_set_opacity(b->Widget, b->Opacity);
}

void Set_Box_Scrollable(Box *b, gboolean scrollable)
{
    if (!b) return;

    if (scrollable && !b->ScrollContainer) {
        b->ScrollContainer = gtk_scrolled_window_new(NULL, NULL);

        gtk_scrolled_window_set_policy(
            GTK_SCROLLED_WINDOW(b->ScrollContainer),
            GTK_POLICY_NEVER,
            GTK_POLICY_AUTOMATIC);

        // Si une taille a été définie AVANT, l'appliquer maintenant
        if (b->ReqWidth != -1 || b->ReqHeight != -1)
            gtk_widget_set_size_request(b->ScrollContainer, b->ReqWidth, b->ReqHeight);
        else {
            gtk_widget_set_hexpand(b->ScrollContainer, TRUE);
            gtk_widget_set_vexpand(b->ScrollContainer, TRUE);
        }

        gtk_widget_set_hexpand(b->Widget, TRUE);
        gtk_container_add(GTK_CONTAINER(b->ScrollContainer), b->Widget);

        GtkWidget *viewport = gtk_bin_get_child(GTK_BIN(b->ScrollContainer));
        if (viewport && GTK_IS_VIEWPORT(viewport)) {
            gtk_widget_set_hexpand(viewport, TRUE);
            gtk_widget_set_vexpand(viewport, TRUE);
        }

    } else if (!scrollable && b->ScrollContainer) {
        g_object_ref(b->Widget);
        gtk_container_remove(GTK_CONTAINER(b->ScrollContainer), b->Widget);
        gtk_widget_destroy(b->ScrollContainer);
        b->ScrollContainer = NULL;
    }
}
/* ============================================================
   Application CSS + Layout
   ============================================================ */

void Appliquer_Box_Style(Box *b)
{
    if (!b) return;

    gchar css[512];
    g_snprintf(css, sizeof(css),
        "box#%s {"
        "  background-color: %s;"
        "  border-radius: %dpx;"
        "  border: %dpx solid %s;"
        "  padding: %dpx %dpx %dpx %dpx;"
        "}",
        b->Id ? b->Id : "box",
        b->ColorBg     ? b->ColorBg     : BOX_BG_DEFAULT,
        b->BorderRadius,
        b->BorderWidth,
        b->BorderColor ? b->BorderColor : BOX_BORDER_COLOR_DEFAULT,
        b->layout->PaddingTop,    b->layout->PaddingRight,
        b->layout->PaddingBottom, b->layout->PaddingLeft);

    gtk_css_provider_load_from_data(b->Css, css, -1, NULL);
    gtk_style_context_add_provider(
        gtk_widget_get_style_context(b->Widget),
        GTK_STYLE_PROVIDER(b->Css),
        GTK_STYLE_PROVIDER_PRIORITY_USER);

    gtk_widget_set_opacity(b->Widget, b->Opacity);

    GtkWidget *root = b->ScrollContainer ? b->ScrollContainer : b->Widget;
    Appliquer_Layout(b->layout, root);
}

/* ============================================================
   Utilitaires
   ============================================================ */

GtkWidget* Get_Box_Container(Box *b)
{
    if (!b) return NULL;
    return b->ScrollContainer ? b->ScrollContainer : b->Widget;
}
