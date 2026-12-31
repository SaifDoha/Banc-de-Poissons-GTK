#include "button.h"
#include "ui_callbacks.h"   /* CORRECTION : déplacé ici en haut, pas en bas */
#include <stdlib.h>

/* ============================================================
   Callbacks prédéfinis
   ============================================================ */
static void _on_quitter(GtkWidget *w, gpointer data)
{
    (void)w; (void)data;
    gtk_main_quit();
}

static void _on_valider(GtkWidget *w, gpointer data)
{
    (void)w;
    Button *b = (Button *)data;
    if (!b->Fenetre) {
        g_warning("BTN_VALIDER : aucune fenêtre liée — appeler Set_Button_Fenetre()");
        return;
    }
    gtk_widget_destroy(b->Fenetre);
}

static void _on_annuler(GtkWidget *w, gpointer data)
{
    (void)w;
    Button *b = (Button *)data;
    if (!b->Fenetre) {
        g_warning("BTN_ANNULER : aucune fenêtre liée — appeler Set_Button_Fenetre()");
        return;
    }
    gtk_widget_hide(b->Fenetre);
}

static void _on_effacer(GtkWidget *w, gpointer data)
{
    (void)w;
    Button *b = (Button *)data;
    GtkWidget *parent = gtk_widget_get_parent(b->Widget);
    if (!parent || !GTK_IS_CONTAINER(parent)) return;
    GList *children = gtk_container_get_children(GTK_CONTAINER(parent));
    for (GList *l = children; l; l = l->next)
        if (GTK_IS_ENTRY(GTK_WIDGET(l->data)))
            gtk_entry_set_text(GTK_ENTRY(l->data), "");
    g_list_free(children);
}

static void _on_suivant(GtkWidget *w, gpointer data)
{
    (void)w;
    Button *b = (Button *)data;
    if (!b->FenetreSuivante) {
        g_warning("BTN_SUIVANT : aucune fenêtre suivante — appeler Set_Button_Fenetre_Suivante()");
        return;
    }
    if (b->Fenetre) gtk_widget_hide(b->Fenetre);
    gtk_widget_show_all(b->FenetreSuivante);
}

static void _on_retour(GtkWidget *w, gpointer data)
{
    (void)w;
    Button *b = (Button *)data;
    if (!b->FenetrePrecedente) {
        g_warning("BTN_RETOUR : aucune fenêtre précédente — appeler Set_Button_Fenetre_Precedente()");
        return;
    }
    if (b->Fenetre) gtk_widget_hide(b->Fenetre);
    gtk_widget_show_all(b->FenetrePrecedente);
}

/* ============================================================
   Table id → callback prédéfini
   ============================================================ */
typedef struct { const gchar *Id; void (*Cb)(GtkWidget *, gpointer); } _BtnMap;

static const _BtnMap _map[] = {
    { BTN_QUITTER, _on_quitter },
    { BTN_VALIDER, _on_valider },
    { BTN_ANNULER, _on_annuler },
    { BTN_EFFACER, _on_effacer },
    { BTN_SUIVANT, _on_suivant },
    { BTN_RETOUR,  _on_retour  },
    { NULL, NULL }
};

static void (*_get_cb(const gchar *id))(GtkWidget *, gpointer)
{
    for (int i = 0; _map[i].Id; i++)
        if (g_strcmp0(_map[i].Id, id) == 0)
            return _map[i].Cb;
    return NULL;
}

/* ============================================================
   CSS
   ============================================================ */
