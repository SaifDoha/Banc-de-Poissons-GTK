#include "ui_panel.h"
#include "bandes.h"
#include "boids.h"
#include "types_poissons.h"
#include "rendu_bp.h"
#include "dialogbox.h"
#include "actions_poisson.h"
#include "sousmenu.h"
#include "ui_callbacks.h"
#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* Référence vers le sous-menu "Types de poissons" pour l'ajout dynamique */
static SousMenu *_g_menu_types = NULL;
static int       _menu_types_count = 0;
GtkWidget *g_panel_list   = NULL;
GtkWidget *g_panel_window = NULL;

static GtkWidget *_notebook      = NULL;
static GtkWidget *_listbox[NB_TYPES_MAX];
static int        _nb_onglets    = 0;
static char _fusion_msg[256] = "";
static int  _fusion_timer    = 0;
enum { RESPONSE_SUPPRIMER_POISSON_BASE = 1000 };
typedef struct {
    int    nb_bandes;
    int    nb_poissons;
    double vitesse_moy;
    int    nb_par_type[NB_TYPES_MAX];
} Snapshot;

static Snapshot _last_snap = {0};

static double _vitesse_moyenne(void)
{
    double total = 0.0; int n = 0;
    for (Bande *b = App->bandes; b; b = b->next)
        for (Fish *f = b->poissons; f; f = f->next)
            if (f->alive) { total += vec_norm(f->velocity); n++; }
    return (n > 0) ? total / n : 0.0;
}

static void _prendre_snapshot(void)
{
    _last_snap.nb_bandes   = 0;
    _last_snap.nb_poissons = 0;
    _last_snap.vitesse_moy = _vitesse_moyenne();
    for (int t = 0; t < NB_TYPES; t++) _last_snap.nb_par_type[t] = 0;
    for (Bande *b = App->bandes; b; b = b->next) {
        if (b->taille > 0) {
            _last_snap.nb_bandes++;
            _last_snap.nb_poissons += b->taille;
            if (b->type >= 0 && b->type < NB_TYPES)
                _last_snap.nb_par_type[b->type] += b->taille;
        }
    }
}

static void _hex_to_rgb(const char *hex, double *r, double *g, double *b)
{
    unsigned int ri = 0, gi = 0, bi = 0;
    if (hex && hex[0] == '#')
        sscanf(hex + 1, "%02x%02x%02x", &ri, &gi, &bi);
    *r = ri / 255.0; *g = gi / 255.0; *b = bi / 255.0;
}

static int _hex_css_valide(const char *hex)
{
    if (!hex || hex[0] != '#' || strlen(hex) != 7) return 0;
    for (int i = 1; i < 7; i++) {
        char c = hex[i];
        if (!((c >= '0' && c <= '9') ||
              (c >= 'a' && c <= 'f') ||
              (c >= 'A' && c <= 'F')))
            return 0;
    }
    return 1;
}

static const char *_couleur_css(const char *hex)
{
    return _hex_css_valide(hex) ? hex : "#888888";
}

static int _texte_blanc(double r, double g, double b)
{
    return (0.299*r + 0.587*g + 0.114*b) < 0.55;
}

static void _cb_reponse_poisson(GtkWidget *btn, gpointer dlg)
{
    int response_id = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(btn), "response-id"));
    gtk_dialog_response(GTK_DIALOG(dlg), response_id);
}

/* ============================================================
   LIGNE BANDE — carte individuelle avec fond coloré espèce
   ============================================================ */
