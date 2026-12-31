#include "searchbar.h"
#include <stdlib.h>
#include <string.h>

/* ============================================================
   Contexte filtre GtkTreeModelFilter
   ============================================================ */
typedef struct {
    gchar *texte_min;
} FiltreCtx;

static void _filtreCtx_free(gpointer p)
{
    FiltreCtx *ctx = (FiltreCtx *)p;
    if (!ctx) return;
    g_free(ctx->texte_min);
    g_free(ctx);
}

/* ============================================================
   Fonction de visibilité pour GtkTreeModelFilter
   ============================================================ */
static gboolean _filter_func(GtkTreeModel *model,
                              GtkTreeIter  *iter,
                              gpointer      data)
{
    FiltreCtx *ctx = (FiltreCtx *)data;
    if (!ctx || !ctx->texte_min || strlen(ctx->texte_min) == 0)
        return TRUE;

    gint nb_col = gtk_tree_model_get_n_columns(model);
    for (gint c = 0; c < nb_col; c++) {
        if (gtk_tree_model_get_column_type(model, c) != G_TYPE_STRING)
            continue;
        gchar *val = NULL;
        gtk_tree_model_get(model, iter, c, &val, -1);
        if (!val) continue;
        gchar    *val_min = g_utf8_casefold(val, -1);
        gboolean  trouve  = strstr(val_min, ctx->texte_min) != NULL;
        g_free(val_min);
        g_free(val);
        if (trouve) return TRUE;
    }
    return FALSE;
}

/* ============================================================
   Appliquer filtre sur GtkTreeView
   ============================================================ */
static void _appliquer_filtre_treeview(GtkTreeView *vue,
                                        const gchar *texte_min)
{
    GtkTreeModel *model = gtk_tree_view_get_model(vue);
    if (!model) return;

    if (!GTK_IS_TREE_MODEL_FILTER(model)) {
        FiltreCtx    *ctx    = g_new0(FiltreCtx, 1);
        ctx->texte_min       = g_strdup(texte_min);
        GtkTreeModel *filtre = gtk_tree_model_filter_new(model, NULL);
        gtk_tree_model_filter_set_visible_func(
            GTK_TREE_MODEL_FILTER(filtre),
            _filter_func, ctx, _filtreCtx_free);
        g_object_set_data(G_OBJECT(filtre), "filtre_ctx", ctx);
        gtk_tree_view_set_model(vue, filtre);
        g_object_unref(filtre);
    } else {
        FiltreCtx *ctx = (FiltreCtx *)g_object_get_data(
                             G_OBJECT(model), "filtre_ctx");
        if (ctx) {
            g_free(ctx->texte_min);
            ctx->texte_min = g_strdup(texte_min);
        }
        gtk_tree_model_filter_refilter(GTK_TREE_MODEL_FILTER(model));
    }
}

/* ============================================================
   Vérifier si un widget contient le texte
   ============================================================ */
static gboolean _widget_contient(GtkWidget *w, const gchar *texte_min)
{
    const gchar *texte = NULL;
    if (GTK_IS_LABEL(w))  texte = gtk_label_get_text(GTK_LABEL(w));
    if (GTK_IS_ENTRY(w))  texte = gtk_entry_get_text(GTK_ENTRY(w));
    if (GTK_IS_BUTTON(w)) texte = gtk_button_get_label(GTK_BUTTON(w));

    if (texte) {
        gchar    *t  = g_utf8_casefold(texte, -1);
        gboolean  ok = strstr(t, texte_min) != NULL;
        g_free(t);
        if (ok) return TRUE;
    }

    if (GTK_IS_CONTAINER(w)) {
        GList *enfants = gtk_container_get_children(GTK_CONTAINER(w));
        for (GList *l = enfants; l; l = l->next) {
            if (_widget_contient(GTK_WIDGET(l->data), texte_min)) {
                g_list_free(enfants);
                return TRUE;
            }
        }
        g_list_free(enfants);
    }
    return FALSE;
}

/* ============================================================
   Chercher GtkTreeView récursivement
   ============================================================ */
static GtkTreeView *_trouver_treeview(GtkWidget *w)
{
    if (GTK_IS_TREE_VIEW(w)) return GTK_TREE_VIEW(w);
    if (GTK_IS_BIN(w)) {
        GtkWidget *enfant = gtk_bin_get_child(GTK_BIN(w));
        if (enfant) return _trouver_treeview(enfant);
    }
    if (GTK_IS_CONTAINER(w)) {
        GList *enfants = gtk_container_get_children(GTK_CONTAINER(w));
        for (GList *l = enfants; l; l = l->next) {
            GtkTreeView *vue = _trouver_treeview(GTK_WIDGET(l->data));
            if (vue) { g_list_free(enfants); return vue; }
        }
        g_list_free(enfants);
    }
    return NULL;
}