static void _apply_css(Button *b)
{
    GString *css = g_string_new("");

    g_string_append_printf(css, "button#%s {\n", b->Id);

    g_string_append(css,
        "  background-image: none;\n"
        "  box-shadow: none;\n");

    if (b->BgImage)
    {
        g_string_append_printf(css,
            "  background-image: url('%s');\n"
            "  background-size: cover;\n"
            "  background-position: center;\n",
            b->BgImage);
    }
    else
    {
        g_string_append_printf(css,
            "  background-color: %s;\n",
            b->ColorBg);
    }

    g_string_append_printf(css, "  border-color: %s;\n",  b->ColorBorder);
    g_string_append_printf(css, "  border-width: %dpx;\n", b->BorderSize);
    g_string_append_printf(css, "  border-radius: %dpx;\n", b->BorderRadius);
    g_string_append(css, "  border-style: solid;\n");

    if (b->text)
    {
        if (b->text->Font)
            g_string_append_printf(css, "  font-family: %s;\n", b->text->Font);
        if (b->text->FontSize > 0)
            g_string_append_printf(css, "  font-size: %dpx;\n", b->text->FontSize);
        if (b->text->Color)
            g_string_append_printf(css, "  color: %s;\n", b->text->Color);
        if (b->text->Bold)
            g_string_append(css, "  font-weight: bold;\n");
        if (b->text->Italic)
            g_string_append(css, "  font-style: italic;\n");
        if (b->text->Underline)
            g_string_append(css, "  text-decoration: underline;\n");
    }

    g_string_append(css, "}\n");

    g_string_append_printf(css,
        "button#%s:hover {\n"
        "  opacity: 0.85;\n"
        "}\n",
        b->Id);

    gtk_css_provider_load_from_data(b->Css, css->str, -1, NULL);
    gtk_style_context_add_provider_for_screen(
        gdk_screen_get_default(),
        GTK_STYLE_PROVIDER(b->Css),
        GTK_STYLE_PROVIDER_PRIORITY_USER);

    g_string_free(css, TRUE);
}

/* ============================================================
   Bridge : adapte AppCallback → signal GTK "clicked"
   ============================================================ */
static void _bridge_clicked(GtkWidget *w, gpointer data)
{
    (void)w;
    AppCallback fn = (AppCallback)data;
    if (fn) fn(NULL);
}

/* ============================================================
   Création / Destruction
   ============================================================ */
Button* Creer_Button(const gchar *id, const gchar *label)
{
    if (!id || !label) return NULL;

    Button *b = malloc(sizeof(Button));
    if (!b) return NULL;

    b->Widget  = gtk_button_new_with_label(label);
    b->Css     = gtk_css_provider_new();
    b->Id      = g_strdup(id);
    b->Label   = g_strdup(label);
    b->text    = Init_TextStyle_Default();
    b->lay     = Creer_Layout();
    b->BgImage = NULL;

    b->ColorBg      = g_strdup(BTN_BG_DEFAULT);
    b->ColorBorder  = g_strdup(BTN_BORDER_DEFAULT);
    b->BorderSize   = BTN_BORDER_SIZE_DEFAULT;
    b->BorderRadius = BTN_RADIUS_DEFAULT;
    b->Width        = BTN_WIDTH_DEFAULT;
    b->Height       = BTN_HEIGHT_DEFAULT;
    b->Sensible     = TRUE;

    b->Fenetre           = NULL;
    b->FenetreSuivante   = NULL;
    b->FenetrePrecedente = NULL;

    gtk_widget_set_name(b->Widget, id);
    gtk_widget_set_size_request(b->Widget, b->Width, b->Height);
    gtk_widget_set_sensitive(b->Widget, TRUE);

    /* CORRECTION : si l'id est prédéfini, brancher le callback.
       Sinon, ne rien faire — Set_Button_Action() branchera le sien.
       Le g_warning bloquant est supprimé : un id custom est valide. */
    void (*cb)(GtkWidget *, gpointer) = _get_cb(id);
    if (cb)
        g_signal_connect(b->Widget, "clicked", G_CALLBACK(cb), b);

    return b;
}

void Detruire_Button(Button *b)
{
    if (!b) return;
    g_free(b->Id);
    g_free(b->Label);
    g_free(b->ColorBg);
    g_free(b->ColorBorder);
    g_free(b->BgImage);
    if (b->text) Detruire_TextStyle(b->text);
    if (b->lay)  Detruire_Layout(b->lay);
    if (b->Css)  g_object_unref(b->Css);
    b->Widget = NULL;
    free(b);
}

/* ============================================================
   Label
   ============================================================ */
void Set_Button_Label(Button *b, const gchar *label)
{
    if (!b || !label) return;
    g_free(b->Label);
    b->Label = g_strdup(label);
    gtk_button_set_label(GTK_BUTTON(b->Widget), label);
}

