#include "ui_poisson.h"
#include "ui_panel.h"
#include "app.h"
#include "fenetre.h"
#include "HeaderBar.h"
#include "menu.h"
#include "sousmenu.h"
#include "toolbar.h"
#include "button.h"
#include "Label.h"
#include "box.h"
#include "layout.h"
#include "structures.h"
#include "types_poissons.h"
#include "rendu_bp.h"
#include "bandes.h"
#include "dialogbox.h"
#include "ui_callbacks.h"
#include "requins.h"
#include "actions_poisson.h"
#include "algues.h"
#include <gtk/gtk.h>
#include <stdlib.h>
#include <math.h>

static GtkWidget *g_main_window = NULL;

/* ── Helper : toggle style bouton curseur ── */
static void _toggle_btn_style(GtkWidget *btn, int actif)
{
    if (!btn) return;
    GtkStyleContext *ctx = gtk_widget_get_style_context(btn);
    if (actif) {
        gtk_style_context_remove_class(ctx, "toolbar-btn");
        gtk_style_context_add_class(ctx, "toolbar-curseur-actif");
    } else {
        gtk_style_context_remove_class(ctx, "toolbar-curseur-actif");
        gtk_style_context_add_class(ctx, "toolbar-btn");
    }
}

/* ── Clic sur le canvas ── */
gboolean canvas_clic(GtkWidget *w, GdkEventButton *e, gpointer d)
{
    (void)w; (void)d;

    if (e->button == 1) {
        if (App->placement_algue_actif) {
            int h = gtk_widget_get_allocated_height(w);
            if (h <= 0) h = App->hauteur;
            App->souris_x = e->x;
            App->souris_y = e->y;
            algues_ajouter(e->x, h, App->largeur, h);
            App->placement_algue_actif = 0;
            rendu_bp_rafraichir();
            return TRUE;
        }

        /* ── Mode curseur POISSON : clic = choisir le poisson le plus proche ── */
        if (App->curseur_poisson_actif) {
            Fish   *proche = NULL;
            double  dmin   = 80.0 * 80.0;
            for (Bande *b = App->bandes; b; b = b->next) {
                if (!b->taille) continue;
                for (Fish *f = b->poissons; f; f = f->next) {
                    if (!f->alive) continue;
                    double dx = f->position.x - e->x;
                    double dy = f->position.y - e->y;
                    double d2 = dx*dx + dy*dy;
                    if (d2 < dmin) { dmin = d2; proche = f; }
                }
            }
            /* Toggle : reclique sur le même → désélectionner */
            if (proche && proche == App->poisson_controle)
                App->poisson_controle = NULL;
            else
                App->poisson_controle = proche;
            rendu_bp_rafraichir();
            return TRUE;
        }

        /* ── Mode curseur REQUIN : clic = choisir le requin le plus proche ── */
        if (App->curseur_requin_actif) {
            Requin *proche = NULL;
            double  dmin   = 100.0 * 100.0;
            for (Requin *r = requins_liste; r; r = r->next) {
                if (!r->actif) continue;
                double dx = r->position.x - e->x;
                double dy = r->position.y - e->y;
                double d2 = dx*dx + dy*dy;
                if (d2 < dmin) { dmin = d2; proche = r; }
            }
            if (proche && (Requin*)App->requin_controle == proche)
                App->requin_controle = NULL;
            else
                App->requin_controle = proche;
            rendu_bp_rafraichir();
            return TRUE;
        }

        /* ── Mode normal ── */
        gboolean ctrl = (e->state & GDK_CONTROL_MASK) != 0;
        Bande *proche_b = NULL;
        double dmin_b   = 60.0 * 60.0;
        for (Bande *b = App->bandes; b; b = b->next) {
            if (!b->taille) continue;
            for (Fish *f = b->poissons; f; f = f->next) {
                if (!f->alive) continue;
                double dx = f->position.x - e->x;
                double dy = f->position.y - e->y;
                double d2 = dx*dx + dy*dy;
                if (d2 < dmin_b) { dmin_b = d2; proche_b = b; }
            }
        }
        if (proche_b && ctrl)
            ui_popup_bande(g_main_window, proche_b, e->x, e->y);
        else if (!ctrl && App->type_actif >= 0 && App->type_actif < NB_TYPES)
            bandes_spawner_poisson(e->x, e->y, App->type_actif);

    } else if (e->button == 3) {
        Obstacle *o = malloc(sizeof(Obstacle));
        o->x       = e->x - 30; o->y = e->y - 25;
        o->largeur = 60 + rand() % 50;
        o->hauteur = 45 + rand() % 40;
        o->next    = App->obstacles;
        App->obstacles = o;
    }

    rendu_bp_rafraichir();
    return TRUE;
}