static GtkWidget *_ligne_bande(Bande *b, int index)
{
    double vit_moy = 0.0; int n = 0;
    for (Fish *f = b->poissons; f; f = f->next)
        if (f->alive) { vit_moy += vec_norm(f->velocity); n++; }
    if (n > 0) vit_moy /= n;

    double vmax = (b->type >= 0 && b->type < NB_TYPES)
                ? TYPES_POISSONS[b->type].vitesse_max * b->vitesse_propre : 0.0;

    /* ── Couleur de l'espèce ── */
    const char *hex = (b->type >= 0 && b->type < NB_TYPES)
                    ? _couleur_css(TYPES_POISSONS[b->type].couleur_chef) : "#888888";
    double r, g, bv;
    _hex_to_rgb(hex, &r, &g, &bv);
    int blanc = _texte_blanc(r, g, bv);
    (void)blanc;

    /* ── Carte (frame avec fond coloré translucide) ── */
    GtkWidget *row   = gtk_list_box_row_new();

    GtkWidget *card  = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    gtk_widget_set_margin_start (card, 6);
    gtk_widget_set_margin_end   (card, 6);
    gtk_widget_set_margin_top   (card, 4);
    gtk_widget_set_margin_bottom(card, 4);

    /* Fond de la carte : couleur de l'espèce à 12% d'opacité */
    char css_card[512];
    snprintf(css_card, sizeof(css_card),
        "box.bande-card {"
        "  background-color: rgba(%d,%d,%d,0.12);"
        "  border-left: 3px solid %s;"
        "  border-radius: 4px;"
        "  padding: 5px 8px;"
        "}",
        (int)(r*255), (int)(g*255), (int)(bv*255), hex);
    GtkCssProvider *prov = gtk_css_provider_new();
    gtk_css_provider_load_from_data(prov, css_card, -1, NULL);
    gtk_style_context_add_provider(gtk_widget_get_style_context(card),
        GTK_STYLE_PROVIDER(prov), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    gtk_style_context_add_class(gtk_widget_get_style_context(card), "bande-card");
    g_object_unref(prov);

    /* ── Ligne 1 : titre bande ── */
    GtkWidget *hbox_top = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);

    /* Puce colorée */
    GtkWidget *puce = gtk_drawing_area_new();
    gtk_widget_set_size_request(puce, 8, 8);
    {
        char css_puce[128];
        snprintf(css_puce, sizeof(css_puce),
            "* { background-color: %s; border-radius: 4px; }", hex);
        GtkCssProvider *pp = gtk_css_provider_new();
        gtk_css_provider_load_from_data(pp, css_puce, -1, NULL);
        gtk_style_context_add_provider(gtk_widget_get_style_context(puce),
            GTK_STYLE_PROVIDER(pp), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
        g_object_unref(pp);
    }
    gtk_box_pack_start(GTK_BOX(hbox_top), puce, FALSE, FALSE, 0);

    char titre[64];
    snprintf(titre, sizeof(titre), "Bande #%d — %d poisson%s",
        index, b->taille, b->taille > 1 ? "s" : "");
    GtkWidget *lbl_titre = gtk_label_new(NULL);
    char markup_titre[128];
    snprintf(markup_titre, sizeof(markup_titre),
    "<b><small><span foreground='#141313'>%s</span></small></b>", titre);
    gtk_label_set_markup(GTK_LABEL(lbl_titre), markup_titre);
    gtk_label_set_xalign(GTK_LABEL(lbl_titre), 0.0f);
    gtk_box_pack_start(GTK_BOX(hbox_top), lbl_titre, TRUE, TRUE, 0);

    /* Badge chef */
    if (b->chef) {
        GtkWidget *badge = gtk_label_new(NULL);
        gtk_label_set_markup(GTK_LABEL(badge), "<small><span foreground='#000000'>★ chef</span></small>");
        gtk_box_pack_end(GTK_BOX(hbox_top), badge, FALSE, FALSE, 0);
    }
    gtk_box_pack_start(GTK_BOX(card), hbox_top, FALSE, FALSE, 0);

    /* ── Ligne 2 : stats ── */
    char stats[128];
    snprintf(stats, sizeof(stats),
        "Vitesse: %.1f / %.1f px/f  ·  Sep: %.0fpx",
        vit_moy, vmax,
        (b->type >= 0 && b->type < NB_TYPES)
            ? TYPES_POISSONS[b->type].distance_separation : 0.0);
    GtkWidget *lbl_stats = gtk_label_new(NULL);
    char markup_stats[256];
    snprintf(markup_stats, sizeof(markup_stats),
        "<span foreground='#555555'><small>%s</small></span>", stats);
    gtk_label_set_markup(GTK_LABEL(lbl_stats), markup_stats);
    gtk_label_set_xalign(GTK_LABEL(lbl_stats), 0.0f);
    gtk_box_pack_start(GTK_BOX(card), lbl_stats, FALSE, FALSE, 0);

    gtk_container_add(GTK_CONTAINER(row), card);
    g_object_set_data(G_OBJECT(row), "bande", (gpointer)b);
    return row;
}

/* ============================================================
   ONGLET PAR ESPECE
   ============================================================ */

   static void _supprimer_onglet(int t)
{
    if (!_notebook || t < 0 || t >= _nb_onglets) return;
    gtk_notebook_remove_page(GTK_NOTEBOOK(_notebook), t);
    _listbox[t] = NULL;
    _nb_onglets--;
}
/* Creer le widget d'onglet */
static GtkWidget *_creer_label_onglet(int type_idx)
{
    const TypePoisson *tp = &TYPES_POISSONS[type_idx];
    double r, g, b;
    const char *hex = _couleur_css(tp->couleur_chef);
    _hex_to_rgb(hex, &r, &g, &b);
    int blanc = _texte_blanc(r, g, b);
    GtkWidget *hbox  = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    GtkWidget *dot = gtk_drawing_area_new();
    gtk_widget_set_size_request(dot, 14, 14);

    double *col = g_new(double, 3);
    col[0] = r; col[1] = g; col[2] = b;
    g_object_set_data_full(G_OBJECT(dot), "col", col, g_free);

    GtkWidget *frame_dot = gtk_frame_new(NULL);
    gtk_widget_set_size_request(frame_dot, 12, 12);
    char css_dot[128];
    snprintf(css_dot, sizeof(css_dot),
        "frame { background-color: %s; border-radius: 6px; }",
        hex);
    GtkCssProvider *prov = gtk_css_provider_new();
    gtk_css_provider_load_from_data(prov, css_dot, -1, NULL);
    gtk_style_context_add_provider(gtk_widget_get_style_context(frame_dot),
        GTK_STYLE_PROVIDER(prov),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(prov);
    gtk_widget_destroy(dot);

    gtk_box_pack_start(GTK_BOX(hbox), frame_dot, FALSE, FALSE, 0);

    char label_txt[80];
    snprintf(label_txt, sizeof(label_txt), "%s", tp->nom);
    GtkWidget *lbl = gtk_label_new(label_txt);
    if (blanc)
        gtk_widget_set_name(lbl, "lbl_onglet_blanc");
    gtk_box_pack_start(GTK_BOX(hbox), lbl, FALSE, FALSE, 0);
    gtk_widget_show_all(hbox);
    return hbox;
}

/* Ajoute un onglet pour le type dans le notebook */
static void _ajouter_onglet(int t)
{
    if (t < 0 || t >= NB_TYPES_MAX || !_notebook) return;

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),
        GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_vexpand(scroll, TRUE);

    _listbox[t] = gtk_list_box_new();
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(_listbox[t]),
                                    GTK_SELECTION_SINGLE);
    double r, g, b;
    _hex_to_rgb(_couleur_css(TYPES_POISSONS[t].couleur_chef), &r, &g, &b);
    char css[256];
    snprintf(css, sizeof(css),
        "list row:hover { background-color: rgba(%d,%d,%d,0.15); }"
        "list row:selected { background-color: rgba(%d,%d,%d,0.30); }",
        (int)(r*255), (int)(g*255), (int)(b*255),
        (int)(r*255), (int)(g*255), (int)(b*255));
    GtkCssProvider *prov = gtk_css_provider_new();
    gtk_css_provider_load_from_data(prov, css, -1, NULL);
    gtk_style_context_add_provider(gtk_widget_get_style_context(_listbox[t]),
        GTK_STYLE_PROVIDER(prov),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(prov);

    gtk_container_add(GTK_CONTAINER(scroll), _listbox[t]);

    GtkWidget *tab_label = _creer_label_onglet(t);
    gtk_notebook_append_page(GTK_NOTEBOOK(_notebook), scroll, tab_label);
    gtk_widget_show_all(scroll);
    _nb_onglets++;
}

/* ============================================================
   RAFRAICHISSEMENT
   ============================================================ */
void ui_panel_rafraichir(void)
{
    if (!_notebook) return;

    /* Synchroniser le nombre d'onglets avec NB_TYPES */
    while (_nb_onglets < NB_TYPES)
        _ajouter_onglet(_nb_onglets);
    while (_nb_onglets > NB_TYPES)
    _supprimer_onglet(_nb_onglets - 1);

    /* Vider toutes les listbox */
    for (int t = 0; t < NB_TYPES && t < NB_TYPES_MAX; t++) {
        if (!_listbox[t] || !GTK_IS_LIST_BOX(_listbox[t])) continue;
        GList *ch = gtk_container_get_children(GTK_CONTAINER(_listbox[t]));
        for (GList *l = ch; l; l = l->next)
            gtk_widget_destroy(GTK_WIDGET(l->data));
        g_list_free(ch);
    }

    /* Remplir chaque listbox avec les bandes du bon type */
    int idx[NB_TYPES_MAX] = {0};
    for (Bande *b = App->bandes; b; b = b->next) {
        if (b->taille == 0) continue;
        int t = b->type;
        if (t < 0 || t >= NB_TYPES || t >= NB_TYPES_MAX) continue;
        if (!_listbox[t] || !GTK_IS_LIST_BOX(_listbox[t])) continue;
        idx[t]++;
        GtkWidget *row = _ligne_bande(b, idx[t]);
        gtk_list_box_insert(GTK_LIST_BOX(_listbox[t]), row, -1);
    }

    gtk_widget_show_all(_notebook);

    /* Mettre a jour le titre de chaque onglet avec le nombre de bandes */
    for (int t = 0; t < NB_TYPES && t < NB_TYPES_MAX; t++) {
        if (!_listbox[t]) continue;
        GtkWidget *scroll = gtk_widget_get_parent(_listbox[t]);
        if (!scroll || !GTK_IS_WIDGET(scroll)) continue;
        /* Verifier que scroll est bien une page du notebook avant l'appel */
        if (gtk_notebook_page_num(GTK_NOTEBOOK(_notebook), scroll) < 0) continue;
        GtkWidget *tab = gtk_notebook_get_tab_label(
                            GTK_NOTEBOOK(_notebook), scroll);
        if (!tab) continue;
        GList *ch = gtk_container_get_children(GTK_CONTAINER(tab));
        for (GList *l = ch; l; l = l->next) {
            if (GTK_IS_LABEL(l->data)) {
                char buf[80];
                snprintf(buf, sizeof(buf), "%s (%d)",
                    TYPES_POISSONS[t].nom, idx[t]);
                gtk_label_set_text(GTK_LABEL(l->data), buf);
                break;
            }
        }
        g_list_free(ch);
    }

    if (_fusion_timer > 0) _fusion_timer--;
}

/* Declaration anticipee */
static void _cb_nouvelle_espece(GtkWidget *w, gpointer parent_win);

void ui_panel_connecter_signaux(GtkWidget *parent)
{
    if (!_notebook || !parent) return;
    /* g_panel_window is now the vbox itself (no outer ScrolledWindow) */
    GtkWidget *vbox = g_panel_window;
    if (!vbox) return;
    GList *children = gtk_container_get_children(GTK_CONTAINER(vbox));
    for (GList *l = children; l; l = l->next) {
        GtkWidget *w = GTK_WIDGET(l->data);
        if (GTK_IS_BUTTON(w)) {
            g_signal_handlers_disconnect_by_func(w,
                G_CALLBACK(_cb_nouvelle_espece), NULL);
            g_signal_connect(w, "clicked",
                G_CALLBACK(_cb_nouvelle_espece), parent);
        }
    }
    g_list_free(children);
}

/* ============================================================
   2. NOTIFICATION FUSION
   ============================================================ */
void ui_fusion_notifier(Bande *gagnante, Bande *perdante)
{
    if (!gagnante || !gagnante->chef) return;
    const char *nom = (gagnante->type >= 0 && gagnante->type < NB_TYPES)
                    ? TYPES_POISSONS[gagnante->type].nom : "?";
    (void)perdante;
    snprintf(_fusion_msg, sizeof(_fusion_msg),
        "Fusion : chef retenu (%s) a le plus proche du centre", nom);
    _fusion_timer = 120;
}

const char *ui_fusion_get_msg(void)
{
    return (_fusion_timer > 0) ? _fusion_msg : NULL;
}

/* ============================================================
   3. POPUP CONTEXTUEL (clic bande)
   ============================================================ */
void ui_popup_bande(GtkWidget *parent, Bande *b, double cx, double cy)
{
    if (!b) return;
    (void)cx; (void)cy;

    const char *nom_type = (b->type >= 0 && b->type < NB_TYPES)
                         ? TYPES_POISSONS[b->type].nom : "?";
    char titre[128];
    snprintf(titre, sizeof(titre), "Proprietes bande [%s]", nom_type);

    GtkWidget *dlg = gtk_dialog_new_with_buttons(
        titre,
        parent ? GTK_WINDOW(parent) : NULL,
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        "Appliquer",  GTK_RESPONSE_OK,
        "Fermer",     GTK_RESPONSE_CLOSE,
        "Dissoudre",  GTK_RESPONSE_REJECT,
        NULL);

    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
    gtk_container_set_border_width(GTK_CONTAINER(content), 12);
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing   (GTK_GRID(grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 12);
    gtk_container_add(GTK_CONTAINER(content), grid);
    int row = 0;

    /* Infos lecture seule */
    char info[256];
    snprintf(info, sizeof(info), "Type : %s  |  Poissons : %d  |  Chef : %s",
        nom_type, b->taille, (b->chef ? "present" : "absent"));
    GtkWidget *lbl_info = gtk_label_new(info);
    gtk_label_set_xalign(GTK_LABEL(lbl_info), 0.0f);
    gtk_grid_attach(GTK_GRID(grid), lbl_info, 0, row++, 2, 1);
    gtk_grid_attach(GTK_GRID(grid),
        gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), 0, row++, 2, 1);

    /* Vitesse propre a la bande */
    GtkWidget *lbl_vit = gtk_label_new("Vitesse bande (x) :");
    gtk_widget_set_halign(lbl_vit, GTK_ALIGN_END);
    GtkWidget *spin_vit = gtk_spin_button_new_with_range(0.1, 5.0, 0.1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_vit), b->vitesse_propre);
    gtk_grid_attach(GTK_GRID(grid), lbl_vit,  0, row,   1, 1);
    gtk_grid_attach(GTK_GRID(grid), spin_vit, 1, row++, 1, 1);

    /* Taille des poissons */
    GtkWidget *lbl_taille = gtk_label_new("Taille des poissons (x) :");
    gtk_widget_set_halign(lbl_taille, GTK_ALIGN_END);
    GtkWidget *spin_taille = gtk_spin_button_new_with_range(0.2, 5.0, 0.1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_taille), b->taille_echelle);
    gtk_grid_attach(GTK_GRID(grid), lbl_taille,  0, row,   1, 1);
    gtk_grid_attach(GTK_GRID(grid), spin_taille, 1, row++, 1, 1);

    /* Ralentissement */
    GtkWidget *lbl_ral = gtk_label_new("Ralentissement bande :");
    gtk_widget_set_halign(lbl_ral, GTK_ALIGN_END);
    GtkWidget *spin_ral = gtk_spin_button_new_with_range(0.1, 1.0, 0.05);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_ral), b->ralentissement);
    gtk_grid_attach(GTK_GRID(grid), lbl_ral,  0, row,   1, 1);
    gtk_grid_attach(GTK_GRID(grid), spin_ral, 1, row++, 1, 1);

    /* Seuil fusion */
    GtkWidget *lbl_fus = gtk_label_new("Seuil de fusion (px) :");
    gtk_widget_set_halign(lbl_fus, GTK_ALIGN_END);
    GtkWidget *spin_fus = gtk_spin_button_new_with_range(20, 300, 5);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_fus), App->seuil_fusion);
    gtk_grid_attach(GTK_GRID(grid), lbl_fus,  0, row,   1, 1);
    gtk_grid_attach(GTK_GRID(grid), spin_fus, 1, row++, 1, 1);

    /* Ajouter poissons */
    GtkWidget *lbl_add = gtk_label_new("Ajouter des poissons :");
    gtk_widget_set_halign(lbl_add, GTK_ALIGN_END);
    GtkWidget *spin_add = gtk_spin_button_new_with_range(0, 10, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_add), 0);
    gtk_grid_attach(GTK_GRID(grid), lbl_add,  0, row,   1, 1);
    gtk_grid_attach(GTK_GRID(grid), spin_add, 1, row++, 1, 1);

    /* Info chef */
    if (b->chef) {
        char chef_buf[128];
        snprintf(chef_buf, sizeof(chef_buf),
            "Chef : (%.0f, %.0f)  vitesse %.2f px/f",
            b->chef->position.x, b->chef->position.y,
            vec_norm(b->chef->velocity));
        const char *couleur = (b->type >= 0 && b->type < NB_TYPES)
            ? _couleur_css(TYPES_POISSONS[b->type].couleur_chef) : "#0088ff";
        char markup[256];
        snprintf(markup, sizeof(markup),
            "<span foreground='%s' weight='bold'>%s</span>",
            couleur, chef_buf);
        GtkWidget *lbl_chef = gtk_label_new(NULL);
        gtk_label_set_markup(GTK_LABEL(lbl_chef), markup);
        gtk_label_set_xalign(GTK_LABEL(lbl_chef), 0.0f);
        gtk_grid_attach(GTK_GRID(grid), lbl_chef, 0, row++, 2, 1);
    }

    gtk_grid_attach(GTK_GRID(grid),
        gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), 0, row++, 2, 1);

    GtkWidget *lbl_delete = gtk_label_new("Supprimer un poisson :");
    gtk_label_set_xalign(GTK_LABEL(lbl_delete), 0.0f);
    gtk_grid_attach(GTK_GRID(grid), lbl_delete, 0, row++, 2, 1);

    int nb_poissons = b->taille > 0 ? b->taille : 0;
    Fish **poissons_popup = nb_poissons > 0 ? calloc(nb_poissons, sizeof(Fish *)) : NULL;
    GtkWidget *fish_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    int idx_poisson = 0;
    for (Fish *f = b->poissons; f && idx_poisson < nb_poissons; f = f->next) {
        if (!f->alive) continue;
        poissons_popup[idx_poisson] = f;

        char txt[128];
        snprintf(txt, sizeof(txt), "Poisson #%d%s  (%.0f, %.0f)",
            idx_poisson + 1,
            f == b->chef ? " - chef" : "",
            f->position.x, f->position.y);
        GtkWidget *btn_fish = gtk_button_new_with_label(txt);
        g_object_set_data(G_OBJECT(btn_fish), "response-id",
            GINT_TO_POINTER(RESPONSE_SUPPRIMER_POISSON_BASE + idx_poisson));
        g_signal_connect(btn_fish, "clicked",
            G_CALLBACK(_cb_reponse_poisson), dlg);
        gtk_box_pack_start(GTK_BOX(fish_box), btn_fish, FALSE, FALSE, 0);
        idx_poisson++;
    }
    gtk_grid_attach(GTK_GRID(grid), fish_box, 0, row++, 2, 1);

    gtk_widget_show_all(dlg);
    gint rep = gtk_dialog_run(GTK_DIALOG(dlg));

    if (rep == GTK_RESPONSE_OK) {
        b->vitesse_propre = gtk_spin_button_get_value(GTK_SPIN_BUTTON(spin_vit));
        b->taille_echelle = gtk_spin_button_get_value(GTK_SPIN_BUTTON(spin_taille));
        b->ralentissement = gtk_spin_button_get_value(GTK_SPIN_BUTTON(spin_ral));
        App->seuil_fusion = gtk_spin_button_get_value(GTK_SPIN_BUTTON(spin_fus));
        int nb_add = (int)gtk_spin_button_get_value(GTK_SPIN_BUTTON(spin_add));
        if (nb_add > 0 && b->chef) {
            double spread = 40.0;
            for (int i = 0; i < nb_add; i++) {
                double ox = (((double)rand()/RAND_MAX)*2-1)*spread;
                double oy = (((double)rand()/RAND_MAX)*2-1)*spread;
                bande_ajouter_nouveau_poisson(
                    b,
                    b->chef->position.x + ox,
                    b->chef->position.y + oy);
            }
        }
        bandes_update_all();
        ui_panel_rafraichir();
        rendu_bp_rafraichir();
        stats_update();
    } else if (rep >= RESPONSE_SUPPRIMER_POISSON_BASE &&
               rep < RESPONSE_SUPPRIMER_POISSON_BASE + nb_poissons) {
        int idx = rep - RESPONSE_SUPPRIMER_POISSON_BASE;
        Fish *f = poissons_popup ? poissons_popup[idx] : NULL;
        if (f) {
            f->alive = 0;
            if (f == App->poisson_controle)
                App->poisson_controle = NULL;
            bandes_supprimer_morts();
            bandes_update_all();
            ui_panel_rafraichir();
            rendu_bp_rafraichir();
            stats_update();
        }
    } else if (rep == GTK_RESPONSE_REJECT) {
        for (Fish *f = b->poissons; f; f = f->next) f->alive = 0;
        bandes_supprimer_morts();
        ui_panel_rafraichir();
        rendu_bp_rafraichir();
        stats_update();
    }
    gtk_widget_destroy(dlg);
    free(poissons_popup);
}

