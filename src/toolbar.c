#include "toolbar.h"
#include <string.h>
#include <stdlib.h>

/* ============================================================
   CSS interne
   ============================================================ */
static void _apply_css(Toolbar *tb)
{
    if (!tb || !tb->Widget) return;

    if (tb->Css) {
        gtk_style_context_remove_provider_for_screen(
            gdk_screen_get_default(), GTK_STYLE_PROVIDER(tb->Css));
        g_object_unref(tb->Css);
        tb->Css = NULL;
    }

    gtk_widget_set_name(tb->Widget, tb->Id);
    tb->Css = gtk_css_provider_new();

    GString *css = g_string_new("");
    g_string_append_printf(css, "#%s {", tb->Id);
    if (tb->ColorBg)
        g_string_append_printf(css, "background-color: %s;", tb->ColorBg);
    g_string_append(css, "}");

    gtk_css_provider_load_from_data(tb->Css, css->str, -1, NULL);
    gtk_style_context_add_provider_for_screen(
        gdk_screen_get_default(),
        GTK_STYLE_PROVIDER(tb->Css),
        GTK_STYLE_PROVIDER_PRIORITY_USER);

    g_string_free(css, TRUE);
}

/* ============================================================
   Création / Destruction
   ============================================================ */
Toolbar* Creer_Toolbar(const gchar *id)
{
    Toolbar *tb = calloc(1, sizeof(Toolbar));
    if (!tb) return NULL;
    tb->Id          = g_strdup(id ? id : "toolbar");
    tb->Style       = TOOLBAR_ICONE_COTE;
    tb->Orientation = TOOLBAR_HORIZ;

    tb->Widget = gtk_toolbar_new();
    gtk_widget_set_name(tb->Widget, tb->Id);
    gtk_toolbar_set_style(GTK_TOOLBAR(tb->Widget), GTK_TOOLBAR_BOTH_HORIZ);
    gtk_orientable_set_orientation(GTK_ORIENTABLE(tb->Widget),
                                   GTK_ORIENTATION_HORIZONTAL);
    _apply_css(tb);
    return tb;
}

void Detruire_Toolbar(Toolbar *tb)
{
    if (!tb) return;
    g_free(tb->Id);
    if (tb->ColorBg) g_free(tb->ColorBg);
    if (tb->Css) {
        gtk_style_context_remove_provider_for_screen(
            gdk_screen_get_default(), GTK_STYLE_PROVIDER(tb->Css));
        g_object_unref(tb->Css);
    }
    if (tb->Widget && GTK_IS_WIDGET(tb->Widget))
        gtk_widget_destroy(tb->Widget);
    free(tb);
}

/* ============================================================
   Liaisons
   ============================================================ */
void Set_Toolbar_ParentWindow(Toolbar *tb, GtkWidget *window)
{
    if (tb) tb->ParentWindow = window;
}

void Set_Toolbar_TextView(Toolbar *tb, GtkWidget *textview)
{
    if (tb) tb->TextView = textview;
}

/* ============================================================
   Ajout d'éléments
   ============================================================ */

/* Wrapper pour adapter ToolbarAction(gpointer) au signal GTK clicked(GtkWidget*, gpointer) */
typedef struct {
    ToolbarAction action;
    void         *data;
} _ToolWrapper;

static void _bridge(GtkWidget *w, gpointer user_data)
{
    (void)w;
    _ToolWrapper *tw = (_ToolWrapper *)user_data;
    if (tw && tw->action)
        tw->action(tw->data);
}

static void _wrapper_free(gpointer data, GClosure *closure)
{
    (void)closure;
    free(data);
}