/* ── Mouvement souris : suivi automatique ── */
gboolean canvas_souris(GtkWidget *w, GdkEventMotion *e, gpointer d)
{
    (void)w; (void)d;

    /* Toujours mémoriser la position souris */
    App->souris_x = e->x;
    App->souris_y = e->y;

    /* Prédateur classique */
    if (App->predateur.actif) {
        App->predateur.prev_x     = App->predateur.position.x;
        App->predateur.prev_y     = App->predateur.position.y;
        App->predateur.position.x = e->x;
        App->predateur.position.y = e->y;
    }

    return TRUE;
}

/* ── Callbacks boutons panel ── */
static void _cb_ajouter(GtkWidget *btn, gpointer data)
{ (void)btn; (void)data; ui_dialog_ajouter_groupe(g_main_window); }

static void _cb_stats(GtkWidget *btn, gpointer data)
{ (void)btn; (void)data; ui_dialog_stats(g_main_window); }

static void _cb_vider(GtkWidget *btn, gpointer data)
{ (void)btn; (void)data; ui_dialog_vider(g_main_window); }

static void _cb_save(GtkWidget *btn, gpointer data)
{ (void)btn; (void)data; simulation_sauvegarder_dialogue(NULL); }

static void _cb_load(GtkWidget *btn, gpointer data)
{ (void)btn; (void)data; simulation_charger_dialogue(NULL); }

/* ── Callbacks boutons curseur ── */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
static void _cb_curseur_poisson(GtkWidget *btn, gpointer data)
{
    (void)btn; (void)data;
    App->curseur_poisson_actif = !App->curseur_poisson_actif;
    if (!App->curseur_poisson_actif)
        App->poisson_controle = NULL;
    /* Désactiver l'autre mode si actif */
    if (App->curseur_poisson_actif && App->curseur_requin_actif) {
        App->curseur_requin_actif = 0;
        App->requin_controle      = NULL;
        _toggle_btn_style(App->btn_curseur_requin, 0);
    }
    _toggle_btn_style(App->btn_curseur_poisson, App->curseur_poisson_actif);
    rendu_bp_rafraichir();
}
#pragma GCC diagnostic pop

static void _cb_curseur_requin(GtkWidget *btn, gpointer data)
{
    (void)btn; (void)data;
    App->curseur_requin_actif = !App->curseur_requin_actif;
    if (!App->curseur_requin_actif)
        App->requin_controle = NULL;
    /* Désactiver l'autre mode si actif */
    if (App->curseur_requin_actif && App->curseur_poisson_actif) {
        App->curseur_poisson_actif = 0;
        App->poisson_controle      = NULL;
        _toggle_btn_style(App->btn_curseur_poisson, 0);
    }
    _toggle_btn_style(App->btn_curseur_requin, App->curseur_requin_actif);
    rendu_bp_rafraichir();
}

