#include "fenetre.h"

Fenetre* Creer_Fenetre(const gchar *id, const gchar *title, gint width, gint height)
{
    Fenetre *f = (Fenetre*)malloc(sizeof(Fenetre));
    if (!f) return NULL;
    f->Widget           = NULL;
    f->Container        = NULL;
    f->Overlay          = NULL;
    f->ScrollContainer  = NULL;
    f->Provider         = NULL;
    f->header_bar       = NULL;
    f->Id               = g_strdup(id);
    f->Title            = g_strdup(title);
    f->subtitle         = NULL;
    f->Icon             = NULL;
    f->Type             = GTK_WINDOW_TOPLEVEL;
    f->width            = width;
    f->height           = height;
    f->Resizable        = TRUE;
    f->Fullscreen       = FALSE;
    f->BgColor          = NULL;
    f->Background       = NULL;
    f->Pos.X            = -1;
    f->Pos.Y            = -1;
    f->Default_Position = GTK_WIN_POS_CENTER;
    f->Opacity          = 1.0;

    f->ScrollContainer = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(
        GTK_SCROLLED_WINDOW(f->ScrollContainer),
        GTK_POLICY_AUTOMATIC,
        GTK_POLICY_AUTOMATIC);
    gtk_widget_set_hexpand(f->ScrollContainer, TRUE);
    gtk_widget_set_vexpand(f->ScrollContainer, TRUE);

    return f;
}

void Set_Fenetre_Subtitle(Fenetre *f, const gchar *subtitle)
{
    if (!f) return;
    if (f->subtitle) g_free(f->subtitle);
    f->subtitle = g_strdup(subtitle);
}

void Set_Fenetre_Icon(Fenetre *f, const gchar *icon_path)
{
    if (!f) return;
    if (f->Icon) g_free(f->Icon);
    f->Icon = g_strdup(icon_path);

    if (f->header_bar && GTK_IS_HEADER_BAR(f->header_bar) && icon_path)
    {
        GError    *error  = NULL;
        GdkPixbuf *pixbuf = gdk_pixbuf_new_from_file_at_scale(
                                icon_path, 24, 24, TRUE, &error);
        if (pixbuf) {
            GtkWidget *img = gtk_image_new_from_pixbuf(pixbuf);
            gtk_header_bar_pack_start(GTK_HEADER_BAR(f->header_bar), img);
            gtk_widget_show(img);
            g_object_unref(pixbuf);
        } else {
            if (error) g_error_free(error);
        }
    }
}

void Set_Fenetre_Type      (Fenetre *f, GtkWindowType type)    { if (f) f->Type       = type;       }
void Set_Fenetre_Resizable (Fenetre *f, gboolean resizable)    { if (f) f->Resizable  = resizable;  }
void Set_Fenetre_Fullscreen(Fenetre *f, gboolean fullscreen)   { if (f) f->Fullscreen = fullscreen; }

void Set_Fenetre_BgColor(Fenetre *f, const gchar *color)
{
    if (!f) return;
    if (f->BgColor) g_free(f->BgColor);
    f->BgColor = g_strdup(color);
}

void Set_Fenetre_Background(Fenetre *f, const gchar *bg_path)
{
    if (!f) return;
    if (f->Background) g_free(f->Background);
    f->Background = g_strdup(bg_path);
}

void Set_Fenetre_Position(Fenetre *f, gint x, gint y)
{
    if (!f) return;
    f->Pos.X = x;
    f->Pos.Y = y;
}

void Set_Fenetre_Default_Position(Fenetre *f, GtkWindowPosition pos)
{
    if (f) f->Default_Position = pos;
}

void Set_Fenetre_Opacity(Fenetre *f, gdouble opacity)
{
    if (!f) return;
    f->Opacity = CLAMP(opacity, 0.0, 1.0);
    if (f->Widget && GTK_IS_WIDGET(f->Widget))
        gtk_widget_set_opacity(f->Widget, f->Opacity);
}