/* ============================================================
   4. DIALOGUE : Ajouter un groupe
   ============================================================ */
void ui_dialog_ajouter_groupe(GtkWidget *parent)
{
    GtkWidget *dlg = gtk_dialog_new_with_buttons(
        "Ajouter un groupe",
        parent ? GTK_WINDOW(parent) : NULL,
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        "Ajouter",  GTK_RESPONSE_OK,
        "Annuler",  GTK_RESPONSE_CANCEL,
        NULL);

    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
    gtk_container_set_border_width(GTK_CONTAINER(content), 12);
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 12);
    gtk_container_add(GTK_CONTAINER(content), grid);
    int row = 0;

    /* Type */
    GtkWidget *lbl_type = gtk_label_new("Type de poisson :");
    gtk_widget_set_halign(lbl_type, GTK_ALIGN_END);
    GtkWidget *combo = gtk_combo_box_text_new();
    for (int i = 0; i < NB_TYPES; i++)
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo),
                                       TYPES_POISSONS[i].nom);
    gtk_combo_box_set_active(GTK_COMBO_BOX(combo), App->type_actif);
    gtk_grid_attach(GTK_GRID(grid), lbl_type, 0, row,   1, 1);
    gtk_grid_attach(GTK_GRID(grid), combo,    1, row++, 1, 1);

    /* Nombre */
    GtkWidget *lbl_nb = gtk_label_new("Nombre de poissons :");
    gtk_widget_set_halign(lbl_nb, GTK_ALIGN_END);
    GtkWidget *spin_nb = gtk_spin_button_new_with_range(1, 20, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_nb), 5);
    gtk_grid_attach(GTK_GRID(grid), lbl_nb,  0, row,   1, 1);
    gtk_grid_attach(GTK_GRID(grid), spin_nb, 1, row++, 1, 1);

    /* Position X */
    double max_x = (App->largeur > 0) ? App->largeur : 1100;
    GtkWidget *lbl_x = gtk_label_new("Position X :");
    gtk_widget_set_halign(lbl_x, GTK_ALIGN_END);
    GtkWidget *spin_x = gtk_spin_button_new_with_range(50, max_x-50, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_x), max_x / 2.0);
    gtk_grid_attach(GTK_GRID(grid), lbl_x,  0, row,   1, 1);
    gtk_grid_attach(GTK_GRID(grid), spin_x, 1, row++, 1, 1);

    /* Position Y */
    double max_y = (App->hauteur > 0) ? App->hauteur : 600;
    GtkWidget *lbl_y = gtk_label_new("Position Y :");
    gtk_widget_set_halign(lbl_y, GTK_ALIGN_END);
    GtkWidget *spin_y = gtk_spin_button_new_with_range(50, max_y-50, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_y), max_y / 2.0);
    gtk_grid_attach(GTK_GRID(grid), lbl_y,  0, row,   1, 1);
    gtk_grid_attach(GTK_GRID(grid), spin_y, 1, row++, 1, 1);

    /* Vitesse initiale */
    GtkWidget *lbl_vit = gtk_label_new("Vitesse (x) :");
    gtk_widget_set_halign(lbl_vit, GTK_ALIGN_END);
    GtkWidget *spin_vit = gtk_spin_button_new_with_range(0.1, 3.0, 0.1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_vit), 1.0);
    gtk_grid_attach(GTK_GRID(grid), lbl_vit,  0, row,   1, 1);
    gtk_grid_attach(GTK_GRID(grid), spin_vit, 1, row++, 1, 1);

    gtk_widget_show_all(dlg);

    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_OK) {
        int    type    = gtk_combo_box_get_active(GTK_COMBO_BOX(combo));
        int    nb      = (int)gtk_spin_button_get_value(GTK_SPIN_BUTTON(spin_nb));
        double px      = gtk_spin_button_get_value(GTK_SPIN_BUTTON(spin_x));
        double py      = gtk_spin_button_get_value(GTK_SPIN_BUTTON(spin_y));
        double vit_mul = gtk_spin_button_get_value(GTK_SPIN_BUTTON(spin_vit));
        if (type < 0) type = 0;

        double vit_sav = App->vitesse_globale;
        App->vitesse_globale = vit_mul;
        double spread = 60.0;
        for (int i = 0; i < nb; i++) {
            double ox = (i == 0) ? 0 : (((double)rand()/RAND_MAX)*2-1)*spread;
            double oy = (i == 0) ? 0 : (((double)rand()/RAND_MAX)*2-1)*spread;
            bandes_spawner_poisson(px+ox, py+oy, type);
        }
        App->vitesse_globale = vit_sav;
        bandes_update_all();
        ui_panel_rafraichir();
        rendu_bp_rafraichir();
        stats_update();
    }
    gtk_widget_destroy(dlg);
}