void Toolbar_Ajouter_Bouton(Toolbar *tb,
                              const gchar *id,
                              const gchar *label,
                              const gchar *icon_name,
                              ToolbarAction action,
                              void *data,
                              const gchar *tooltip)
{
    if (!tb || !tb->Widget) return;

    GtkWidget *icon = gtk_image_new_from_icon_name(
        icon_name ? icon_name : "image-missing",
        GTK_ICON_SIZE_SMALL_TOOLBAR);

    GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_box_pack_start(GTK_BOX(hbox), icon, FALSE, FALSE, 0);
    if (label && *label) {
        GtkWidget *lbl = gtk_label_new(label);
        gtk_box_pack_start(GTK_BOX(hbox), lbl, FALSE, FALSE, 0);
    }

    GtkWidget *btn = gtk_button_new();
    gtk_button_set_relief(GTK_BUTTON(btn), GTK_RELIEF_NONE);
    gtk_container_add(GTK_CONTAINER(btn), hbox);

    if (tooltip) gtk_widget_set_tooltip_text(btn, tooltip);

    if (action) {
        _ToolWrapper *tw = malloc(sizeof(_ToolWrapper));
        tw->action = action;
        tw->data   = data;
        g_signal_connect_data(btn, "clicked",
            G_CALLBACK(_bridge), tw,
            (GClosureNotify)_wrapper_free, 0);
    }

    GtkToolItem *item = gtk_tool_item_new();
    if (id) gtk_widget_set_name(GTK_WIDGET(item), id);
    gtk_container_add(GTK_CONTAINER(item), btn);

    gtk_toolbar_insert(GTK_TOOLBAR(tb->Widget), item, -1);
    gtk_widget_show_all(GTK_WIDGET(item));
}

void Toolbar_Ajouter_Separateur(Toolbar *tb)
{
    if (!tb || !tb->Widget) return;
    GtkToolItem *sep = gtk_separator_tool_item_new();
    gtk_toolbar_insert(GTK_TOOLBAR(tb->Widget), sep, -1);
    gtk_widget_show(GTK_WIDGET(sep));
}

/* ============================================================
   Actions intégrées — toutes avec signature (gpointer)
   ============================================================ */

static void _on_nouveau(gpointer d)
{
    Toolbar *tb = (Toolbar *)d;
    if (!tb || !tb->TextView) return;
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(tb->TextView));
    gtk_text_buffer_set_text(buf, "", -1);
}

static void _on_ouvrir(gpointer d)
{
    Toolbar *tb = (Toolbar *)d;
    if (!tb) return;

    GtkWidget *dlg = gtk_file_chooser_dialog_new(
        "Ouvrir un fichier",
        tb->ParentWindow ? GTK_WINDOW(tb->ParentWindow) : NULL,
        GTK_FILE_CHOOSER_ACTION_OPEN,
        "Annuler", GTK_RESPONSE_CANCEL,
        "Ouvrir",  GTK_RESPONSE_ACCEPT,
        NULL);

    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        gchar *filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        gchar *contenu  = NULL;
        if (g_file_get_contents(filename, &contenu, NULL, NULL) && tb->TextView) {
            GtkTextBuffer *buf = gtk_text_view_get_buffer(
                                    GTK_TEXT_VIEW(tb->TextView));
            gtk_text_buffer_set_text(buf, contenu, -1);
            g_free(contenu);
        }
        g_free(filename);
    }
    gtk_widget_destroy(dlg);
}

static void _on_sauver(gpointer d)
{
    Toolbar *tb = (Toolbar *)d;
    if (!tb) return;

    GtkWidget *dlg = gtk_file_chooser_dialog_new(
        "Sauvegarder le fichier",
        tb->ParentWindow ? GTK_WINDOW(tb->ParentWindow) : NULL,
        GTK_FILE_CHOOSER_ACTION_SAVE,
        "Annuler",     GTK_RESPONSE_CANCEL,
        "Sauvegarder", GTK_RESPONSE_ACCEPT,
        NULL);

    gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(dlg), TRUE);
    gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(dlg), "document.txt");

    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        gchar *filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        if (tb->TextView) {
            GtkTextBuffer *buf = gtk_text_view_get_buffer(
                                    GTK_TEXT_VIEW(tb->TextView));
            GtkTextIter start, end;
            gtk_text_buffer_get_bounds(buf, &start, &end);
            gchar *texte = gtk_text_buffer_get_text(buf, &start, &end, FALSE);
            g_file_set_contents(filename, texte, -1, NULL);
            g_free(texte);
        }
        g_free(filename);
    }
    gtk_widget_destroy(dlg);
}

static void _on_begin_print(GtkPrintOperation *op, GtkPrintContext *ctx, gpointer d)
{
    (void)ctx;
    gtk_print_operation_set_n_pages(op, 1);
}