void Set_Fenetre_Scrollable(Fenetre *f, gboolean scrollable)
{
    if (!f) return;
    if (!scrollable)
        f->ScrollContainer = NULL;
}

static gboolean _parse_hex_color(const gchar *color,
                                  gdouble *r, gdouble *g, gdouble *b)
{
    if (!color || color[0] != '#') return FALSE;
    guint ri = 0, gi = 0, bi = 0;
    if (strlen(color) == 7) {
        if (sscanf(color, "#%02x%02x%02x", &ri, &gi, &bi) != 3) return FALSE;
    } else if (strlen(color) == 4) {
        if (sscanf(color, "#%01x%01x%01x", &ri, &gi, &bi) != 3) return FALSE;
        ri = ri * 17; gi = gi * 17; bi = bi * 17;
    } else return FALSE;
    *r = ri / 255.0; *g = gi / 255.0; *b = bi / 255.0;
    return TRUE;
}

static gchar* _build_bg_css(Fenetre *f)
{
    if (f->Background) {
        if (f->Opacity < 1.0)
            return g_strdup_printf(
                "window { background-image: url('%s'); background-size: cover; }"
                "window > * { opacity: %g; }",
                f->Background, f->Opacity);
        else
            return g_strdup_printf(
                "window { background-image: url('%s'); background-size: cover; }",
                f->Background);
    }
    if (f->BgColor) {
        gdouble r, g, b;
        if (f->Opacity < 1.0 && _parse_hex_color(f->BgColor, &r, &g, &b))
            return g_strdup_printf(
                "window { background-color: rgba(%d,%d,%d,%.3f); }",
                (gint)(r*255),(gint)(g*255),(gint)(b*255),f->Opacity);
        else
            return g_strdup_printf("window { background-color: %s; }", f->BgColor);
    }
    return NULL;
}

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
static void _appliquer_icone_header(Fenetre *f)
{
    if (!f->Icon || !f->header_bar) return;
    GError    *error  = NULL;
    GdkPixbuf *pixbuf = gdk_pixbuf_new_from_file_at_scale(f->Icon,24,24,TRUE,&error);
    if (!pixbuf) { if (error) g_error_free(error); return; }
    GtkWidget *img = gtk_image_new_from_pixbuf(pixbuf);
    gtk_header_bar_pack_start(GTK_HEADER_BAR(f->header_bar), img);
    gtk_widget_show(img);
    g_object_unref(pixbuf);
}
#pragma GCC diagnostic pop