/* Callback pour le bouton "Parcourir" — selectionne un dossier d'images */
static void _browse_dossier_cb(GtkWidget *w, gpointer ud)
{
    (void)w;
    GtkWidget *chooser = gtk_file_chooser_dialog_new(
        "Choisir le dossier des images",
        NULL,
        GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER,
        "Annuler", GTK_RESPONSE_CANCEL,
        "Selectionner", GTK_RESPONSE_ACCEPT,
        NULL);
    if (gtk_dialog_run(GTK_DIALOG(chooser)) == GTK_RESPONSE_ACCEPT) {
        char *path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(chooser));
        if (path) {
            char buf[256];
            size_t len = strlen(path);
            if (len > 0 && path[len-1] != '/' && path[len-1] != '\\')
                snprintf(buf, sizeof(buf), "%s/", path);
            else
                snprintf(buf, sizeof(buf), "%s", path);
            gtk_entry_set_text(GTK_ENTRY(ud), buf);
            g_free(path);
        }
    }
    gtk_widget_destroy(chooser);
}

/* ============================================================
   5. DIALOGUE : Nouvelle espece
   ============================================================ */
void ui_dialog_nouvelle_espece(GtkWidget *parent)
{
    if (NB_TYPES >= NB_TYPES_MAX) {
        Afficher_Dialog_Info(parent, "Limite atteinte",
            "Le nombre maximum d'especes (16) est deja atteint.");
        return;
    }

    GtkWidget *dlg = gtk_dialog_new_with_buttons(
        "Nouvelle espece de poisson",
        parent ? GTK_WINDOW(parent) : NULL,
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        "Creer",   GTK_RESPONSE_OK,
        "Annuler", GTK_RESPONSE_CANCEL,
        NULL);
    gtk_window_set_default_size(GTK_WINDOW(dlg), 420, -1);

    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
    gtk_container_set_border_width(GTK_CONTAINER(content), 16);

    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing   (GTK_GRID(grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 14);
    gtk_container_add(GTK_CONTAINER(content), grid);
    int row = 0;

#define LBL_SPIN(lbl_txt, spin_var, lo, hi, step, defval) \
    { \
        GtkWidget *_l = gtk_label_new(lbl_txt); \
        gtk_widget_set_halign(_l, GTK_ALIGN_END); \
        spin_var = gtk_spin_button_new_with_range(lo, hi, step); \
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_var), defval); \
        gtk_grid_attach(GTK_GRID(grid), _l,       0, row,   1, 1); \
        gtk_grid_attach(GTK_GRID(grid), spin_var, 1, row++, 1, 1); \
    }

    GtkWidget *lbl_nom = gtk_label_new("Nom de l'espece :");
    gtk_widget_set_halign(lbl_nom, GTK_ALIGN_END);
    GtkWidget *entry_nom = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry_nom), "ex : Sardine");
    gtk_grid_attach(GTK_GRID(grid), lbl_nom,   0, row,   1, 1);
    gtk_grid_attach(GTK_GRID(grid), entry_nom, 1, row++, 1, 1);

    GtkWidget *lbl_dir = gtk_label_new("Dossier images :");
    gtk_widget_set_halign(lbl_dir, GTK_ALIGN_END);
    GtkWidget *hbox_dir = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    GtkWidget *entry_dir = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry_dir), "ex : red/");
    gtk_widget_set_hexpand(entry_dir, TRUE);
    gtk_box_pack_start(GTK_BOX(hbox_dir), entry_dir, TRUE, TRUE, 0);
    GtkWidget *btn_browse = gtk_button_new_with_label("...");
    gtk_box_pack_start(GTK_BOX(hbox_dir), btn_browse, FALSE, FALSE, 0);
    gtk_grid_attach(GTK_GRID(grid), lbl_dir,  0, row,   1, 1);
    gtk_grid_attach(GTK_GRID(grid), hbox_dir, 1, row++, 1, 1);

    gtk_grid_attach(GTK_GRID(grid),
        gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), 0, row++, 2, 1);

    /* Proprietes physiques */
    GtkWidget *spin_vmax, *spin_sep, *spin_zamp, *spin_zfreq, *spin_tmax;
    LBL_SPIN("Vitesse max (px/frame) :", spin_vmax,  0.5, 15.0, 0.1, 3.5);
    LBL_SPIN("Distance separation (px) :", spin_sep, 10.0, 200.0, 5.0, 50.0);
    LBL_SPIN("Amplitude zigzag :",   spin_zamp,  0.0,  5.0, 0.1, 1.0);
    LBL_SPIN("Frequence zigzag :",   spin_zfreq, 0.01, 0.5, 0.01, 0.06);
    LBL_SPIN("Taille max bande :",   spin_tmax,  1.0, 50.0, 1.0, 20.0);

    GtkWidget *lbl_col = gtk_label_new("Couleur chef :");
    gtk_widget_set_halign(lbl_col, GTK_ALIGN_END);
    GtkWidget *btn_col = gtk_color_button_new();
    {
        GdkRGBA rgba = {1.0, 1.0, 1.0, 1.0};
        gtk_color_chooser_set_rgba(GTK_COLOR_CHOOSER(btn_col), &rgba);
    }
    gtk_grid_attach(GTK_GRID(grid), lbl_col, 0, row,   1, 1);
    gtk_grid_attach(GTK_GRID(grid), btn_col, 1, row++, 1, 1);

    GtkWidget *lbl_comp = gtk_label_new("Comportement :");
    gtk_widget_set_halign(lbl_comp, GTK_ALIGN_END);
    GtkWidget *combo_comp = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_comp), "Normal");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_comp), "Timide");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_comp), "Agressif");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_comp), "Mimetisme");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_comp), "Carnivore");
    gtk_combo_box_set_active(GTK_COMBO_BOX(combo_comp), 0);
    gtk_grid_attach(GTK_GRID(grid), lbl_comp,   0, row,   1, 1);
    gtk_grid_attach(GTK_GRID(grid), combo_comp, 1, row++, 1, 1);