static void _construire_menu(Fenetre *f)
{
    Menu *M = Creer_Menu("M");

    SousMenu *m_sim = Creer_SousMenu("m_sim", "Simulation");
    Ajouter_Item_SousMenu_Nom(m_sim, "mi_pause",     "Pause / Reprendre",  "poisson_pause",     NULL);
    Ajouter_Item_SousMenu_Nom(m_sim, "mi_obstacle",  "Ajouter obstacle",   "poisson_obstacle",  NULL);
    Ajouter_Item_SousMenu_Nom(m_sim, "mi_predateur", "Predateur On/Off",   "poisson_predateur", NULL);
    Ajouter_Item_SousMenu_Nom(m_sim, "mi_tortue",    "Spawner tortue",     "poisson_tortue",    NULL);
    Ajouter_Item_SousMenu_Nom(m_sim, "mi_baleine",   "Passer baleine",     "poisson_baleine",   NULL);
    Ajouter_Item_SousMenu_Nom(m_sim, "mi_baleine_stop", "Arrêter baleine", "poisson_baleine_arreter", NULL);
    Ajouter_Item_SousMenu_Nom(m_sim, "mi_requin",    "Spawner requin",     "poisson_requin",    NULL);
    Ajouter_Item_SousMenu_Nom(m_sim, "mi_suppr_espece", "Supprimer espèce","poisson_supprimer_espece", NULL);
    Ajouter_SousMenu_Menu(M, m_sim);

    SousMenu *m_types = Creer_SousMenu("m_types", "Types de poissons");
    char id[32], action[32];
    for (int i = 0; i < NB_TYPES; i++) {
        snprintf(id,     sizeof(id),     "mi_type%d", i);
        snprintf(action, sizeof(action), "poisson_type_%d", i);
        GCallback cb = (GCallback)CB_Resoudre(action);
        Ajouter_Item_SousMenu_Espece(m_types, id,
            TYPES_POISSONS[i].nom,
            TYPES_POISSONS[i].image_menu,
            TYPES_POISSONS[i].couleur_chef,
            cb, NULL);
    }
    Ajouter_SousMenu_Menu(M, m_types);
    Construire_Menu(M);
    Ajouter_Widget_Fenetre(f, M->Widget);
    ui_panel_set_menu_types(m_types);
}

