#include "sousmenu.h"
#include <gdk/gdk.h>

/* ============================================================
   Structure interne des items
   ============================================================ */
typedef enum {
    ITEM_NORMAL     = 0,
    ITEM_SEPARATEUR = 1,
    ITEM_FENETRE    = 2,
} _TypeItem;

typedef struct {
    gchar     *Id;
    gchar     *Label;
    _TypeItem  Type;
    GCallback  Callback;
    gpointer   Data;
    GtkWidget *FenetreCible;
    GtkWidget *Widget;
} _Item;

static void _item_free(gpointer p)
{
    _Item *it = (_Item *)p;
    if (!it) return;
    g_free(it->Id);
    g_free(it->Label);
    g_free(it);
}

/* ── Callback lien fenêtre (GtkMenuItem, mode VERTI) ────────── */
static void _on_lien_clique(GtkMenuItem *w, gpointer data)
{
    (void)w;
    _Item *it = (_Item *)data;
    if (it->FenetreCible) {
        gtk_widget_show_all(it->FenetreCible);
        gtk_window_present(GTK_WINDOW(it->FenetreCible));
    }
}

/* ── Callback lien fenêtre (GtkButton, mode HORIZ) ──────────── */
static void _on_btn_lien_clique(GtkButton *b, gpointer data)
{
    (void)b;
    _Item *it = (_Item *)data;
    if (it->FenetreCible) {
        gtk_widget_show_all(it->FenetreCible);
        gtk_window_present(GTK_WINDOW(it->FenetreCible));
    }
}

/* ============================================================
   Blocage du scroll clavier — signal "move-scroll"
   (utilisé uniquement en mode VERTI)
   ============================================================ */
typedef struct {
    gboolean bloquer_verti;
    gboolean bloquer_horiz;
} _ScrollData;

static void _on_move_scroll(GtkMenu *menu, GtkScrollType scroll_type,
                             gpointer data)
{
    _ScrollData *sd = (_ScrollData *)data;

    gboolean est_verti = (scroll_type == GTK_SCROLL_START     ||
                          scroll_type == GTK_SCROLL_END       ||
                          scroll_type == GTK_SCROLL_STEP_UP   ||
                          scroll_type == GTK_SCROLL_STEP_DOWN ||
                          scroll_type == GTK_SCROLL_PAGE_UP   ||
                          scroll_type == GTK_SCROLL_PAGE_DOWN);

    gboolean est_horiz = (scroll_type == GTK_SCROLL_STEP_LEFT  ||
                          scroll_type == GTK_SCROLL_STEP_RIGHT ||
                          scroll_type == GTK_SCROLL_PAGE_LEFT  ||
                          scroll_type == GTK_SCROLL_PAGE_RIGHT);

    if ((est_verti && sd->bloquer_verti) ||
        (est_horiz && sd->bloquer_horiz))
        g_signal_stop_emission_by_name(menu, "move-scroll");
}

static void _mettre_a_jour_scroll(SousMenu *sm)
{
    _ScrollData *sd = (_ScrollData *)
        g_object_get_data(G_OBJECT(sm->Widget), "_scroll_data");

    if (!sd) {
        sd = g_new0(_ScrollData, 1);
        g_object_set_data_full(G_OBJECT(sm->Widget), "_scroll_data",
                               sd, g_free);
        g_signal_connect(sm->Widget, "move-scroll",
                         G_CALLBACK(_on_move_scroll), sd);
    }
    sd->bloquer_verti = !sm->ScrollVerti;
    sd->bloquer_horiz = !sm->ScrollHoriz;
}

/* ============================================================
   Direction
   ============================================================ */
typedef struct { SousMenuDirection direction; } _ShowData;

