#include "headerbar.h"
#include <string.h>

/* ============================================================
   Tooltips automatiques
   ============================================================ */
static const gchar *_get_tooltip(const gchar *icon)
{
    if (g_strcmp0(icon, ICON_RETOUR)   == 0) return "Retour";
    if (g_strcmp0(icon, ICON_SUIVANT)  == 0) return "Suivant";
    if (g_strcmp0(icon, ICON_HOME)     == 0) return "Accueil";
    if (g_strcmp0(icon, ICON_CHERCHER) == 0) return "Rechercher";
    if (g_strcmp0(icon, ICON_SUPPRIMER)== 0) return "Supprimer";
    if (g_strcmp0(icon, ICON_THEME)    == 0) return "Changer le thème";
    return NULL;
}

/* ============================================================
   Callbacks
   ============================================================ */
static void _on_retour(GtkWidget *w, gpointer data)
{
    HeaderBar *hb = data;
    if (!hb || !hb->Stack) return;
    GtkWidget *visible  = gtk_stack_get_visible_child(GTK_STACK(hb->Stack));
    GList     *children = gtk_container_get_children(GTK_CONTAINER(hb->Stack));
    GList     *current  = g_list_find(children, visible);
    if (current && current->prev)
        gtk_stack_set_visible_child(GTK_STACK(hb->Stack), current->prev->data);
    g_list_free(children);
}

static void _on_suivant(GtkWidget *w, gpointer data)
{
    HeaderBar *hb = data;
    if (!hb || !hb->Stack) return;
    GtkWidget *visible  = gtk_stack_get_visible_child(GTK_STACK(hb->Stack));
    GList     *children = gtk_container_get_children(GTK_CONTAINER(hb->Stack));
    GList     *current  = g_list_find(children, visible);
    if (current && current->next)
        gtk_stack_set_visible_child(GTK_STACK(hb->Stack), current->next->data);
    g_list_free(children);
}

static void _on_home(GtkWidget *w, gpointer data)
{
    HeaderBar *hb = data;
    if (!hb || !hb->Stack) return;
    gtk_stack_set_visible_child_name(GTK_STACK(hb->Stack), "home");
}

static void _on_chercher(GtkWidget *w, gpointer data)
{
    HeaderBar *hb = data;
    if (!hb || !hb->SearchBar) return;
    gboolean mode = gtk_search_bar_get_search_mode(GTK_SEARCH_BAR(hb->SearchBar));
    gtk_search_bar_set_search_mode(GTK_SEARCH_BAR(hb->SearchBar), !mode);
}

static void _on_supprimer(GtkWidget *w, gpointer data)
{
    GtkWidget *dialog = gtk_message_dialog_new(NULL,
                            GTK_DIALOG_MODAL,
                            GTK_MESSAGE_WARNING,
                            GTK_BUTTONS_YES_NO,
                            "Voulez-vous supprimer cet élément ?");
    gint rep = gtk_dialog_run(GTK_DIALOG(dialog));
    if (rep == GTK_RESPONSE_YES)
        g_print("Suppression confirmée\n");
    gtk_widget_destroy(dialog);
}

static void _on_theme(GtkWidget *w, gpointer data)
{
    GtkSettings *settings = gtk_settings_get_default();
    gboolean dark;
    g_object_get(settings, "gtk-application-prefer-dark-theme", &dark, NULL);
    g_object_set(settings, "gtk-application-prefer-dark-theme", !dark, NULL);
}

/* ============================================================
   Mapping icône -> callback
   ============================================================ */
typedef struct {
    const gchar *icon;
    void (*callback)(GtkWidget *, gpointer);
} IconMap;

static const IconMap _map[] = {
    { ICON_RETOUR,    _on_retour    },
    { ICON_SUIVANT,   _on_suivant   },
    { ICON_HOME,      _on_home      },
    { ICON_CHERCHER,  _on_chercher  },
    { ICON_SUPPRIMER, _on_supprimer },
    { ICON_THEME,     _on_theme     },
    { NULL, NULL }
};

static void (*_get_callback(const gchar *icon))(GtkWidget*, gpointer)
{
    for (int i = 0; _map[i].icon != NULL; i++)
        if (g_strcmp0(icon, _map[i].icon) == 0)
            return _map[i].callback;
    return NULL;
}

