#include "image.h"
#include <string.h>

/* ============================================================
   CSS
   ============================================================ */
static void _apply_css(Image *img)
{
    if (!img->Css) img->Css = gtk_css_provider_new();

    gint        ep    = img->EpaisseurBordure > 0 ? img->EpaisseurBordure : 1;
    const gchar *bord = img->CouleurBordure   ? img->CouleurBordure
                                              : IMAGE_COULEUR_BORDURE;
    gint        rayon = img->RayonBordure     > 0 ? img->RayonBordure : 0;

    GString *css = g_string_new("");
    g_string_append_printf(css,
        "#%s {\n"
        "  border: %dpx solid %s;\n"
        "  border-radius: %dpx;\n"
        "}\n",
        img->Id, ep, bord, rayon);

    gtk_css_provider_load_from_data(img->Css, css->str, -1, NULL);
    gtk_style_context_add_provider_for_screen(
        gdk_screen_get_default(),
        GTK_STYLE_PROVIDER(img->Css),
        GTK_STYLE_PROVIDER_PRIORITY_USER);

    g_string_free(css, TRUE);
}

/* ============================================================
   Charger pixbuf avec cover
   ============================================================ */
static GdkPixbuf *_charger_pixbuf_cover(Image *img)
{
    if (!img->Chemin) return NULL;

    GError    *err = NULL;
    GdkPixbuf *src = gdk_pixbuf_new_from_file(img->Chemin, &err);

    if (!src) {
        g_warning("Image : impossible de charger '%s' : %s",
                  img->Chemin, err ? err->message : "?");
        if (err) g_error_free(err);
        return NULL;
    }

    gint cible_l = img->Largeur > 0 ? img->Largeur : IMAGE_LARGEUR_DEFAUT;
    gint cible_h = img->Hauteur > 0 ? img->Hauteur : IMAGE_HAUTEUR_DEFAUT;
    gint orig_l  = gdk_pixbuf_get_width(src);
    gint orig_h  = gdk_pixbuf_get_height(src);

    GdkPixbuf *result = NULL;

    if (!img->ConserverRatio) {
        result = gdk_pixbuf_scale_simple(src, cible_l, cible_h,
                                         GDK_INTERP_BILINEAR);
    } else {
        gdouble ratio_l = (gdouble)cible_l / orig_l;
        gdouble ratio_h = (gdouble)cible_h / orig_h;
        gdouble ratio   = MAX(ratio_l, ratio_h);

        gint scale_l = (gint)(orig_l * ratio);
        gint scale_h = (gint)(orig_h * ratio);

        GdkPixbuf *scaled = gdk_pixbuf_scale_simple(src, scale_l, scale_h,
                                                     GDK_INTERP_BILINEAR);
        gint off_x = (scale_l - cible_l) / 2;
        gint off_y = (scale_h - cible_h) / 2;

        result = gdk_pixbuf_new_subpixbuf(scaled, off_x, off_y,
                                           cible_l, cible_h);
        GdkPixbuf *copy = gdk_pixbuf_copy(result);
        g_object_unref(result);
        g_object_unref(scaled);
        result = copy;
    }

    g_object_unref(src);
    return result;
}

/* ============================================================
   Placeholder Cairo
   ============================================================ */
static void _parse_couleur_cairo(cairo_t *cr, const gchar *hex)
{
    if (!hex || hex[0] != '#' || strlen(hex) < 7) {
        cairo_set_source_rgb(cr, 0.93, 0.94, 0.95);
        return;
    }
    gint r = 0, g = 0, b = 0;
    sscanf(hex + 1, "%02x%02x%02x", &r, &g, &b);
    cairo_set_source_rgb(cr, r / 255.0, g / 255.0, b / 255.0);
}