/* ============================================================
   Filtrer le conteneur cible
   ============================================================ */
static void _filtrer_conteneur(GtkWidget *conteneur, const gchar *texte_min)
{
    if (!conteneur) return;

    if (GTK_IS_TREE_VIEW(conteneur)) {
        _appliquer_filtre_treeview(GTK_TREE_VIEW(conteneur), texte_min);
        return;
    }
    if (GTK_IS_SCROLLED_WINDOW(conteneur)) {
        GtkWidget *enfant = gtk_bin_get_child(GTK_BIN(conteneur));
        if (enfant) _filtrer_conteneur(enfant, texte_min);
        return;
    }
    if (GTK_IS_LIST_BOX(conteneur)) {
        GList *rows = gtk_container_get_children(GTK_CONTAINER(conteneur));
        for (GList *l = rows; l; l = l->next) {
            GtkWidget *row = GTK_WIDGET(l->data);
            if (strlen(texte_min) == 0 || _widget_contient(row, texte_min))
                gtk_widget_show(row);
            else
                gtk_widget_hide(row);
        }
        g_list_free(rows);
        return;
    }

    GtkTreeView *vue = _trouver_treeview(conteneur);
    if (vue) {
        _appliquer_filtre_treeview(vue, texte_min);
        return;
    }

    if (!GTK_IS_CONTAINER(conteneur)) return;
    GList *enfants = gtk_container_get_children(GTK_CONTAINER(conteneur));
    for (GList *l = enfants; l; l = l->next) {
        GtkWidget *enfant = GTK_WIDGET(l->data);
        if (GTK_IS_MENU_BAR(enfant)) continue;
        if (strlen(texte_min) == 0 || _widget_contient(enfant, texte_min))
            gtk_widget_show(enfant);
        else
            gtk_widget_hide(enfant);
    }
    g_list_free(enfants);
}

/* ============================================================
   Callback recherche en temps réel
   ============================================================ */
static void _on_recherche(GtkSearchEntry *entree, gpointer data)
{
    SearchBar   *sb        = (SearchBar *)data;
    if (!sb->Conteneur) return;
    const gchar *texte     = gtk_entry_get_text(GTK_ENTRY(entree));
    gchar       *texte_min = g_utf8_casefold(texte, -1);
    _filtrer_conteneur(sb->Conteneur, texte_min);
    g_free(texte_min);
}

/* ============================================================
   CSS
   ============================================================ */
static void _apply_css(SearchBar *sb)
{
    if (!sb->Css) sb->Css = gtk_css_provider_new();

    const gchar *fond    = sb->CouleurFond    ? sb->CouleurFond    : SEARCH_COULEUR_FOND;
    const gchar *texte   = sb->CouleurTexte   ? sb->CouleurTexte   : SEARCH_COULEUR_TEXTE;
    const gchar *focus   = SEARCH_COULEUR_FOND_FOCUS;
    const gchar *bordure = sb->CouleurBordure ? sb->CouleurBordure : SEARCH_COULEUR_BORDURE;
    gint rayon   = sb->RayonBordure > 0 ? sb->RayonBordure : SEARCH_RAYON_DEFAUT;
    gint hauteur = sb->Hauteur      > 0 ? sb->Hauteur      : SEARCH_HAUTEUR_DEFAUT;

    GString *css = g_string_new("");
    g_string_append_printf(css,
        "#%s entry {\n"
        "  background-color: %s;\n"
        "  color: %s;\n"
        "  border: 1px solid %s;\n"
        "  border-radius: %dpx;\n"
        "  padding: 4px 10px;\n"
        "  min-height: %dpx;\n"
        "}\n"
        "#%s entry:focus {\n"
        "  background-color: %s;\n"
        "  border: 2px solid %s;\n"
        "}\n",
        sb->Id, fond, texte, bordure, rayon, hauteur,
        sb->Id, focus, bordure);

    if (sb->StyleTexte) {
        g_string_append_printf(css, "#%s entry {\n", sb->Id);
        if (sb->StyleTexte->Font)
            g_string_append_printf(css, "  font-family: %s;\n",
                                   sb->StyleTexte->Font);
        if (sb->StyleTexte->FontSize > 0)
            g_string_append_printf(css, "  font-size: %dpx;\n",
                                   sb->StyleTexte->FontSize);
        g_string_append(css, "}\n");
    }

    gtk_css_provider_load_from_data(sb->Css, css->str, -1, NULL);
    gtk_style_context_add_provider_for_screen(
        gdk_screen_get_default(),
        GTK_STYLE_PROVIDER(sb->Css),
        GTK_STYLE_PROVIDER_PRIORITY_USER);
    g_string_free(css, TRUE);
}

/* ============================================================
   Création / Destruction
   ============================================================ */