static void _construire_barre(Fenetre *f)
{
    Box *barre = Creer_Box("barre", ORIENT_HORIZ, SPACING_NORMAL);
    Set_Box_Border(barre, 5, 5, "#0d2137");
    Appliquer_Box_Style(barre);

    /* CSS global */
    {
        GtkCssProvider *prov = gtk_css_provider_new();
        gtk_css_provider_load_from_data(prov,
            "box.barre-toolbar {"
            "  background: linear-gradient(180deg, #0d2137 0%, #081825 100%);"
            "  border-bottom: 2px solid #1e90ff;"
            "}"
            "button.toolbar-btn {"
            "  background: rgba(255,255,255,0.07);"
            "  color: #b8d8f0;"
            "  border: 1px solid rgba(30,144,255,0.30);"
            "  border-radius: 5px;"
            "  padding: 4px 10px;"
            "  font-size: 12px;"
            "  min-height: 0;"
            "}"
            "button.toolbar-btn:hover {"
            "  background: rgba(30,144,255,0.25);"
            "  color: #ffffff;"
            "  border-color: #1e90ff;"
            "}"
            "button.toolbar-btn:active { background: #1e6abf; }"
            "button.toolbar-action {"
            "  background: rgba(0,200,150,0.15);"
            "  color: #7fffd4;"
            "  border: 1px solid rgba(0,200,150,0.40);"
            "  border-radius: 5px;"
            "  padding: 4px 12px;"
            "  font-size: 12px;"
            "  font-weight: bold;"
            "  min-height: 0;"
            "}"
            "button.toolbar-action:hover {"
            "  background: rgba(0,200,150,0.30);"
            "  color: #ffffff;"
            "  border-color: #00c896;"
            "}"
            /* Bouton curseur actif : fond jaune/doré */
            "button.toolbar-curseur-actif {"
            "  background: rgba(255,200,0,0.30);"
            "  color: #ffe066;"
            "  border: 2px solid #ffcc00;"
            "  border-radius: 5px;"
            "  padding: 4px 10px;"
            "  font-size: 12px;"
            "  font-weight: bold;"
            "  min-height: 0;"
            "}"
            "button.toolbar-curseur-actif:hover {"
            "  background: rgba(255,200,0,0.50);"
            "  color: #ffffff;"
            "}"
            "label.stats-label {"
            "  color: rgba(180,210,240,0.70);"
            "  font-size: 11px;"
            "  font-style: italic;"
            "  margin-left: 8px;"
            "  margin-right: 8px;"
            "}"
            "button.toolbar-save {"
            "  background: linear-gradient(135deg, #20b060, #158040);"
            "  color: white; border: none;"
            "  border-radius: 5px; padding: 4px 10px;"
            "  font-size: 12px;"
            "}"
            "button.toolbar-save:hover { background: #28d070; }"
            "button.toolbar-load {"
            "  background: linear-gradient(135deg, #6060c0, #4040a0);"
            "  color: white; border: none;"
            "  border-radius: 5px; padding: 4px 10px;"
            "  font-size: 12px;"
            "}"
            "button.toolbar-load:hover { background: #7070d0; }"
            "label.label-sauvegarde {"
            "  color: #90ee90;"
            "  font-size: 11px;"
            "  font-style: italic;"
            "}"
            , -1, NULL);
        gtk_style_context_add_provider_for_screen(
            gdk_screen_get_default(),
            GTK_STYLE_PROVIDER(prov),
            GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
        g_object_unref(prov);
    }

    gtk_style_context_add_class(
        gtk_widget_get_style_context(barre->Widget), "barre-toolbar");

    #define BTN_SIM(id, label, action) do { \
        Button *_b = Creer_Button(id, label); \
        Set_Button_BorderRadius(_b, 5); \
        Set_Button_Action(_b, action); \
        Appliquer_Button_Style(_b); \
        gtk_style_context_add_class( \
            gtk_widget_get_style_context(_b->Widget), "toolbar-btn"); \
        Ajouter_Box(barre, _b->Widget); \
    } while(0)

    BTN_SIM("btn_pause",      "⏸ Pause",     "poisson_pause");
    BTN_SIM("btn_obs",        "🪨 Obstacle",  "poisson_obstacle");
    BTN_SIM("btn_obs_sup", "❌ Obstacle", "poisson_obstacle_supprimer");
    BTN_SIM("btn_algue",      "Algue",       "poisson_algue_ajouter");
    BTN_SIM("btn_algue_sup",  "X Algue",     "poisson_algue_supprimer");
    /*BTN_SIM("btn_pred",       "💀 Prédateur", "poisson_predateur");*/
    BTN_SIM("btn_tortue",     "🐢 Tortue",    "poisson_tortue");
    BTN_SIM("btn_requin",     "🦈 Requin",    "poisson_requin");
    BTN_SIM("btn_requin_sup", "❌ Requin",    "poisson_requin_supprimer");
    #undef BTN_SIM

    /* ── Séparateur ── */
    gtk_box_pack_start(GTK_BOX(barre->Widget),
        gtk_separator_new(GTK_ORIENTATION_VERTICAL), FALSE, FALSE, 6);

    /* ── Bouton curseur POISSON ── */
    /*GtkWidget *btn_cp = gtk_button_new_with_label("🖱 Curseur");
    gtk_style_context_add_class(gtk_widget_get_style_context(btn_cp), "toolbar-btn");
    g_signal_connect(btn_cp, "clicked", G_CALLBACK(_cb_curseur_poisson), NULL);
    gtk_box_pack_start(GTK_BOX(barre->Widget), btn_cp, FALSE, FALSE, 2);
    App->btn_curseur_poisson  = btn_cp;
    App->curseur_poisson_actif = 0;
    App->poisson_controle      = NULL;*/

    /* ── Bouton curseur REQUIN ── */
    GtkWidget *btn_cr = gtk_button_new_with_label("🦈 Curseur");
    gtk_style_context_add_class(gtk_widget_get_style_context(btn_cr), "toolbar-btn");
    g_signal_connect(btn_cr, "clicked", G_CALLBACK(_cb_curseur_requin), NULL);
    gtk_box_pack_start(GTK_BOX(barre->Widget), btn_cr, FALSE, FALSE, 2);
    App->btn_curseur_requin  = btn_cr;
    App->curseur_requin_actif = 0;
    App->requin_controle      = NULL;

    /* ── Séparateur ── */
    gtk_box_pack_start(GTK_BOX(barre->Widget),
        gtk_separator_new(GTK_ORIENTATION_VERTICAL), FALSE, FALSE, 6);

    /* ── Boutons panel (accent vert) ── */
    GtkWidget *btn_ajout = gtk_button_new_with_label("＋ Groupe");
    gtk_style_context_add_class(gtk_widget_get_style_context(btn_ajout), "toolbar-action");
    g_signal_connect(btn_ajout, "clicked", G_CALLBACK(_cb_ajouter), NULL);
    gtk_box_pack_start(GTK_BOX(barre->Widget), btn_ajout, FALSE, FALSE, 2);

    GtkWidget *btn_stat = gtk_button_new_with_label("📊 Stats");
    gtk_style_context_add_class(gtk_widget_get_style_context(btn_stat), "toolbar-action");
    g_signal_connect(btn_stat, "clicked", G_CALLBACK(_cb_stats), NULL);
    gtk_box_pack_start(GTK_BOX(barre->Widget), btn_stat, FALSE, FALSE, 2);

    GtkWidget *btn_vid = gtk_button_new_with_label("🗑 Vider");
    gtk_style_context_add_class(gtk_widget_get_style_context(btn_vid), "toolbar-action");
    g_signal_connect(btn_vid, "clicked", G_CALLBACK(_cb_vider), NULL);
    gtk_box_pack_start(GTK_BOX(barre->Widget), btn_vid, FALSE, FALSE, 2);

    /* ── Séparateur ── */
    gtk_box_pack_start(GTK_BOX(barre->Widget),
        gtk_separator_new(GTK_ORIENTATION_VERTICAL), FALSE, FALSE, 6);

    /* ── Boutons Sauvegarder / Charger ── */
    GtkWidget *btn_save = gtk_button_new_with_label("💾 Sauvegarder");
    gtk_style_context_add_class(gtk_widget_get_style_context(btn_save), "toolbar-save");
    g_signal_connect(btn_save, "clicked", G_CALLBACK(_cb_save), NULL);
    gtk_box_pack_start(GTK_BOX(barre->Widget), btn_save, FALSE, FALSE, 2);

    GtkWidget *btn_load = gtk_button_new_with_label("📂 Charger");
    gtk_style_context_add_class(gtk_widget_get_style_context(btn_load), "toolbar-load");
    g_signal_connect(btn_load, "clicked", G_CALLBACK(_cb_load), NULL);
    gtk_box_pack_start(GTK_BOX(barre->Widget), btn_load, FALSE, FALSE, 2);

    /* Label feedback sauvegarde */
    GtkWidget *lbl_save = gtk_label_new("");
    gtk_style_context_add_class(gtk_widget_get_style_context(lbl_save), "label-sauvegarde");
    gtk_widget_set_margin_start(lbl_save, 6);
    gtk_box_pack_start(GTK_BOX(barre->Widget), lbl_save, FALSE, FALSE, 2);
    App->label_sauvegarde = lbl_save;

    MonLabel *lbl = Creer_Label("Bandes: 0  |  Poissons: 0");
    gtk_style_context_add_class(gtk_widget_get_style_context(lbl->Widget), "stats-label");
    Ajouter_Box(barre, lbl->Widget);
    App->label_stats = lbl->Widget;

    GtkWidget *toolbar_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(toolbar_scroll),
        GTK_POLICY_AUTOMATIC, GTK_POLICY_NEVER);
    gtk_scrolled_window_set_shadow_type(GTK_SCROLLED_WINDOW(toolbar_scroll),
        GTK_SHADOW_NONE);
    gtk_widget_set_size_request(toolbar_scroll, -1, 46);
    gtk_widget_set_hexpand(toolbar_scroll, TRUE);
    gtk_widget_set_vexpand(toolbar_scroll, FALSE);
    gtk_widget_set_halign(toolbar_scroll, GTK_ALIGN_FILL);
    gtk_container_add(GTK_CONTAINER(toolbar_scroll), Get_Box_Container(barre));
    gtk_box_pack_start(GTK_BOX(f->Container), toolbar_scroll, FALSE, TRUE, 0);
}