/* ============================================================
   Apparence
   ============================================================ */
void Set_Button_BgColor     (Button *b, const gchar *c) { if (b && c) { g_free(b->ColorBg);     b->ColorBg     = g_strdup(c); } }
void Set_Button_BorderColor (Button *b, const gchar *c) { if (b && c) { g_free(b->ColorBorder); b->ColorBorder = g_strdup(c); } }
void Set_Button_BorderRadius(Button *b, gint r)          { if (b) b->BorderRadius = r; }
void Set_Button_BorderSize  (Button *b, gint s)          { if (b) b->BorderSize   = s; }

void Set_Button_Size(Button *b, gint w, gint h)
{
    if (!b) return;
    b->Width  = w;
    b->Height = h;
    gtk_widget_set_size_request(b->Widget, w, h);
}

/* ============================================================
   État
   ============================================================ */
void Set_Button_Sensible(Button *b, gboolean s)
{
    if (!b) return;
    b->Sensible = s;
    gtk_widget_set_sensitive(b->Widget, s);
}

/* ============================================================
   Liens externes
   ============================================================ */
void Set_Button_Fenetre           (Button *b, GtkWidget *f) { if (b) b->Fenetre           = f; }
void Set_Button_Fenetre_Suivante  (Button *b, GtkWidget *f) { if (b) b->FenetreSuivante   = f; }
void Set_Button_Fenetre_Precedente(Button *b, GtkWidget *f) { if (b) b->FenetrePrecedente = f; }

/* ============================================================
   Style + Affichage
   ============================================================ */
void Appliquer_Button_Style(Button *b)
{
    if (!b) return;
    if (b->lay) Appliquer_Layout(b->lay, b->Widget);
    _apply_css(b);
}

void Afficher_Button(Button *b)
{
    if (!b || !b->Widget) return;
    gtk_widget_show_all(b->Widget);
}

/* ============================================================
   Action (registre ui_callbacks)
   ============================================================ */
void Set_Button_Action(Button *b, const gchar *nom_action)
{
    if (!b || !nom_action) return;

    AppCallback fn = CB_Resoudre(nom_action);
    if (!fn) {
        g_warning("Set_Button_Action : action '%s' non trouvée dans le registre", nom_action);
        return;
    }

    g_signal_connect(b->Widget, "clicked",
                     G_CALLBACK(_bridge_clicked), (gpointer)fn);
}

/* ============================================================
   Fond image (overlay pixbuf)
   ============================================================ */
void Set_Button_Background(Button *b, const gchar *image_path)
{
    if (!b || !image_path) return;

    GError    *error  = NULL;
    GdkPixbuf *pixbuf = gdk_pixbuf_new_from_file(image_path, &error);
    if (error) {
        g_warning("Set_Button_Background : impossible de charger '%s' : %s",
                  image_path, error->message);
        g_error_free(error);
        return;
    }

    if (b->Width > 0 && b->Height > 0) {
        GdkPixbuf *scaled = gdk_pixbuf_scale_simple(
                                pixbuf, b->Width, b->Height,
                                GDK_INTERP_BILINEAR);
        g_object_unref(pixbuf);
        pixbuf = scaled;
    }

    GtkWidget *overlay = gtk_overlay_new();
    GtkWidget *img     = gtk_image_new_from_pixbuf(pixbuf);
    GtkWidget *lbl     = gtk_label_new(b->Label);

    gtk_widget_set_halign(lbl, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(lbl, GTK_ALIGN_CENTER);

    gtk_container_add(GTK_CONTAINER(overlay), img);
    gtk_overlay_add_overlay(GTK_OVERLAY(overlay), lbl);

    GtkWidget *old = gtk_bin_get_child(GTK_BIN(b->Widget));
    if (old) gtk_container_remove(GTK_CONTAINER(b->Widget), old);
    gtk_container_add(GTK_CONTAINER(b->Widget), overlay);
    gtk_widget_show_all(overlay);

    g_free(b->BgImage);
    b->BgImage = g_strdup(image_path);

    g_object_unref(pixbuf);
}