#undef LBL_SPIN

    GtkWidget *note = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(note),
        "<small><i>"
        "Images obligatoires :\n"
        "- right.png\n"
        "- left.png\n"
        "- up.png\n"
        "- down.png\n"
        "</i></small>");
    gtk_label_set_xalign(GTK_LABEL(note), 0.0f);
    gtk_label_set_line_wrap(GTK_LABEL(note), TRUE);
    gtk_grid_attach(GTK_GRID(grid), note, 0, row++, 2, 1);

    gtk_widget_show_all(dlg);

    g_signal_connect(btn_browse, "clicked",
        G_CALLBACK(_browse_dossier_cb), entry_dir);

    gint rep = gtk_dialog_run(GTK_DIALOG(dlg));

    if (rep == GTK_RESPONSE_OK) {
        const char *nom_saisi = gtk_entry_get_text(GTK_ENTRY(entry_nom));
        const char *dir_saisi = gtk_entry_get_text(GTK_ENTRY(entry_dir));

        if (!nom_saisi || strlen(nom_saisi) == 0) {
            Afficher_Dialog_Info(parent, "Erreur",
                "Le nom de l'espece est obligatoire.");
            gtk_widget_destroy(dlg);
            return;
        }
        if (!dir_saisi || strlen(dir_saisi) == 0) {
            Afficher_Dialog_Info(parent, "Erreur",
                "Le dossier d'images est obligatoire.");
            gtk_widget_destroy(dlg);
            return;
        }

        /* ── Vérification des fichiers obligatoires ── */
        const char *fichiers_requis[] = { "right.png", "left.png", "up.png", "down.png" };
        char chemin_test[512];
        char msg_manquants[512] = "";
        int nb_manquants = 0;
        for (int fi = 0; fi < 4; fi++) {
            snprintf(chemin_test, sizeof(chemin_test), "%s%s",
                     dir_saisi, fichiers_requis[fi]);
            if (!g_file_test(chemin_test, G_FILE_TEST_EXISTS)) {
                if (nb_manquants > 0) strncat(msg_manquants, ", ", sizeof(msg_manquants) - strlen(msg_manquants) - 1);
                strncat(msg_manquants, fichiers_requis[fi], sizeof(msg_manquants) - strlen(msg_manquants) - 1);
                nb_manquants++;
            }
        }
        if (nb_manquants > 0) {
            char err[1024];
            snprintf(err, sizeof(err),
                "Le dossier \"%s\" ne contient pas tous les fichiers requis.\n\n"
                "Fichiers manquants : %s\n\n"
                "Les 4 fichiers obligatoires sont :\n"
                "  right.png, left.png, up.png, down.png",
                dir_saisi, msg_manquants);
            Afficher_Dialog_Info(parent, "Fichiers manquants", err);
            gtk_widget_destroy(dlg);
            return;
        }

        /* Couleur -> hex */
        GdkRGBA rgba;
        gtk_color_chooser_get_rgba(GTK_COLOR_CHOOSER(btn_col), &rgba);
        char hex_col[16];
        snprintf(hex_col, sizeof(hex_col), "#%02x%02x%02x",
            (int)(rgba.red   * 255),
            (int)(rgba.green * 255),
            (int)(rgba.blue  * 255));

        ComportementSpecial comp =
            (ComportementSpecial)gtk_combo_box_get_active(
                GTK_COMBO_BOX(combo_comp));

        int idx = especes_ajouter(
            nom_saisi, dir_saisi,
            gtk_spin_button_get_value(GTK_SPIN_BUTTON(spin_vmax)),
            gtk_spin_button_get_value(GTK_SPIN_BUTTON(spin_sep)),
            gtk_spin_button_get_value(GTK_SPIN_BUTTON(spin_zamp)),
            gtk_spin_button_get_value(GTK_SPIN_BUTTON(spin_zfreq)),
            (int)gtk_spin_button_get_value(GTK_SPIN_BUTTON(spin_tmax)),
            hex_col, comp);

        if (idx < 0) {
            Afficher_Dialog_Info(parent, "Erreur",
                "Impossible d'ajouter l'espece (limite atteinte).");
        } else {
            rendu_bp_recharger_cache();
            _ajouter_onglet(idx);
            ui_panel_rafraichir();
            rendu_bp_rafraichir();

            /* ── Ajout automatique dans le menu "Types de poissons" ── */
            if (_g_menu_types) {
                char mid[32], maction[32];
                snprintf(mid,     sizeof(mid),     "mi_type%d", idx);
                snprintf(maction, sizeof(maction), "poisson_type_%d", idx);
                /* Enregistrer le callback avant de résoudre */
                poisson_type_enregistrer(idx);
                GCallback cb = (GCallback)CB_Resoudre(maction);
                Ajouter_Item_SousMenu_Espece(
                    _g_menu_types,
                    mid,
                    TYPES_POISSONS[idx].nom,
                    TYPES_POISSONS[idx].image_menu,
                    _couleur_css(TYPES_POISSONS[idx].couleur_chef),
                    cb, NULL);
                gtk_widget_show_all(_g_menu_types->Widget);
            }

            char msg[256];
            snprintf(msg, sizeof(msg),
                "Espece \"%s\" creee avec succes (type %d).\n"
                "Utilisez '+ Groupe' pour spawner des poissons de ce type.",
                nom_saisi, idx);
            Afficher_Dialog_Info(parent, "Espece creee", msg);
        }
    }
    gtk_widget_destroy(dlg);
}