/* ============================================================
   CSS interne
   ============================================================ */
static void _apply_css(HeaderBar *hb)
{
    if (!hb->Css || !hb->Widget) return;

    GString *css = g_string_new("");
    g_string_append(css, "headerbar.myheader { ");

    if (hb->BgColor) {
        g_string_append_printf(css, "background-color: %s; ", hb->BgColor);
        g_string_append(css, "background-image: none; ");
        g_string_append(css, "box-shadow: none; ");
        g_string_append(css, "border-color: rgba(0,0,0,0.2); ");
    }

    if (hb->Height > 0)
        g_string_append_printf(css, "min-height: %dpx; ", hb->Height);

    g_string_append(css, "}\n");

    if (hb->TitleStyle) {
        g_string_append(css, "headerbar.myheader label { ");
        if (hb->TitleStyle->Color)
            g_string_append_printf(css, "color: %s; ", hb->TitleStyle->Color);
        if (hb->TitleStyle->FontSize > 0)
            g_string_append_printf(css, "font-size: %dpx; ", hb->TitleStyle->FontSize);
        if (hb->TitleStyle->Bold)
            g_string_append(css, "font-weight: bold; ");
        g_string_append(css, "}");
    }

    gtk_css_provider_load_from_data(hb->Css, css->str, -1, NULL);
    gtk_style_context_add_provider(
        gtk_widget_get_style_context(hb->Widget),
        GTK_STYLE_PROVIDER(hb->Css),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    g_string_free(css, TRUE);
}

/* ============================================================
   Création / Destruction
   ============================================================ */
HeaderBar* Creer_HeaderBar(const gchar *id, const gchar *titre)
{
    HeaderBar *hb = g_malloc0(sizeof(HeaderBar));
    if (!hb) return NULL;

    hb->Widget = gtk_header_bar_new();
    hb->Css    = gtk_css_provider_new();

    hb->Id    = g_strdup(id);
    hb->Titre = g_strdup(titre);

    hb->Height     = HEADERBAR_HEIGHT_DEFAULT;
    hb->BgColor    = g_strdup(HEADERBAR_BG_DEFAULT);
    hb->Icon       = NULL;
    hb->IconWidget = NULL;

    hb->lay = Creer_Layout();
    hb->Toggle_Close = TRUE;

    gtk_style_context_add_class(
        gtk_widget_get_style_context(hb->Widget), "myheader");
    gtk_style_context_add_provider(
        gtk_widget_get_style_context(hb->Widget),
        GTK_STYLE_PROVIDER(hb->Css),
        GTK_STYLE_PROVIDER_PRIORITY_USER);

    gtk_header_bar_set_title(GTK_HEADER_BAR(hb->Widget), titre);
    gtk_header_bar_set_show_close_button(GTK_HEADER_BAR(hb->Widget), TRUE);

    return hb;
}

void Detruire_HeaderBar(HeaderBar *hb)
{
    if (!hb) return;
    g_free(hb->Id);
    g_free(hb->Titre);
    g_free(hb->SousTitre);
    g_free(hb->BgColor);
    if (hb->Css) { g_object_unref(hb->Css); hb->Css = NULL; }
    if (hb->lay) { Detruire_Layout(hb->lay); hb->lay = NULL; }
    g_free(hb);
}

/* ============================================================
   Setters
   ============================================================ */
void Set_HeaderBar_Titre(HeaderBar *hb, const gchar *titre)
{
    if (!hb) return;
    g_free(hb->Titre);
    hb->Titre = g_strdup(titre);
    gtk_header_bar_set_title(GTK_HEADER_BAR(hb->Widget), titre);
}

void Set_HeaderBar_SousTitre(HeaderBar *hb, const gchar *st)
{
    if (!hb) return;
    g_free(hb->SousTitre);
    hb->SousTitre = g_strdup(st);
    gtk_header_bar_set_subtitle(GTK_HEADER_BAR(hb->Widget), st);
}

void Set_HeaderBar_TitleStyle(HeaderBar *hb, TextStyle *ts)
{
    if (!hb) return;
    hb->TitleStyle = ts;
    _apply_css(hb);
}

void Set_HeaderBar_BgColor(HeaderBar *hb, const gchar *color)
{
    if (!hb) return;
    g_free(hb->BgColor);
    hb->BgColor = g_strdup(color);
}

void Set_HeaderBar_Icon(HeaderBar *hb, const gchar *icon_path, gint taille)
{
    if (!hb || !icon_path) return;

    /* Stocker le chemin (pour l'icône fenêtre dans Ajouter_Widget_Fenetre) */
    g_free(hb->Icon);
    hb->Icon = g_strdup(icon_path);
    g_object_set_data_full(G_OBJECT(hb->Widget), "hb-icon-path",
                           g_strdup(icon_path), g_free);

    /* Supprimer l'ancienne image si elle existe déjà */
    if (hb->IconWidget) {
        gtk_widget_destroy(hb->IconWidget);
        hb->IconWidget = NULL;
    }

    /* Charger et redimensionner l'image */
    gint px = (taille > 0) ? taille : 28;
    GdkPixbuf *buf = gdk_pixbuf_new_from_file_at_scale(
                         icon_path, px, px, TRUE, NULL);

    if (buf) {
        hb->IconWidget = gtk_image_new_from_pixbuf(buf);
        g_object_unref(buf);
    } else {
        /* Fallback : icône système si le fichier est introuvable */
        hb->IconWidget = gtk_image_new_from_icon_name(
                             "image-missing", GTK_ICON_SIZE_LARGE_TOOLBAR);
    }

    /* Ajouter l'image à gauche dans la HeaderBar */
    gtk_header_bar_pack_start(GTK_HEADER_BAR(hb->Widget), hb->IconWidget);
    gtk_widget_show(hb->IconWidget);
}

void Set_HeaderBar_Height(HeaderBar *hb, gint height)
{
    if (hb) hb->Height = height;
}

void Set_HeaderBar_Stack(HeaderBar *hb, GtkWidget *stack)
{
    if (hb) hb->Stack = stack;
}

void Set_HeaderBar_SearchBar(HeaderBar *hb, GtkWidget *sb)
{
    if (hb) hb->SearchBar = sb;
}

void Set_HeaderBar_Toggles(HeaderBar *hb, gboolean min, gboolean max, gboolean close)
{
    if (!hb) return;
    hb->Toggle_Min   = min;
    hb->Toggle_Max   = max;
    hb->Toggle_Close = close;
    gtk_header_bar_set_show_close_button(GTK_HEADER_BAR(hb->Widget), close);
}

/* ============================================================
   Boutons
   ============================================================ */
void HeaderBar_Add_Button(HeaderBar *hb, const gchar *icon_name, IconPosition position)
{
    if (!hb || !icon_name) return;

    GtkWidget *button = gtk_button_new_from_icon_name(icon_name, GTK_ICON_SIZE_BUTTON);
    gtk_button_set_relief(GTK_BUTTON(button), GTK_RELIEF_NONE);
    gtk_style_context_add_class(gtk_widget_get_style_context(button), "flat");

    const gchar *tip = _get_tooltip(icon_name);
    if (tip) gtk_widget_set_tooltip_text(button, tip);

    void (*cb)(GtkWidget*, gpointer) = _get_callback(icon_name);
    if (cb) g_signal_connect(button, "clicked", G_CALLBACK(cb), hb);

    if (position == ICON_GAUCHE)
        gtk_header_bar_pack_start(GTK_HEADER_BAR(hb->Widget), button);
    else
        gtk_header_bar_pack_end(GTK_HEADER_BAR(hb->Widget), button);

    gtk_widget_show(button);
}

/* ============================================================
   Application + Affichage
   ============================================================ */
void Appliquer_HeaderBar_Style(HeaderBar *hb)
{
    if (!hb || !hb->Widget) return;
    if (hb->lay) Appliquer_Layout(hb->lay, hb->Widget);
    _apply_css(hb);
    gtk_widget_queue_draw(hb->Widget);
}

void Afficher_HeaderBar(HeaderBar *hb)
{
    if (hb && hb->Widget)
        gtk_widget_show_all(hb->Widget);
}