static GdkPixbuf *_creer_pixbuf_placeholder(Image *img)
{
    gint largeur = img->Largeur > 0 ? img->Largeur : IMAGE_LARGEUR_DEFAUT;
    gint hauteur = img->Hauteur > 0 ? img->Hauteur : IMAGE_HAUTEUR_DEFAUT;

    cairo_surface_t *surf =
        cairo_image_surface_create(CAIRO_FORMAT_RGB24, largeur, hauteur);
    cairo_t *cr = cairo_create(surf);

    const gchar *bg = img->CouleurPlaceholder ? img->CouleurPlaceholder
                                              : IMAGE_COULEUR_PLACEHOLDER;
    _parse_couleur_cairo(cr, bg);
    cairo_paint(cr);

    const gchar *texte = img->TextePlaceholder ? img->TextePlaceholder
                                               : IMAGE_TEXTE_PLACEHOLDER;
    cairo_set_source_rgb(cr, 0.55, 0.55, 0.55);
    cairo_select_font_face(cr, "Sans",
                           CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, 13.0);

    cairo_text_extents_t ext;
    cairo_text_extents(cr, texte, &ext);
    cairo_move_to(cr,
        (largeur - ext.width)  / 2.0 - ext.x_bearing,
        (hauteur + ext.height) / 2.0);
    cairo_show_text(cr, texte);

    GdkPixbuf *pixbuf =
        gdk_pixbuf_get_from_surface(surf, 0, 0, largeur, hauteur);

    cairo_destroy(cr);
    cairo_surface_destroy(surf);
    return pixbuf;
}

/* ============================================================
   Callback draw
   ============================================================ */
typedef struct { GdkPixbuf *pixbuf; Image *img; } DrawData;

static gboolean _on_draw_image(GtkWidget *widget, cairo_t *cr, gpointer data)
{
    DrawData *dd    = (DrawData *)data;
    gint      w     = gtk_widget_get_allocated_width(widget);
    gint      h     = gtk_widget_get_allocated_height(widget);
    gint      rayon = dd->img->RayonBordure > 0 ? dd->img->RayonBordure : 0;

    if (rayon > 0) {
        cairo_new_path(cr);
        cairo_arc(cr, rayon,     rayon,     rayon, G_PI,     3*G_PI/2);
        cairo_arc(cr, w - rayon, rayon,     rayon, 3*G_PI/2, 2*G_PI);
        cairo_arc(cr, w - rayon, h - rayon, rayon, 0,        G_PI/2);
        cairo_arc(cr, rayon,     h - rayon, rayon, G_PI/2,   G_PI);
        cairo_close_path(cr);
        cairo_clip(cr);
    }

    gdk_cairo_set_source_pixbuf(cr, dd->pixbuf, 0, 0);
    cairo_paint(cr);
    return TRUE;
}

static void _drawdata_free(gpointer p, GClosure *c)
{
    (void)c;
    DrawData *dd = (DrawData *)p;
    g_object_unref(dd->pixbuf);
    g_free(dd);
}

/* ============================================================
   Vider le conteneur
   ============================================================ */
static void _vider_widget(Image *img)
{
    GList *l = gtk_container_get_children(GTK_CONTAINER(img->Widget));
    for (GList *n = l; n; n = n->next)
        gtk_widget_destroy(GTK_WIDGET(n->data));
    g_list_free(l);
    img->ImageGtk = NULL;
}

/* ============================================================
   Création / Destruction
   ============================================================ */
Image* Creer_Image(const gchar *id)
{
    if (!id) return NULL;

    Image *img              = g_new0(Image, 1);
    img->Widget             = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    img->ImageGtk           = NULL;
    img->Css                = gtk_css_provider_new();
    img->Id                 = g_strdup(id);
    img->Chemin             = NULL;
    img->Largeur            = IMAGE_LARGEUR_DEFAUT;
    img->Hauteur            = IMAGE_HAUTEUR_DEFAUT;
    img->ConserverRatio     = TRUE;
    img->RayonBordure       = IMAGE_RAYON_DEFAUT;
    img->CouleurBordure     = g_strdup(IMAGE_COULEUR_BORDURE);
    img->EpaisseurBordure   = IMAGE_EPAISSEUR_BORDURE;
    img->TextePlaceholder   = g_strdup(IMAGE_TEXTE_PLACEHOLDER);
    img->CouleurPlaceholder = g_strdup(IMAGE_COULEUR_PLACEHOLDER);
    img->lay                = Creer_Layout();

    gtk_widget_set_name(img->Widget, id);
    return img;
}