/* ============================================================
   6. DIALOGUE : Vider tout
   ============================================================ */
void ui_dialog_vider(GtkWidget *parent)
{
    int nb_p = 0;
    for (Bande *b = App->bandes; b; b = b->next) nb_p += b->taille;
    char msg[256];
    snprintf(msg, sizeof(msg),
        "Voulez-vous vider l'aquarium ?\n"
        "(%d poissons et tous les obstacles seront supprimes.)", nb_p);
    gint rep = Afficher_Dialog(DIALOG_QUESTION, parent, "Vider tout", msg, TRUE);
    if (rep == DIALOG_OUI) {
        _prendre_snapshot();
        bandes_vider_tout();
        Obstacle *o = App->obstacles;
        while (o) { Obstacle *n = o->next; free(o); o = n; }
        App->obstacles = NULL;
        ui_panel_rafraichir();
        rendu_bp_rafraichir();
        stats_update();
        Afficher_Dialog_Info(parent, "Aquarium vide",
            "L'aquarium a ete reinitialise.\n"
            "Utilisez 'Statistiques' pour voir le resume de la session.");
    }
}

/* ============================================================
   7. DIALOGUE : Statistiques
   ============================================================ */
void ui_dialog_stats(GtkWidget *parent)
{
    Snapshot cur = {0};
    cur.vitesse_moy = _vitesse_moyenne();
    for (Bande *b = App->bandes; b; b = b->next) {
        if (b->taille > 0) {
            cur.nb_bandes++;
            cur.nb_poissons += b->taille;
            if (b->type >= 0 && b->type < NB_TYPES)
                cur.nb_par_type[b->type] += b->taille;
        }
    }
    char msg[1024]; int pos = 0;
    pos += snprintf(msg + pos, sizeof(msg) - pos,
        "Bandes actives  : %d\n"
        "Poissons total  : %d\n"
        "Vitesse moyenne : %.2f px/frame\n\n",
        cur.nb_bandes, cur.nb_poissons, cur.vitesse_moy);

    for (int t = 0; t < NB_TYPES; t++) {
        pos += snprintf(msg + pos, sizeof(msg) - pos,
            "  %s : %d poisson%s\n",
            TYPES_POISSONS[t].nom,
            cur.nb_par_type[t],
            cur.nb_par_type[t] > 1 ? "s" : "");
    }

    Afficher_Dialog_Info(parent, "Statistiques", msg);
}