static void _on_menu_show(GtkWidget *menu_widget, gpointer data)
{
    _ShowData *sd  = (_ShowData *)data;
    GdkWindow *win = gtk_widget_get_window(menu_widget);
    if (!win) return;

    gint x, y, w, h;
    gdk_window_get_origin(win, &x, &y);
    w = gdk_window_get_width(win);
    h = gdk_window_get_height(win);

    GtkMenu   *menu   = GTK_MENU(menu_widget);
    GtkWidget *attach = gtk_menu_get_attach_widget(menu);
    if (!attach) return;

    GdkWindow *awin = gtk_widget_get_window(attach);
    if (!awin) return;

    gint ax, ay;
    gdk_window_get_origin(awin, &ax, &ay);
    GtkAllocation alloc;
    gtk_widget_get_allocation(attach, &alloc);
    ax += alloc.x; ay += alloc.y;

    gint nx = x, ny = y;
    switch (sd->direction) {
        case SOUSMENU_VERS_BAS:    nx = ax;               ny = ay + alloc.height; break;
        case SOUSMENU_VERS_HAUT:   nx = ax;               ny = ay - h;            break;
        case SOUSMENU_VERS_DROITE: nx = ax + alloc.width; ny = ay;                break;
        case SOUSMENU_VERS_GAUCHE: nx = ax - w;           ny = ay;                break;
    }
    gdk_window_move(win, nx, ny);
}

static void _appliquer_direction(SousMenu *sm)
{
    if (!sm || !sm->Entree || !sm->Widget) return;

    gulong old_id = (gulong)(gsize)
        g_object_get_data(G_OBJECT(sm->Widget), "_show_handler_id");
    if (old_id != 0) {
        g_signal_handler_disconnect(sm->Widget, old_id);
        g_object_set_data(G_OBJECT(sm->Widget), "_show_handler_id",
                          (gpointer)(gsize)0);
    }

    if (sm->Direction == SOUSMENU_VERS_BAS ||
        sm->Direction == SOUSMENU_VERS_HAUT) {
        _ShowData *sd = g_new0(_ShowData, 1);
        sd->direction = sm->Direction;
        g_object_set_data_full(G_OBJECT(sm->Widget), "_show_data", sd, g_free);
        gulong id = g_signal_connect(sm->Widget, "show",
                                     G_CALLBACK(_on_menu_show), sd);
        g_object_set_data(G_OBJECT(sm->Widget), "_show_handler_id",
                          (gpointer)(gsize)id);
        gtk_widget_set_direction(sm->Entree, GTK_TEXT_DIR_LTR);
    } else if (sm->Direction == SOUSMENU_VERS_DROITE) {
        gtk_widget_set_direction(sm->Entree, GTK_TEXT_DIR_LTR);
    } else if (sm->Direction == SOUSMENU_VERS_GAUCHE) {
        gtk_widget_set_direction(sm->Entree, GTK_TEXT_DIR_RTL);
    }
}

/* ============================================================
   CSS
   ============================================================ */