void Construire_Fenetre(Fenetre *f)
{
    if (!f) return;

    /* 1. Fenetre GTK */
    f->Widget = gtk_window_new(f->Type);
    gtk_window_set_title(GTK_WINDOW(f->Widget), f->Title);
    gtk_window_set_default_size(GTK_WINDOW(f->Widget), f->width, f->height);
    gtk_window_set_resizable(GTK_WINDOW(f->Widget), f->Resizable);

    if (f->Fullscreen) gtk_window_fullscreen(GTK_WINDOW(f->Widget));

    if (f->Pos.X != -1 && f->Pos.Y != -1)
        gtk_window_move(GTK_WINDOW(f->Widget), f->Pos.X, f->Pos.Y);
    else
        gtk_window_set_position(GTK_WINDOW(f->Widget), f->Default_Position);

    if (f->Icon) {
        GError *error = NULL;
        gtk_window_set_icon_from_file(GTK_WINDOW(f->Widget), f->Icon, &error);
        if (error) g_error_free(error);
    }

    if (f->Opacity < 1.0)
        gtk_widget_set_opacity(f->Widget, f->Opacity);

    /* 2. CORRECTION : pas de header bar interne ici.
       Il sera posé par Ajouter_Widget_Fenetre() si l'appelant
       fournit un GtkHeaderBar personnalise.                   */

    /* 3. Overlay -> fenetre */
    f->Overlay = gtk_overlay_new();
    gtk_widget_set_hexpand(f->Overlay, TRUE);
    gtk_widget_set_vexpand(f->Overlay, TRUE);
    gtk_container_add(GTK_CONTAINER(f->Widget), f->Overlay);

    /* 4. Container VBox qui s'etend sur toute la hauteur */
    f->Container = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_hexpand(f->Container, TRUE);
    gtk_widget_set_vexpand(f->Container, TRUE);
    gtk_widget_set_halign(f->Container, GTK_ALIGN_FILL);
    gtk_widget_set_valign(f->Container, GTK_ALIGN_FILL);

    /* 5. Scroll ou direct -> overlay */
    if (f->ScrollContainer) {
        gtk_container_add(GTK_CONTAINER(f->ScrollContainer), f->Container);
        gtk_container_add(GTK_CONTAINER(f->Overlay), f->ScrollContainer);
    } else {
        gtk_container_add(GTK_CONTAINER(f->Overlay), f->Container);
    }

    /* 6. CSS fond */
    gchar *css = _build_bg_css(f);
    if (css) {
        if (f->Provider) g_object_unref(f->Provider);
        f->Provider = gtk_css_provider_new();
        gtk_css_provider_load_from_data(f->Provider, css, -1, NULL);
        gtk_style_context_add_provider(
            gtk_widget_get_style_context(f->Widget),
            GTK_STYLE_PROVIDER(f->Provider),
            GTK_STYLE_PROVIDER_PRIORITY_USER);
        g_free(css);
    }
}

void Ajouter_Widget_Fenetre(Fenetre *f, GtkWidget *widget)
{
    if (!f || !widget) return;

    if (GTK_IS_HEADER_BAR(widget)) {
        /* CORRECTION : pas de size_request fixe sur le header bar */
        gtk_widget_set_hexpand(widget, TRUE);
        gtk_widget_set_halign(widget, GTK_ALIGN_FILL);
        gtk_window_set_titlebar(GTK_WINDOW(f->Widget), widget);
        gpointer icon_data = g_object_get_data(G_OBJECT(widget), "hb-icon-path");
        if (icon_data) {
            GError *err = NULL;
            gtk_window_set_icon_from_file(GTK_WINDOW(f->Widget),
                                          (const gchar*)icon_data, &err);
            if (err) g_error_free(err);
        }
        gtk_widget_show_all(widget);
        return;
    }

    if (!f->Container) return;

    if (GTK_IS_DRAWING_AREA(widget)) {
        /* Canvas : remplit tout l'espace restant */
        gtk_widget_set_hexpand(widget, TRUE);
        gtk_widget_set_vexpand(widget, TRUE);
        gtk_widget_set_halign(widget, GTK_ALIGN_FILL);
        gtk_widget_set_valign(widget, GTK_ALIGN_FILL);
        gtk_widget_set_size_request(widget, -1, -1);
        gtk_box_pack_start(GTK_BOX(f->Container), widget, TRUE, TRUE, 0);
    } else {
        /* Toolbar, menu, barre boutons : taille naturelle */
        gtk_box_pack_start(GTK_BOX(f->Container), widget, FALSE, FALSE, 0);
    }
}

void Afficher_Fenetre(Fenetre *f)
{
    if (f && f->Widget)
        gtk_widget_show_all(f->Widget);
}

void Detruire_Fenetre(Fenetre *f)
{
    if (!f) return;
    if (f->Id)         g_free(f->Id);
    if (f->Title)      g_free(f->Title);
    if (f->subtitle)   g_free(f->subtitle);
    if (f->Icon)       g_free(f->Icon);
    if (f->BgColor)    g_free(f->BgColor);
    if (f->Background) g_free(f->Background);
    if (f->Provider)   g_object_unref(f->Provider);
    if (f->Widget && GTK_IS_WIDGET(f->Widget))
        gtk_widget_destroy(f->Widget);
    free(f);
}