/* ============================================================
   8. CONSTRUCTION DU PANNEAU LATERAL
   ============================================================ */

static void _cb_nouvelle_espece(GtkWidget *w, gpointer parent_win)
{
    (void)w;
    ui_dialog_nouvelle_espece(GTK_IS_WIDGET(parent_win)
                              ? GTK_WIDGET(parent_win) : NULL);
}

void ui_panel_set_menu_types(SousMenu *sm)
{
    _g_menu_types = sm;
    _menu_types_count = NB_TYPES;
}

void ui_panel_sync_types(void)
{
    ui_panel_rafraichir();

    if (!_g_menu_types) return;
    if (_menu_types_count > NB_TYPES)
        _menu_types_count = NB_TYPES;

    for (int idx = _menu_types_count; idx < NB_TYPES && idx < NB_TYPES_MAX; idx++) {
        char mid[32], maction[32];
        snprintf(mid,     sizeof(mid),     "mi_type%d", idx);
        snprintf(maction, sizeof(maction), "poisson_type_%d", idx);
        poisson_type_enregistrer(idx);
        GCallback cb = (GCallback)CB_Resoudre(maction);
        Ajouter_Item_SousMenu_Espece(
            _g_menu_types,
            mid,
            TYPES_POISSONS[idx].nom,
            TYPES_POISSONS[idx].image_menu,
            _couleur_css(TYPES_POISSONS[idx].couleur_chef),
            cb, NULL);
        _menu_types_count++;
    }
    gtk_widget_show_all(_g_menu_types->Widget);
}

void ui_panel_reconstruire_menu_types(void)
{
    if (!_g_menu_types) return;

    Vider_Items_SousMenu(_g_menu_types);
    _menu_types_count = 0;

    for (int idx = 0; idx < NB_TYPES && idx < NB_TYPES_MAX; idx++) {
        char mid[32], maction[32];
        snprintf(mid,     sizeof(mid),     "mi_type%d", idx);
        snprintf(maction, sizeof(maction), "poisson_type_%d", idx);
        poisson_type_enregistrer(idx);
        GCallback cb = (GCallback)CB_Resoudre(maction);
        Ajouter_Item_SousMenu_Espece(
            _g_menu_types,
            mid,
            TYPES_POISSONS[idx].nom,
            TYPES_POISSONS[idx].image_menu,
            _couleur_css(TYPES_POISSONS[idx].couleur_chef),
            cb, NULL);
        _menu_types_count++;
    }

    gtk_widget_show_all(_g_menu_types->Widget);
}