static void _apply_css(SousMenu *sm)
{
    if (!sm->Css) sm->Css = gtk_css_provider_new();

    const gchar *fond   = sm->CouleurFond        ? sm->CouleurFond        : SOUSMENU_COULEUR_FOND;
    const gchar *texte  = sm->CouleurTexte       ? sm->CouleurTexte       : SOUSMENU_COULEUR_TEXTE;
    const gchar *survol = sm->CouleurFondSurvol  ? sm->CouleurFondSurvol  : SOUSMENU_COULEUR_FOND_SURVOL;
    const gchar *tsurvol= sm->CouleurTexteSurvol ? sm->CouleurTexteSurvol : SOUSMENU_COULEUR_TEXTE_SURVOL;

    GString *css = g_string_new("");

    /* ── Menu popup (mode VERTI) ── */
    g_string_append_printf(css,
        "menu {\n"
        "  background-color: %s;\n"
        "  border: 1px solid #cccccc;\n"
        "  border-radius: 4px;\n"
        "  padding: 4px 0;\n"
        "}\n"
        "menuitem {\n"
        "  padding: 8px 20px;\n"
        "  color: %s;\n"
        "}\n"
        "menuitem:hover {\n"
        "  background-color: %s;\n"
        "  color: %s;\n"
        "}\n",
        fond, texte, survol, tsurvol);

    /* ── GtkMenuItem conteneur du panneau horiz (désactivé) ──
     * Supprime le fond blanc et le padding du menuitem wrapper. */
    g_string_append_printf(css,
        "menuitem:disabled {\n"
        "  background-color: %s;\n"
        "  padding: 0;\n"
        "  margin: 0;\n"
        "}\n", fond);

    /* ── Boutons (mode HORIZ) ── */
    g_string_append_printf(css,
        ".sm-btn-horiz {\n"
        "  padding: 6px 14px;\n"
        "  color: %s;\n"
        "  background-color: transparent;\n"
        "  border: 1px solid #cccccc;\n"
        "  border-radius: 3px;\n"
        "}\n"
        ".sm-btn-horiz:hover {\n"
        "  background-color: %s;\n"
        "  color: %s;\n"
        "}\n",
        texte, survol, tsurvol);

    /* ── GtkBox conteneur horiz ── */
    g_string_append_printf(css,
        ".sm-box-horiz {\n"
        "  background-color: %s;\n"

        "}\n", fond);

    /* ── ScrolledWindow : supprime tout fond blanc parasite ──
     * Le viewport interne du GtkScrolledWindow hérite aussi
     * d'un fond blanc par défaut — il faut le cibler explicitement. */
    g_string_append_printf(css,
        ".sm-scroll-horiz {\n"
        "  background-color: %s;\n"
        "  border: none;\n"
        "}\n"
        ".sm-scroll-horiz > viewport {\n"
        "  background-color: %s;\n"
        "}\n"
        ".sm-scroll-horiz > viewport > * {\n"
        "  background-color: %s;\n"
        "}\n"
        ".sm-scroll-horiz undershoot,\n"
        ".sm-scroll-horiz overshoot {\n"
        "  background: none;\n"
        "}\n",
        fond, fond, fond);

    if (sm->StyleTexte) {
        const gchar *sel = (sm->Mode == SOUSMENU_MODE_HORIZ)
                           ? ".sm-btn-horiz label" : "menuitem label";
        g_string_append_printf(css, "%s {\n", sel);
        if (sm->StyleTexte->Font)
            g_string_append_printf(css, "  font-family: %s;\n", sm->StyleTexte->Font);
        if (sm->StyleTexte->FontSize > 0)
            g_string_append_printf(css, "  font-size: %dpx;\n", sm->StyleTexte->FontSize);
        if (sm->StyleTexte->Bold)
            g_string_append(css, "  font-weight: bold;\n");
        if (sm->StyleTexte->Italic)
            g_string_append(css, "  font-style: italic;\n");
        g_string_append(css, "}\n");
    }

    gtk_css_provider_load_from_data(sm->Css, css->str, -1, NULL);

    /* Appliquer sur tous les widgets concernés —
     * PRIORITY_APPLICATION écrase le thème GTK natif              */
    gtk_style_context_add_provider(
        gtk_widget_get_style_context(sm->Widget),
        GTK_STYLE_PROVIDER(sm->Css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    gtk_style_context_add_provider(
        gtk_widget_get_style_context(sm->Entree),
        GTK_STYLE_PROVIDER(sm->Css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    if (sm->Barre)
        gtk_style_context_add_provider(
            gtk_widget_get_style_context(sm->Barre),
            GTK_STYLE_PROVIDER(sm->Css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    if (sm->ScrollWin) {
        gtk_style_context_add_provider(
            gtk_widget_get_style_context(sm->ScrollWin),
            GTK_STYLE_PROVIDER(sm->Css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
        /* Récupérer et styler le viewport interne directement en C */
        GtkWidget *vp = gtk_bin_get_child(GTK_BIN(sm->ScrollWin));
        if (vp && GTK_IS_VIEWPORT(vp)) {
            gtk_style_context_add_provider(
                gtk_widget_get_style_context(vp),
                GTK_STYLE_PROVIDER(sm->Css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
            gtk_viewport_set_shadow_type(GTK_VIEWPORT(vp), GTK_SHADOW_NONE);
        }
    }

    g_string_free(css, TRUE);
}

/* ============================================================
   Helper : initialise le panneau défilant horizontal
   Architecture :
     GtkMenuItem (conteneur non-cliquable)
       └── GtkScrolledWindow  (.sm-scroll-horiz)   ← sm->ScrollWin
             └── GtkBox horizontal (.sm-box-horiz)  ← sm->Barre
                   ├── GtkButton item1
                   ├── GtkButton item2
                   └── ...
   ============================================================ */
static void _init_panneau_horiz(SousMenu *sm)
{
    if (sm->Barre) return; /* déjà créé */

    /* GtkBox horizontal */
    sm->Barre = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_style_context_add_class(
        gtk_widget_get_style_context(sm->Barre), "sm-box-horiz");

    /* GtkScrolledWindow : défilement horizontal automatique */
    sm->ScrollWin = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sm->ScrollWin),
                                   GTK_POLICY_AUTOMATIC,  /* horiz */
                                   GTK_POLICY_NEVER);     /* verti */
    gtk_widget_set_size_request(sm->ScrollWin, sm->LargeurHoriz, -1);
    gtk_style_context_add_class(
        gtk_widget_get_style_context(sm->ScrollWin), "sm-scroll-horiz");

    gtk_container_add(GTK_CONTAINER(sm->ScrollWin), sm->Barre);

    /* GtkMenuItem conteneur (non-cliquable) dans le GtkMenu popup */
    GtkWidget *conteneur = gtk_menu_item_new();
    gtk_widget_set_sensitive(conteneur, FALSE);
    gtk_container_add(GTK_CONTAINER(conteneur), sm->ScrollWin);
    gtk_menu_shell_append(GTK_MENU_SHELL(sm->Widget), conteneur);

    /* Appliquer le CSS sur le conteneur pour supprimer son fond blanc */
    gtk_style_context_add_provider(
        gtk_widget_get_style_context(conteneur),
        GTK_STYLE_PROVIDER(sm->Css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    gtk_widget_show_all(conteneur);

    /* CSS sur ScrollWin et Barre */
    gtk_style_context_add_provider(
        gtk_widget_get_style_context(sm->ScrollWin),
        GTK_STYLE_PROVIDER(sm->Css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    gtk_style_context_add_provider(
        gtk_widget_get_style_context(sm->Barre),
        GTK_STYLE_PROVIDER(sm->Css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    /* Récupérer le viewport interne du GtkScrolledWindow et le styler
     * directement — gtk_widget_show_all l'a créé, on peut y accéder */
    GtkWidget *vp = gtk_bin_get_child(GTK_BIN(sm->ScrollWin));
    if (vp && GTK_IS_VIEWPORT(vp)) {
        gtk_style_context_add_provider(
            gtk_widget_get_style_context(vp),
            GTK_STYLE_PROVIDER(sm->Css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
        gtk_viewport_set_shadow_type(GTK_VIEWPORT(vp), GTK_SHADOW_NONE);
    }

    gtk_menu_item_set_submenu(GTK_MENU_ITEM(sm->Entree), sm->Widget);
    _appliquer_direction(sm);
}

/* ============================================================
   Helper : construit un item GTK
   ============================================================ */
static void _construire_item(SousMenu *sm, _Item *it)
{
    GtkWidget *widget = NULL;

    if (sm->Mode == SOUSMENU_MODE_HORIZ) {
        /* ── MODE HORIZONTAL : GtkButton dans le GtkBox ────────
         * Les séparateurs deviennent un séparateur vertical GTK. */
        _init_panneau_horiz(sm);

        if (it->Type == ITEM_SEPARATEUR) {
            widget = gtk_separator_new(GTK_ORIENTATION_VERTICAL);
            gtk_widget_set_margin_start(widget, 4);
            gtk_widget_set_margin_end(widget, 4);
        } else {
            widget = gtk_button_new_with_label(it->Label);
            gtk_style_context_add_class(
                gtk_widget_get_style_context(widget), "sm-btn-horiz");
            gtk_style_context_add_provider(
                gtk_widget_get_style_context(widget),
                GTK_STYLE_PROVIDER(sm->Css), GTK_STYLE_PROVIDER_PRIORITY_USER);

            if (it->Type == ITEM_FENETRE)
                g_signal_connect(widget, "clicked",
                                 G_CALLBACK(_on_btn_lien_clique), it);
            else if (it->Callback)
                g_signal_connect(widget, "clicked", it->Callback, it->Data);
        }

        it->Widget = widget;
        gtk_box_pack_start(GTK_BOX(sm->Barre), widget, FALSE, FALSE, 0);

    } else {
        /* ── MODE VERTICAL : GtkMenuItem dans le GtkMenu ───────  */
        switch (it->Type) {
            case ITEM_SEPARATEUR:
                widget = gtk_separator_menu_item_new();
                break;
            case ITEM_NORMAL:
                widget = gtk_menu_item_new_with_label(it->Label);
                if (it->Callback)
                    g_signal_connect(widget, "activate", it->Callback, it->Data);
                break;
            case ITEM_FENETRE:
                widget = gtk_menu_item_new_with_label(it->Label);
                g_signal_connect(widget, "activate",
                                 G_CALLBACK(_on_lien_clique), it);
                break;
        }
        if (!widget) return;
        it->Widget = widget;

        gtk_style_context_add_provider(
            gtk_widget_get_style_context(widget),
            GTK_STYLE_PROVIDER(sm->Css), GTK_STYLE_PROVIDER_PRIORITY_USER);

        if (g_list_length(sm->Items) == 1) {
            gtk_menu_item_set_submenu(GTK_MENU_ITEM(sm->Entree), sm->Widget);
            _appliquer_direction(sm);
        }
        gtk_menu_shell_append(GTK_MENU_SHELL(sm->Widget), widget);
    }

    gtk_widget_show(widget);
}

/* ============================================================
   Création / Destruction
   ============================================================ */
SousMenu* Creer_SousMenu(const gchar *id, const gchar *titre)
{
    if (!id || !titre) return NULL;

    SousMenu *sm           = g_malloc0(sizeof(SousMenu));
    sm->Widget             = gtk_menu_new();
    sm->Entree             = gtk_menu_item_new_with_label(titre);
    sm->Barre              = NULL;
    sm->ScrollWin          = NULL;
    sm->Css                = gtk_css_provider_new();
    sm->Id                 = g_strdup(id);
    sm->Titre              = g_strdup(titre);
    sm->Items              = NULL;
    sm->Mode               = SOUSMENU_MODE_VERTI;
    sm->Direction          = SOUSMENU_VERS_BAS;
    sm->ScrollVerti        = FALSE;
    sm->ScrollHoriz        = FALSE;
    sm->LargeurHoriz       = SOUSMENU_LARGEUR_HORIZ_DEF;
    sm->CouleurFond        = g_strdup(SOUSMENU_COULEUR_FOND);
    sm->CouleurTexte       = g_strdup(SOUSMENU_COULEUR_TEXTE);
    sm->CouleurFondSurvol  = g_strdup(SOUSMENU_COULEUR_FOND_SURVOL);
    sm->CouleurTexteSurvol = g_strdup(SOUSMENU_COULEUR_TEXTE_SURVOL);
    sm->StyleTexte         = NULL;
    sm->lay                = Creer_Layout();

    _mettre_a_jour_scroll(sm);
    _apply_css(sm);

    return sm;
}

void Construire_SousMenu(SousMenu *sm)
{
    if (!sm) return;
    _apply_css(sm);
    _appliquer_direction(sm);
    gtk_widget_show_all(sm->Widget);
}

void Detruire_SousMenu(SousMenu *sm)
{
    if (!sm) return;
    g_free(sm->Id);
    g_free(sm->Titre);
    g_free(sm->CouleurFond);
    g_free(sm->CouleurTexte);
    g_free(sm->CouleurFondSurvol);
    g_free(sm->CouleurTexteSurvol);
    if (sm->StyleTexte) Detruire_TextStyle(sm->StyleTexte);
    if (sm->Css)        g_object_unref(sm->Css);
    if (sm->lay)        Detruire_Layout(sm->lay);
    g_list_free_full(sm->Items, _item_free);
    g_free(sm);
}

void Vider_Items_SousMenu(SousMenu *sm)
{
    if (!sm) return;

    if (sm->Barre && GTK_IS_CONTAINER(sm->Barre)) {
        GList *children = gtk_container_get_children(GTK_CONTAINER(sm->Barre));
        for (GList *l = children; l; l = l->next)
            gtk_widget_destroy(GTK_WIDGET(l->data));
        g_list_free(children);
    }

    if (sm->Widget && GTK_IS_CONTAINER(sm->Widget)) {
        GList *children = gtk_container_get_children(GTK_CONTAINER(sm->Widget));
        for (GList *l = children; l; l = l->next)
            gtk_widget_destroy(GTK_WIDGET(l->data));
        g_list_free(children);
    }

    g_list_free_full(sm->Items, _item_free);
    sm->Items = NULL;
}

/* ============================================================
   Ajout d'items
   ============================================================ */
void Ajouter_Item_SousMenu(SousMenu *sm, const gchar *id,
                             const gchar *label,
                             GCallback cb, gpointer data)
{
    if (!sm || !id || !label) return;
    _Item *it    = g_malloc0(sizeof(_Item));
    it->Id       = g_strdup(id);
    it->Label    = g_strdup(label);
    it->Type     = ITEM_NORMAL;
    it->Callback = cb;
    it->Data     = data;
    sm->Items    = g_list_append(sm->Items, it);
    _construire_item(sm, it);
}

void Ajouter_Item_SousMenu_Nom(SousMenu *sm, const gchar *id,
                                const gchar *label,
                                const gchar *action_nom,
                                gpointer data)
{
    if (!sm || !id || !label) return;
    GCallback cb = NULL;
    if (action_nom) {
        extern gpointer CB_Resoudre(const gchar *nom);
        cb = (GCallback)CB_Resoudre(action_nom);
    }
    Ajouter_Item_SousMenu(sm, id, label, cb, data);
}

void Ajouter_Sep_SousMenu(SousMenu *sm)
{
    if (!sm) return;
    _Item *it = g_malloc0(sizeof(_Item));
    it->Id    = g_strdup("__sep__");
    it->Type  = ITEM_SEPARATEUR;
    sm->Items = g_list_append(sm->Items, it);
    _construire_item(sm, it);
}

void Ajouter_Lien_SousMenu(SousMenu *sm, const gchar *id,
                             const gchar *label,
                             GtkWidget *fenetre_cible)
{
    if (!sm || !id || !label) return;
    _Item *it        = g_malloc0(sizeof(_Item));
    it->Id           = g_strdup(id);
    it->Label        = g_strdup(label);
    it->Type         = ITEM_FENETRE;
    it->FenetreCible = fenetre_cible;
    sm->Items        = g_list_append(sm->Items, it);
    _construire_item(sm, it);
}

/* ============================================================
   Item espèce : image à gauche + nom + fond coloré
   Architecture du GtkMenuItem :
     GtkMenuItem
       └── GtkBox horiz
             ├── GtkImage  (miniature 32×32)
             └── GtkLabel  (nom de l'espèce)
   Le fond coloré est appliqué via CSS sur le GtkMenuItem.
   ============================================================ */
void Ajouter_Item_SousMenu_Espece(SousMenu    *sm,
                                   const gchar *id,
                                   const gchar *nom,
                                   const gchar *chemin_image,
                                   const gchar *couleur_fond,
                                   GCallback    cb,
                                   gpointer     data)
{
    if (!sm || !id || !nom) return;

    /* ── Conteneur hbox ── */
    GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_set_margin_start(hbox, 6);
    gtk_widget_set_margin_end(hbox, 10);
    gtk_widget_set_margin_top(hbox, 4);
    gtk_widget_set_margin_bottom(hbox, 4);

    /* ── Image ── */
    if (chemin_image && *chemin_image) {
        GdkPixbuf *pb = gdk_pixbuf_new_from_file_at_scale(
                            chemin_image, 32, 32, TRUE, NULL);
        GtkWidget *img = pb ? gtk_image_new_from_pixbuf(pb)
                            : gtk_image_new_from_icon_name(
                                  "image-missing", GTK_ICON_SIZE_LARGE_TOOLBAR);
        if (pb) g_object_unref(pb);
        gtk_box_pack_start(GTK_BOX(hbox), img, FALSE, FALSE, 0);
    }

    /* ── Label ── */
    GtkWidget *lbl = gtk_label_new(nom);
    gtk_label_set_xalign(GTK_LABEL(lbl), 0.0);
    gtk_box_pack_start(GTK_BOX(hbox), lbl, TRUE, TRUE, 0);

    /* ── GtkMenuItem ── */
    GtkWidget *item = gtk_menu_item_new();
    gtk_container_add(GTK_CONTAINER(item), hbox);

    /* ── CSS fond coloré + survol ── */
    if (couleur_fond && *couleur_fond) {
        GtkCssProvider *css = gtk_css_provider_new();
        gchar *rule = g_strdup_printf(
            "menuitem#%s {"
            "  background-color: %s;"
            "}"
            "menuitem#%s:hover {"
            "  background-color: shade(%s, 0.85);"
            "}",
            id, couleur_fond, id, couleur_fond);
        gtk_css_provider_load_from_data(css, rule, -1, NULL);
        g_free(rule);
        gtk_widget_set_name(item, id);
        gtk_style_context_add_provider(
            gtk_widget_get_style_context(item),
            GTK_STYLE_PROVIDER(css),
            GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
        g_object_unref(css);
    }

    if (cb)
        g_signal_connect(item, "activate", cb, data);

    gtk_menu_shell_append(GTK_MENU_SHELL(sm->Widget), item);
    gtk_widget_show_all(item);

    /* Attacher le sous-menu au GtkMenuItem d'entrée si c'est le 1er item */
    if (g_list_length(sm->Items) == 0) {
        gtk_menu_item_set_submenu(GTK_MENU_ITEM(sm->Entree), sm->Widget);
        _appliquer_direction(sm);
    }

    /* Enregistrer dans la liste interne (comme item normal sans widget séparé) */
    _Item *it    = g_malloc0(sizeof(_Item));
    it->Id       = g_strdup(id);
    it->Label    = g_strdup(nom);
    it->Type     = ITEM_NORMAL;
    it->Callback = cb;
    it->Data     = data;
    it->Widget   = item;
    sm->Items    = g_list_append(sm->Items, it);
}

void Ajouter_SousMenu_SousMenu(SousMenu *parent, SousMenu *enfant)
{
    if (!parent || !enfant) return;
    _appliquer_direction(enfant);
    gtk_menu_shell_append(GTK_MENU_SHELL(parent->Widget), enfant->Entree);
    gtk_widget_show(enfant->Entree);
}

/* ============================================================
   Mode d'affichage
   ============================================================ */
void Set_SousMenu_Mode(SousMenu *sm, SousMenuMode mode)
{
    if (!sm) return;
    sm->Mode = mode;
    /*
     * Note : appeler SM_MODE_HORIZ AVANT d'ajouter des items.
     * La migration d'items existants depuis VERTI vers HORIZ
     * n'est pas supportée (types de widgets incompatibles).
     */
    if (mode == SOUSMENU_MODE_HORIZ && !sm->Barre)
        _init_panneau_horiz(sm);
}

void Set_SousMenu_LargeurHoriz(SousMenu *sm, gint largeur_px)
{
    if (!sm || largeur_px <= 0) return;
    sm->LargeurHoriz = largeur_px;
    if (sm->ScrollWin)
        gtk_widget_set_size_request(sm->ScrollWin, largeur_px, -1);
}

/* ============================================================
   Direction
   ============================================================ */
void Set_SousMenu_Direction(SousMenu *sm, SousMenuDirection direction)
{
    if (!sm) return;
    sm->Direction = direction;
    if (sm->Widget && sm->Entree)
        _appliquer_direction(sm);
}

/* ============================================================
   Contrôle du défilement clavier (mode VERTI)
   ============================================================ */
void Set_SousMenu_Scroll_Verti(SousMenu *sm, gboolean actif)
{
    if (!sm) return;
    sm->ScrollVerti = actif;
    if (sm->Widget) _mettre_a_jour_scroll(sm);
}

void Set_SousMenu_Scroll_Horiz(SousMenu *sm, gboolean actif)
{
    if (!sm) return;
    sm->ScrollHoriz = actif;
    if (sm->Widget) _mettre_a_jour_scroll(sm);
}

/* ============================================================
   Style
   ============================================================ */
void Set_SousMenu_CouleurFond(SousMenu *sm, const gchar *couleur)
{
    if (!sm || !couleur) return;
    g_free(sm->CouleurFond);
    sm->CouleurFond = g_strdup(couleur);
    if (sm->Widget) _apply_css(sm);
}

void Set_SousMenu_CouleurTexte(SousMenu *sm, const gchar *couleur)
{
    if (!sm || !couleur) return;
    g_free(sm->CouleurTexte);
    sm->CouleurTexte = g_strdup(couleur);
    if (sm->Widget) _apply_css(sm);
}

void Set_SousMenu_CouleurSurvol(SousMenu *sm, const gchar *couleur)
{
    if (!sm || !couleur) return;
    g_free(sm->CouleurFondSurvol);
    sm->CouleurFondSurvol = g_strdup(couleur);
    g_free(sm->CouleurTexteSurvol);
    sm->CouleurTexteSurvol = g_strdup(SOUSMENU_COULEUR_TEXTE_SURVOL);
    if (sm->Widget) _apply_css(sm);
}

void Set_SousMenu_StyleTexte(SousMenu *sm, TextStyle *style)
{
    if (!sm || !style) return;
    if (sm->StyleTexte) Detruire_TextStyle(sm->StyleTexte);
    sm->StyleTexte = style;
    if (sm->Widget) _apply_css(sm);
}

/* ============================================================
   Accesseurs
   ============================================================ */
GtkWidget* Get_SousMenu_Widget(SousMenu *sm)
{
    if (!sm) return NULL;
    return sm->Widget;
}

GtkWidget* Get_SousMenu_Entree(SousMenu *sm)
{
    if (!sm) return NULL;
    return sm->Entree;
}