static void _on_draw_page(GtkPrintOperation *op, GtkPrintContext *ctx,
                            gint page, gpointer d)
{
    (void)op; (void)page;
    Toolbar *tb = (Toolbar *)d;
    cairo_t *cr = gtk_print_context_get_cairo_context(ctx);
    cairo_set_source_rgb(cr, 0, 0, 0);
    cairo_select_font_face(cr, "Sans",
        CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, 12);

    gchar *texte = g_strdup("");
    if (tb && tb->TextView) {
        GtkTextBuffer *buf = gtk_text_view_get_buffer(
                                GTK_TEXT_VIEW(tb->TextView));
        GtkTextIter start, end;
        gtk_text_buffer_get_bounds(buf, &start, &end);
        g_free(texte);
        texte = gtk_text_buffer_get_text(buf, &start, &end, FALSE);
    }

    gchar **lignes = g_strsplit(texte, "\n", -1);
    gdouble y = 50.0;
    for (gint i = 0; lignes[i] != NULL; i++) {
        cairo_move_to(cr, 50, y);
        cairo_show_text(cr, lignes[i]);
        y += 20.0;
    }
    g_strfreev(lignes);
    g_free(texte);
}

static void _on_imprimer(gpointer d)
{
    Toolbar *tb = (Toolbar *)d;
    GtkPrintOperation *op = gtk_print_operation_new();
    g_signal_connect(op, "begin-print", G_CALLBACK(_on_begin_print), tb);
    g_signal_connect(op, "draw-page",   G_CALLBACK(_on_draw_page),   tb);
    gtk_print_operation_run(op,
        GTK_PRINT_OPERATION_ACTION_PRINT_DIALOG,
        tb && tb->ParentWindow ? GTK_WINDOW(tb->ParentWindow) : NULL,
        NULL);
    g_object_unref(op);
}

static void _on_chercher(gpointer d)
{
    Toolbar *tb = (Toolbar *)d;

    GtkWidget *dlg = gtk_dialog_new_with_buttons(
        "Rechercher",
        tb && tb->ParentWindow ? GTK_WINDOW(tb->ParentWindow) : NULL,
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        "Fermer", GTK_RESPONSE_CLOSE,
        NULL);

    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
    GtkWidget *entry   = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry), "Mot a chercher...");
    gtk_box_pack_start(GTK_BOX(content), entry, FALSE, FALSE, 8);
    gtk_widget_show_all(dlg);
    gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
}

static void _on_quitter(gpointer d)
{
    (void)d;
    gtk_main_quit();
}

/* ============================================================
   Fonctions publiques boutons intégrés
   ============================================================ */
void Toolbar_Ajouter_Nouveau(Toolbar *tb)
{
    Toolbar_Ajouter_Bouton(tb, "btn_nouveau", "Nouveau",
        ICON_AJOUTER, _on_nouveau, tb, "Nouveau document");
}

void Toolbar_Ajouter_Ouvrir(Toolbar *tb)
{
    Toolbar_Ajouter_Bouton(tb, "btn_ouvrir", "Ouvrir",
        ICON_HOME, _on_ouvrir, tb, "Ouvrir un fichier");
}

void Toolbar_Ajouter_Sauver(Toolbar *tb)
{
    Toolbar_Ajouter_Bouton(tb, "btn_sauver", "Sauvegarder",
        ICON_SAUVER, _on_sauver, tb, "Sauvegarder le fichier");
}

void Toolbar_Ajouter_Imprimer(Toolbar *tb)
{
    Toolbar_Ajouter_Bouton(tb, "btn_imprimer", "Imprimer",
        ICON_IMPRIMER, _on_imprimer, tb, "Imprimer le document");
}

void Toolbar_Ajouter_Chercher(Toolbar *tb)
{
    Toolbar_Ajouter_Bouton(tb, "btn_chercher", "Rechercher",
        ICON_CHERCHER, _on_chercher, tb, "Rechercher dans le texte");
}

void Toolbar_Ajouter_Quitter(Toolbar *tb)
{
    Toolbar_Ajouter_Bouton(tb, "btn_quitter", "Quitter",
        ICON_QUITTER, _on_quitter, tb, "Quitter l'application");
}

/* ============================================================
   Configuration
   ============================================================ */
void Set_Toolbar_Style(Toolbar *tb, int style)
{
    if (!tb || !tb->Widget) return;
    tb->Style = style;
    GtkToolbarStyle s = GTK_TOOLBAR_BOTH_HORIZ;
    switch (style) {
        case TOOLBAR_ICONES_SEUL: s = GTK_TOOLBAR_ICONS;      break;
        case TOOLBAR_TEXTE_SEUL:  s = GTK_TOOLBAR_TEXT;       break;
        case TOOLBAR_ICONE_TEXTE: s = GTK_TOOLBAR_BOTH;       break;
        case TOOLBAR_ICONE_COTE:  s = GTK_TOOLBAR_BOTH_HORIZ; break;
    }
    gtk_toolbar_set_style(GTK_TOOLBAR(tb->Widget), s);
}