void Construire_Image(Image *img)
{
    if (!img) return;

    gint largeur = img->Largeur > 0 ? img->Largeur : IMAGE_LARGEUR_DEFAUT;
    gint hauteur = img->Hauteur > 0 ? img->Hauteur : IMAGE_HAUTEUR_DEFAUT;

    gtk_widget_set_size_request(img->Widget, largeur, hauteur);
    _apply_css(img);

    GdkPixbuf *pixbuf = NULL;
    if (img->Chemin)
        pixbuf = _charger_pixbuf_cover(img);
    if (!pixbuf)
        pixbuf = _creer_pixbuf_placeholder(img);

    img->ImageGtk = gtk_drawing_area_new();
    gtk_widget_set_size_request(img->ImageGtk, largeur, hauteur);

    DrawData *dd = g_new(DrawData, 1);
    dd->pixbuf   = g_object_ref(pixbuf);
    dd->img      = img;
    g_object_unref(pixbuf);

    g_signal_connect_data(img->ImageGtk, "draw",
                          G_CALLBACK(_on_draw_image),
                          dd, _drawdata_free, 0);

    gtk_box_pack_start(GTK_BOX(img->Widget), img->ImageGtk, TRUE, TRUE, 0);

    if (img->lay) Appliquer_Layout(img->lay, img->Widget);
    gtk_widget_show_all(img->Widget);
}

void Detruire_Image(Image *img)
{
    if (!img) return;
    g_free(img->Id);
    g_free(img->Chemin);
    g_free(img->CouleurBordure);
    g_free(img->TextePlaceholder);
    g_free(img->CouleurPlaceholder);
    if (img->Css) g_object_unref(img->Css);
    if (img->lay) Detruire_Layout(img->lay);
    img->Widget = NULL;
    g_free(img);
}

/* ============================================================
   Chargement
   ============================================================ */
void Set_Image_Chemin(Image *img, const gchar *chemin)
{
    if (!img) return;
    g_free(img->Chemin);
    img->Chemin = chemin ? g_strdup(chemin) : NULL;
}

void Recharger_Image(Image *img)
{
    if (!img || !img->Widget) return;
    _vider_widget(img);
    Construire_Image(img);
}

/* ============================================================
   Dimensions
   ============================================================ */
void Set_Image_Taille(Image *img, gint largeur, gint hauteur)
{
    if (!img) return;
    img->Largeur = largeur;
    img->Hauteur = hauteur;
}

void Set_Image_Conserver_Ratio(Image *img, gboolean conserver)
{
    if (!img) return;
    img->ConserverRatio = conserver;
}

/* ============================================================
   Style
   ============================================================ */
void Set_Image_Rayon_Bordure(Image *img, gint rayon)
{
    if (!img) return;
    img->RayonBordure = rayon;
}

void Set_Image_Couleur_Bordure(Image *img, const gchar *couleur)
{
    if (!img || !couleur) return;
    g_free(img->CouleurBordure);
    img->CouleurBordure = g_strdup(couleur);
}

void Set_Image_Epaisseur_Bordure(Image *img, gint epaisseur)
{
    if (!img) return;
    img->EpaisseurBordure = epaisseur;
}

/* ============================================================
   Placeholder
   ============================================================ */
void Set_Image_Placeholder(Image *img, const gchar *texte,
                                        const gchar *couleur_fond)
{
    if (!img) return;
    g_free(img->TextePlaceholder);
    g_free(img->CouleurPlaceholder);
    img->TextePlaceholder   = texte        ? g_strdup(texte)        : NULL;
    img->CouleurPlaceholder = couleur_fond ? g_strdup(couleur_fond) : NULL;
}

/* ============================================================
   Intégration
   ============================================================ */
void Attacher_Image_Box(Image *img, GtkWidget *box)
{
    if (!img || !box) return;
    gtk_box_pack_start(GTK_BOX(box), img->Widget, FALSE, FALSE, 0);
    gtk_widget_show(img->Widget);
}

GtkWidget* Get_Image_Widget(Image *img)
{
    return img ? img->Widget : NULL;
}