SearchBar* Creer_SearchBar(const gchar *id)
{
    if (!id) return NULL;

    SearchBar *sb        = malloc(sizeof(SearchBar));
    if (!sb) return NULL;

    sb->Widget           = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    sb->Entree           = gtk_search_entry_new();
    sb->Css              = gtk_css_provider_new();
    sb->Id               = g_strdup(id);
    sb->Placeholder      = g_strdup("Rechercher...");
    sb->Largeur          = SEARCH_LARGEUR_DEFAUT;
    sb->Hauteur          = SEARCH_HAUTEUR_DEFAUT;
    sb->Conteneur        = NULL;
    sb->CouleurFond      = g_strdup(SEARCH_COULEUR_FOND);
    sb->CouleurTexte     = g_strdup(SEARCH_COULEUR_TEXTE);
    sb->CouleurBordure   = g_strdup(SEARCH_COULEUR_BORDURE);
    sb->RayonBordure     = SEARCH_RAYON_DEFAUT;
    sb->StyleTexte       = NULL;
    sb->lay              = Creer_Layout();

    gtk_widget_set_name(sb->Widget, sb->Id);
    return sb;
}

void Construire_SearchBar(SearchBar *sb)
{
    if (!sb) return;

    gtk_entry_set_placeholder_text(GTK_ENTRY(sb->Entree), sb->Placeholder);
    gtk_widget_set_size_request(sb->Entree, sb->Largeur, sb->Hauteur);

    g_signal_connect(sb->Entree, "search-changed",
                     G_CALLBACK(_on_recherche), sb);

    gtk_box_pack_start(GTK_BOX(sb->Widget), sb->Entree, TRUE, TRUE, 0);
    _apply_css(sb);

    if (sb->lay) Appliquer_Layout(sb->lay, sb->Widget);
    gtk_widget_show_all(sb->Widget);
}

void Detruire_SearchBar(SearchBar *sb)
{
    if (!sb) return;
    g_free(sb->Id);
    g_free(sb->Placeholder);
    g_free(sb->CouleurFond);
    g_free(sb->CouleurTexte);
    g_free(sb->CouleurBordure);
    if (sb->StyleTexte) Detruire_TextStyle(sb->StyleTexte);
    if (sb->Css)        g_object_unref(sb->Css);
    if (sb->lay)        Detruire_Layout(sb->lay);
    sb->Widget = NULL;
    free(sb);
}

/* ============================================================
   Configuration
   ============================================================ */
void Set_SearchBar_Placeholder(SearchBar *sb, const gchar *texte)
{
    if (!sb || !texte) return;
    g_free(sb->Placeholder);
    sb->Placeholder = g_strdup(texte);
}

void Set_SearchBar_Taille(SearchBar *sb, gint largeur, gint hauteur)
{
    if (!sb) return;
    sb->Largeur = largeur;
    sb->Hauteur = hauteur;
}

void Set_SearchBar_Conteneur(SearchBar *sb, GtkWidget *conteneur)
{
    if (!sb) return;
    sb->Conteneur = conteneur;
}

/* ============================================================
   Texte saisi
   ============================================================ */
const gchar* Get_SearchBar_Texte(SearchBar *sb)
{
    if (!sb || !sb->Entree) return "";
    return gtk_entry_get_text(GTK_ENTRY(sb->Entree));
}

void Vider_SearchBar(SearchBar *sb)
{
    if (!sb || !sb->Entree) return;
    gtk_entry_set_text(GTK_ENTRY(sb->Entree), "");
}

/* ============================================================
   Style
   ============================================================ */
void Set_SearchBar_CouleurFond(SearchBar *sb, const gchar *couleur)
{
    if (!sb || !couleur) return;
    g_free(sb->CouleurFond);
    sb->CouleurFond = g_strdup(couleur);
}

void Set_SearchBar_CouleurTexte(SearchBar *sb, const gchar *couleur)
{
    if (!sb || !couleur) return;
    g_free(sb->CouleurTexte);
    sb->CouleurTexte = g_strdup(couleur);
}

void Set_SearchBar_CouleurBordure(SearchBar *sb, const gchar *couleur)
{
    if (!sb || !couleur) return;
    g_free(sb->CouleurBordure);
    sb->CouleurBordure = g_strdup(couleur);
}

void Set_SearchBar_RayonBordure(SearchBar *sb, gint rayon)
{
    if (!sb) return;
    sb->RayonBordure = rayon;
}

/* ============================================================
   Intégration
   ============================================================ */
void Attacher_SearchBar_Box(SearchBar *sb, GtkWidget *box)
{
    if (!sb || !box) return;
    gtk_box_pack_start(GTK_BOX(box), sb->Widget, FALSE, FALSE, 0);
    gtk_widget_show(sb->Widget);
}