static void _construire_canvas(GtkWidget *hbox)
{
    GtkWidget *canvas = gtk_drawing_area_new();
    gtk_widget_set_hexpand(canvas, TRUE);
    gtk_widget_set_vexpand(canvas, TRUE);
    gtk_widget_set_halign(canvas, GTK_ALIGN_FILL);
    gtk_widget_set_valign(canvas, GTK_ALIGN_FILL);
    gtk_widget_set_size_request(canvas, -1, -1);
    gtk_widget_add_events(canvas, GDK_BUTTON_PRESS_MASK | GDK_POINTER_MOTION_MASK);
    g_signal_connect(canvas, "draw",                G_CALLBACK(rendu_bp_frame),  NULL);
    g_signal_connect(canvas, "button-press-event",  G_CALLBACK(canvas_clic),     NULL);
    g_signal_connect(canvas, "motion-notify-event", G_CALLBACK(canvas_souris),   NULL);
    App->drawing_area = canvas;
    gtk_widget_set_can_focus(canvas, TRUE);
    gtk_box_pack_start(GTK_BOX(hbox), canvas, TRUE, TRUE, 0);
}

void UI_Construire_Poisson(void)
{
    Fenetre *f = Creer_Fenetre("f", "Banc de Poissons", 1200, 700);
    Set_Fenetre_BgColor(f, "white");
    Set_Fenetre_Default_Position(f, POS_CENTRE);
    Set_Fenetre_Resizable(f, TRUE);
    Set_Fenetre_Scrollable(f, FALSE);
    Construire_Fenetre(f);

    HeaderBar *hb = Creer_HeaderBar("hb", "Banc de Poissons");
    Set_HeaderBar_BgColor(hb, "white");
    Appliquer_HeaderBar_Style(hb);
    Ajouter_Widget_Fenetre(f, hb->Widget);

    _construire_menu(f);
    _construire_barre(f);

    GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_size_request(hbox, 1, -1);
    gtk_widget_set_hexpand(hbox, TRUE);
    gtk_widget_set_vexpand(hbox, TRUE);
    gtk_widget_set_halign(hbox, GTK_ALIGN_FILL);
    gtk_widget_set_valign(hbox, GTK_ALIGN_FILL);

    _construire_canvas(hbox);

    GtkWidget *panel = ui_panel_creer();
    GtkWidget *panel_slot = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_size_request(panel_slot, 260, -1);
    gtk_widget_set_hexpand(panel_slot, FALSE);
    gtk_widget_set_vexpand(panel_slot, TRUE);
    gtk_widget_set_halign(panel_slot, GTK_ALIGN_FILL);
    gtk_widget_set_valign(panel_slot, GTK_ALIGN_FILL);

    gtk_widget_set_size_request(panel, 260, -1);
    gtk_widget_set_hexpand(panel, FALSE);
    gtk_widget_set_vexpand(panel, TRUE);
    gtk_widget_set_halign(panel, GTK_ALIGN_FILL);
    gtk_widget_set_valign(panel, GTK_ALIGN_FILL);
    gtk_box_pack_start(GTK_BOX(panel_slot), panel, TRUE, TRUE, 0);
    gtk_box_pack_end(GTK_BOX(hbox), panel_slot, FALSE, TRUE, 0);

    gtk_box_pack_start(GTK_BOX(f->Container), hbox, TRUE, TRUE, 0);

    App->fond = cairo_image_surface_create_from_png("blue.png");
    Afficher_Fenetre(f);
    App->largeur = 1100;
    App->hauteur = 600;
    App->placement_algue_actif = 0;

    g_main_window = gtk_widget_get_toplevel(App->drawing_area);
    ui_panel_connecter_signaux(g_main_window);
}