/* ============================================================
   Dialogue fichier au clic
   ============================================================ */
static gboolean _on_clic_image(GtkWidget *widget, GdkEventButton *event,
                                gpointer data)
{
    (void)widget;
    if (event->button != 1) return FALSE;

    Image *img = (Image *)data;

    GtkWidget *dlg = gtk_file_chooser_dialog_new(
        "Choisir une image",
        NULL,
        GTK_FILE_CHOOSER_ACTION_OPEN,
        "Annuler", GTK_RESPONSE_CANCEL,
        "Ouvrir",  GTK_RESPONSE_ACCEPT,
        NULL);

    /* Filtre images uniquement */
    GtkFileFilter *filtre = gtk_file_filter_new();
    gtk_file_filter_set_name(filtre, "Images");
    gtk_file_filter_add_mime_type(filtre, "image/png");
    gtk_file_filter_add_mime_type(filtre, "image/jpeg");
    gtk_file_filter_add_mime_type(filtre, "image/gif");
    gtk_file_filter_add_mime_type(filtre, "image/bmp");
    gtk_file_filter_add_mime_type(filtre, "image/webp");
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dlg), filtre);

    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        gchar *chemin = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        Set_Image_Chemin(img, chemin);
        Recharger_Image (img);
        g_free(chemin);
    }

    gtk_widget_destroy(dlg);
    return TRUE;
}

void Activer_Image_Dialogue(Image *img)
{
    if (!img || !img->ImageGtk) return;

    gtk_widget_add_events(img->ImageGtk, GDK_BUTTON_PRESS_MASK);
    g_signal_connect(img->ImageGtk, "button-press-event",
                     G_CALLBACK(_on_clic_image), img);

    /* Curseur pointeur pour indiquer la cliquabilité */
    GdkCursor *cursor = gdk_cursor_new_for_display(
        gdk_display_get_default(), GDK_HAND2);
    gtk_widget_realize(img->ImageGtk);
    gdk_window_set_cursor(gtk_widget_get_window(img->ImageGtk), cursor);
    g_object_unref(cursor);
}

/* ============================================================
   Drag & Drop
   ============================================================ */
static void _on_drag_data_received(GtkWidget *widget,
                                    GdkDragContext *context,
                                    gint x, gint y,
                                    GtkSelectionData *selection_data,
                                    guint info, guint time,
                                    gpointer data)
{
    (void)widget; (void)x; (void)y; (void)info;

    Image *img = (Image *)data;

    gchar **uris = gtk_selection_data_get_uris(selection_data);
    if (!uris || !uris[0]) {
        gtk_drag_finish(context, FALSE, FALSE, time);
        return;
    }

    /* Convertir URI → chemin local */
    gchar *chemin = g_filename_from_uri(uris[0], NULL, NULL);
    if (chemin) {
        Set_Image_Chemin(img, chemin);
        Recharger_Image (img);
        g_free(chemin);
        gtk_drag_finish(context, TRUE, FALSE, time);
    } else {
        gtk_drag_finish(context, FALSE, FALSE, time);
    }

    g_strfreev(uris);
}

static void _on_drag_motion(GtkWidget *widget, GdkDragContext *context,
                              gint x, gint y, guint time, gpointer data)
{
    (void)x; (void)y; (void)data;
    gdk_drag_status(context, GDK_ACTION_COPY, time);
    gtk_widget_queue_draw(widget);
}

void Activer_Image_DragDrop(Image *img)
{
    if (!img || !img->ImageGtk) return;

    /* Cible acceptée : URI de fichier */
    GtkTargetEntry cibles[] = {
        { "text/uri-list", 0, 0 }
    };

    gtk_drag_dest_set(
        img->ImageGtk,
        GTK_DEST_DEFAULT_ALL,
        cibles, G_N_ELEMENTS(cibles),
        GDK_ACTION_COPY);

    g_signal_connect(img->ImageGtk, "drag-data-received",
                     G_CALLBACK(_on_drag_data_received), img);
    g_signal_connect(img->ImageGtk, "drag-motion",
                     G_CALLBACK(_on_drag_motion), img);
}