void ui_panel_reconstruire_onglets(void)
{
    if (!_notebook) return;

    while (gtk_notebook_get_n_pages(GTK_NOTEBOOK(_notebook)) > 0)
        gtk_notebook_remove_page(GTK_NOTEBOOK(_notebook), 0);

    for (int t = 0; t < NB_TYPES_MAX; t++)
        _listbox[t] = NULL;

    _nb_onglets = 0;
    for (int t = 0; t < NB_TYPES && t < NB_TYPES_MAX; t++)
        _ajouter_onglet(t);

    if (g_panel_window)
        gtk_widget_set_size_request(g_panel_window, 260, -1);
    gtk_widget_show_all(_notebook);
}

GtkWidget *ui_panel_creer(void)
{
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    /* Fixed width — never grows when new species are added */
    gtk_widget_set_size_request(vbox, 260, -1);
    gtk_widget_set_hexpand(vbox, FALSE);
    gtk_widget_set_vexpand(vbox, TRUE);

    /* ── CSS global du panneau ── */
    {
        GtkCssProvider *prov = gtk_css_provider_new();
        gtk_css_provider_load_from_data(prov,
            /* Panneau fond dégradé sombre */
            "box.panel-sidebar {"
            "  background: linear-gradient(180deg, #1a2a3a 0%, #0f1e2d 100%);"
            "  border-left: 1px solid rgba(255,255,255,0.08);"
            "  min-width: 260px;"
            "}"
            /* Titre */
            "label.panel-title {"
            "  color: #e8f4fd;"
            "  font-weight: bold;"
            "  font-size: 13px;"
            "  letter-spacing: 0.5px;"
            "}"
            /* Notebook onglets scrollables */
            "notebook > header {"
            "  background-color: #0f1e2d;"
            "  border-bottom: 2px solid #1e90ff;"
            "  padding: 0 2px;"
            "}"
            "notebook > header > tabs > tab {"
            "  background-color: transparent;"
            "  color: rgba(200,220,240,0.65);"
            "  padding: 5px 8px;"
            "  border-radius: 4px 4px 0 0;"
            "  margin: 0 1px;"
            "  font-size: 11px;"
            "  min-width: 0;"
            "}"
            "notebook > header > tabs > tab:checked {"
            "  background-color: #1e90ff;"
            "  color: #ffffff;"
            "  font-weight: bold;"
            "}"
            "notebook > header > tabs > tab:hover:not(:checked) {"
            "  background-color: rgba(30,144,255,0.25);"
            "  color: #e0f0ff;"
            "}"
            /* Bouton + Nouvelle espèce */
            "button.btn-new-species {"
            "  background: linear-gradient(135deg, #1e90ff, #0a6ec4);"
            "  color: white;"
            "  border: none;"
            "  border-radius: 6px;"
            "  padding: 7px 12px;"
            "  font-weight: bold;"
            "  font-size: 12px;"
            "}"
            "button.btn-new-species:hover {"
            "  background: linear-gradient(135deg, #3aa0ff, #1a7fd4);"
            "}"
            "button.btn-new-species:active {"
            "  background: #0a6ec4;"
            "}"
            /* Cards des bandes */
            "box.bande-card label {"
            "  color: #d0e8ff;"
            "}"
            , -1, NULL);
        gtk_style_context_add_provider_for_screen(
            gdk_screen_get_default(),
            GTK_STYLE_PROVIDER(prov),
            GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
        g_object_unref(prov);
    }

    gtk_style_context_add_class(gtk_widget_get_style_context(vbox), "panel-sidebar");

    /* ── Titre ── */
    GtkWidget *lbl_titre = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(lbl_titre),
        "<span foreground='#7ec8e3' size='small'>🐠</span>"
        "  <b>Espèces / Groupes</b>");
    gtk_style_context_add_class(gtk_widget_get_style_context(lbl_titre), "panel-title");
    gtk_widget_set_margin_top   (lbl_titre, 0);
    gtk_widget_set_margin_bottom(lbl_titre, 6);
    gtk_widget_set_margin_start (lbl_titre, 8);
    gtk_widget_set_margin_end   (lbl_titre, 8);
    gtk_box_pack_start(GTK_BOX(vbox), lbl_titre, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(vbox),
        gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 0);

    /* ── Notebook des espèces — SCROLLABLE pour ne jamais s'élargir ── */
    _notebook = gtk_notebook_new();
    gtk_notebook_set_tab_pos(GTK_NOTEBOOK(_notebook), GTK_POS_TOP);
    /* KEY FIX: scrollable tabs — panel width stays fixed, arrows appear */
    gtk_notebook_set_scrollable(GTK_NOTEBOOK(_notebook), TRUE);
    gtk_notebook_set_show_border(GTK_NOTEBOOK(_notebook), FALSE);
    gtk_widget_set_vexpand(_notebook, TRUE);
    gtk_widget_set_hexpand(_notebook, FALSE);
    gtk_box_pack_start(GTK_BOX(vbox), _notebook, TRUE, TRUE, 0);

    _nb_onglets = 0;
    for (int t = 0; t < NB_TYPES; t++)
        _ajouter_onglet(t);

    gtk_box_pack_start(GTK_BOX(vbox),
        gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 4);

    /* ── Bouton "+ Nouvelle espèce" ── */
    GtkWidget *btn_new = gtk_button_new_with_label("＋  Nouvelle espèce");
    gtk_style_context_add_class(gtk_widget_get_style_context(btn_new), "btn-new-species");
    gtk_widget_set_margin_start (btn_new, 8);
    gtk_widget_set_margin_end   (btn_new, 8);
    gtk_widget_set_margin_bottom(btn_new, 8);
    gtk_widget_set_margin_top   (btn_new, 4);
    g_signal_connect(btn_new, "clicked",
        G_CALLBACK(_cb_nouvelle_espece), NULL);
    gtk_box_pack_start(GTK_BOX(vbox), btn_new, FALSE, FALSE, 0);

    /* ── Le vbox est directement le widget racine (pas de ScrolledWindow) ──
       La largeur est fixe à 260px et le notebook gère son propre scroll */
    g_panel_window = vbox;

    gtk_widget_show_all(g_panel_window);
    return g_panel_window;
}