void Set_Toolbar_Orientation(Toolbar *tb, int orientation)
{
    if (!tb || !tb->Widget) return;
    tb->Orientation = orientation;
    gtk_orientable_set_orientation(GTK_ORIENTABLE(tb->Widget),
        orientation == TOOLBAR_VERT
            ? GTK_ORIENTATION_VERTICAL
            : GTK_ORIENTATION_HORIZONTAL);
}

void Set_Toolbar_BgColor(Toolbar *tb, const gchar *color)
{
    if (!tb) return;
    g_free(tb->ColorBg);
    tb->ColorBg = color ? g_strdup(color) : NULL;
    if (tb->Widget) _apply_css(tb);
}

void Set_Toolbar_Bouton_Actif(Toolbar *tb, const gchar *id, gboolean actif)
{
    if (!tb || !tb->Widget || !id) return;
    gint n = gtk_toolbar_get_n_items(GTK_TOOLBAR(tb->Widget));
    for (gint i = 0; i < n; i++) {
        GtkToolItem *item = gtk_toolbar_get_nth_item(GTK_TOOLBAR(tb->Widget), i);
        if (!item) continue;
        const gchar *nom = gtk_widget_get_name(GTK_WIDGET(item));
        if (nom && g_strcmp0(nom, id) == 0) {
            gtk_widget_set_sensitive(GTK_WIDGET(item), actif);
            return;
        }
    }
}

/* ============================================================
   Intégration
   ============================================================ */
void Toolbar_Attacher_Box(Toolbar *tb, GtkWidget *container)
{
    if (!tb || !tb->Widget || !container) return;
    gtk_box_pack_start(GTK_BOX(container), tb->Widget, FALSE, FALSE, 0);
    gtk_box_reorder_child(GTK_BOX(container), tb->Widget, 0);
}

GtkWidget* Get_Toolbar_Widget(Toolbar *tb)
{
    if (!tb) return NULL;
    return tb->Widget;
}

void Appliquer_Toolbar_Style(Toolbar *tb)
{
    if (!tb) return;
    _apply_css(tb);
    gtk_widget_queue_draw(tb->Widget);
}
/* ============================================================
   Helper interne — détecte la fenêtre active automatiquement
   ============================================================ */
static GtkWidget* _toolbar_fenetre_active(void)
{
    GList *liste = gtk_window_list_toplevels();
    GtkWidget *result = NULL;
    for (GList *it = liste; it; it = it->next) {
        GtkWidget *w = GTK_WIDGET(it->data);
        if (GTK_IS_WINDOW(w) && !GTK_IS_DIALOG(w) && gtk_widget_is_visible(w)) {
            result = w;
            break;
        }
    }
    g_list_free(liste);
    return result;
}

/* ============================================================
   Afficher_ToolBar_Action
   ============================================================
   Ajoute les boutons selon les booléens.
   La fenêtre parente est détectée automatiquement si elle
   n'a pas déjà été définie par Set_Toolbar_ParentWindow().
   Appeler Appliquer_Toolbar_Style() juste après.
   ============================================================ */
void Afficher_ToolBar_Action(Toolbar  *tb,
                              gboolean  fichier,
                              gboolean  imprimer,
                              gboolean  chercher,
                              gboolean  quitter)
{
    if (!tb) return;

    /* ── Détection automatique de la fenêtre parente ── */
    if (!tb->ParentWindow)
        tb->ParentWindow = _toolbar_fenetre_active();

    /* ── Groupe Fichier : Nouveau + Ouvrir + Sauvegarder ── */
    if (fichier) {
        Toolbar_Ajouter_Nouveau(tb);
        Toolbar_Ajouter_Ouvrir(tb);
        Toolbar_Ajouter_Sauver(tb);
        if (imprimer || chercher || quitter)
            Toolbar_Ajouter_Separateur(tb);
    }

    /* ── Imprimer ── */
    if (imprimer) {
        Toolbar_Ajouter_Imprimer(tb);
        if (chercher || quitter)
            Toolbar_Ajouter_Separateur(tb);
    }

    /* ── Chercher ── */
    if (chercher) {
        Toolbar_Ajouter_Chercher(tb);
        if (quitter)
            Toolbar_Ajouter_Separateur(tb);
    }

    /* ── Quitter (toujours en dernier) ── */
    if (quitter)
        Toolbar_Ajouter_Quitter(tb);
}
