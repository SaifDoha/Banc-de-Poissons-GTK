#include "table.h"
#include <stdlib.h>
#include <string.h>

/* ── Structure interne colonne ──────────────────────────────── */
typedef struct {
    gchar  *titre;
    ColType type;
} ColumnData;

/* ============================================================
   CSS interne
   ============================================================ */
static void _apply_css(Table *t)
{
    t->Css = gtk_css_provider_new();

    const gchar *css =
        ".ma-barre {"
        "  background-color: #f1f3f4;"
        "  padding: 10px;"
        "  border: 1px solid #d0d0d0;"
        "  border-bottom: none;"
        "  border-radius: 6px 6px 0 0;"
        "}"
        "button { margin-right: 5px; border-radius: 4px; }"
        "treeview {"
        "  border: 1px solid #d0d0d0;"
        "  border-radius: 0 0 6px 6px;"
        "}"
        "treeview row { border-bottom: 1px solid #e0e0e0; }"
        "treeview column { border-right: 1px solid #e0e0e0; }"
        "treeview column:last-child { border-right: none; }"
        "treeview header button {"
        "  background: #e8eaed;"
        "  border: 1px solid #d0d0d0;"
        "  border-top: none;"
        "  font-weight: bold;"
        "  padding: 5px;"
        "}";

    gtk_css_provider_load_from_data(t->Css, css, -1, NULL);

    gtk_style_context_add_provider(
        gtk_widget_get_style_context(t->BarreActions),
        GTK_STYLE_PROVIDER(t->Css),
        GTK_STYLE_PROVIDER_PRIORITY_USER);
    gtk_style_context_add_class(
        gtk_widget_get_style_context(t->BarreActions), "ma-barre");

    gtk_style_context_add_provider(
        gtk_widget_get_style_context(t->VueTableau),
        GTK_STYLE_PROVIDER(t->Css),
        GTK_STYLE_PROVIDER_PRIORITY_USER);
}

/* ============================================================
   Helper : dialog de saisie
   ============================================================ */
static GtkWidget* _creer_dialog_saisie(Table *t, const gchar *titre,
                                        GtkTreeModel *model, GtkTreeIter *iter,
                                        GtkWidget ***out_entries)
{
    GtkWidget *dialog = gtk_dialog_new_with_buttons(
        titre, NULL, GTK_DIALOG_MODAL,
        "Valider", GTK_RESPONSE_OK,
        "Annuler", GTK_RESPONSE_CANCEL,
        NULL);

    gtk_window_set_position    (GTK_WINDOW(dialog), GTK_WIN_POS_CENTER);
    gtk_window_set_default_size(GTK_WINDOW(dialog), 360, -1);

    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    GtkWidget *grid    = gtk_grid_new();
    gtk_grid_set_row_spacing   (GTK_GRID(grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 12);
    gtk_container_set_border_width(GTK_CONTAINER(grid), 16);
    gtk_box_pack_start(GTK_BOX(content), grid, TRUE, TRUE, 0);

    GtkWidget **entries = g_new(GtkWidget*, t->NbColonnes);
    GList *l = t->Colonnes;

    for (gint i = 0; i < t->NbColonnes; i++) {
        ColumnData *d = (ColumnData *)l->data;

        GtkWidget *lbl = gtk_label_new(d->titre);
        gtk_widget_set_halign(lbl, GTK_ALIGN_END);
        gtk_grid_attach(GTK_GRID(grid), lbl, 0, i, 1, 1);

        entries[i] = gtk_entry_new();
        gtk_entry_set_width_chars(GTK_ENTRY(entries[i]), 28);
        gtk_widget_set_hexpand(entries[i], TRUE);

        if (model && iter) {
            gchar *val = NULL;
            gtk_tree_model_get(model, iter, i, &val, -1);
            gtk_entry_set_text(GTK_ENTRY(entries[i]), val ? val : "");
            g_free(val);
        }

        gtk_grid_attach(GTK_GRID(grid), entries[i], 1, i, 1, 1);
        l = l->next;
    }

    *out_entries = entries;
    gtk_widget_show_all(dialog);
    return dialog;
}

/* ── Callback boutons barre ─────────────────────────────────── */
static void _on_btn_clicked(GtkWidget *w, gpointer data)
{
    Table *t = (Table *)data;
    if      (w == t->BtnAjouter)  Action_Ajouter(t);
    else if (w == t->BtnModifier) Action_Modifier(t);
    else if (w == t->BtnSupprimer)Action_Supprimer(t);
    else if (w == t->BtnVider)    Action_Vider(t);
}

/* ============================================================
   Création / Destruction
   ============================================================ */
Table* Creer_Table(const gchar *id)
{
    Table *t      = g_malloc0(sizeof(Table));
    t->Id         = g_strdup(id);
    t->NbColonnes = 0;

    /* Widgets principaux */
    t->Widget       = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    t->BarreActions = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    t->VueTableau   = gtk_tree_view_new();
    t->ScrollWindow = gtk_scrolled_window_new(NULL, NULL);

    /* Scroll config */
    gtk_scrolled_window_set_policy(
        GTK_SCROLLED_WINDOW(t->ScrollWindow),
        GTK_POLICY_AUTOMATIC,
        GTK_POLICY_AUTOMATIC);

    /* =========================
       CONTENEUR GLOBAL (clé)
       ========================= */
    GtkWidget *container = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);

    /* Taille fixe du bloc */
    gtk_widget_set_size_request(container, 500, 300);

    /* Le container NE S'ÉTIRE PAS */
    gtk_widget_set_hexpand(container, FALSE);
    gtk_widget_set_vexpand(container, FALSE);

    gtk_widget_set_halign(container, GTK_ALIGN_START);
    gtk_widget_set_valign(container, GTK_ALIGN_START);

    /* =========================
       BARRE + TABLE
       ========================= */

    /* Barre prend toute la largeur */
    gtk_widget_set_hexpand(t->BarreActions, TRUE);

    /* Table prend toute la largeur */
    gtk_widget_set_hexpand(t->ScrollWindow, TRUE);
    gtk_widget_set_vexpand(t->ScrollWindow, TRUE);

    /* Ajouter table dans scroll */
    gtk_container_add(GTK_CONTAINER(t->ScrollWindow), t->VueTableau);

    /* Ajouter dans container */
    gtk_box_pack_start(GTK_BOX(container), t->BarreActions, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(container), t->ScrollWindow, TRUE, TRUE, 0);

    /* Ajouter container dans widget principal */
    gtk_box_pack_start(GTK_BOX(t->Widget), container, FALSE, FALSE, 0);

    return t;
}
void Construire_Table(Table *t)
{
    if (!t) return;

    gtk_tree_view_set_grid_lines    (GTK_TREE_VIEW(t->VueTableau),
                                     GTK_TREE_VIEW_GRID_LINES_BOTH);
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(t->VueTableau), TRUE);

    _apply_css(t);

    /* Modèle */
    GType *types = g_new0(GType, t->NbColonnes);
    for (gint i = 0; i < t->NbColonnes; i++) types[i] = G_TYPE_STRING;
    t->Modele = gtk_list_store_newv(t->NbColonnes, types);
    gtk_tree_view_set_model(GTK_TREE_VIEW(t->VueTableau),
                            GTK_TREE_MODEL(t->Modele));
    g_free(types);

    /* Colonnes */
    GList *l = t->Colonnes;
    for (gint i = 0; i < t->NbColonnes; i++) {
        ColumnData        *d = (ColumnData *)l->data;
        GtkCellRenderer   *r = gtk_cell_renderer_text_new();
        g_object_set(r, "xpad", 10, NULL);
        GtkTreeViewColumn *c = gtk_tree_view_column_new_with_attributes(
                                   d->titre, r, "text", i, NULL);
        gtk_tree_view_column_set_resizable(c, TRUE);
        gtk_tree_view_append_column(GTK_TREE_VIEW(t->VueTableau), c);
        l = l->next;
    }

    gtk_widget_show_all(t->Widget);
}

void Detruire_Table(Table *t)
{
    if (!t) return;
    g_free(t->Id);
    g_free(t->CouleurEntete);
    g_free(t->CouleurZebra);
    if (t->StyleEntete)  Detruire_TextStyle(t->StyleEntete);
    if (t->StyleCellule) Detruire_TextStyle(t->StyleCellule);
    if (t->Css)          g_object_unref(t->Css);
    if (t->Modele)       g_object_unref(t->Modele);
    for (GList *l = t->Colonnes; l; l = l->next) {
        ColumnData *d = (ColumnData *)l->data;
        g_free(d->titre);
        g_free(d);
    }
    g_list_free(t->Colonnes);
    g_free(t);
}

/* ============================================================
   Colonnes
   ============================================================ */
gint Ajouter_Colonne(Table *t, const gchar *titre, ColType type)
{
    if (!t || !titre) return -1;
    ColumnData *cd = g_new0(ColumnData, 1);
    cd->titre      = g_strdup(titre);
    cd->type       = type;
    t->Colonnes    = g_list_append(t->Colonnes, cd);
    return t->NbColonnes++;
}

/* ============================================================
   Barre d'actions
   ============================================================ */
void Afficher_Barre_Actions(Table *t,
                              gboolean ajouter,
                              gboolean modifier,
                              gboolean supprimer,
                              gboolean vider)
{
    if (!t) return;
    t->BarreVisible = TRUE;

    if (ajouter) {
        t->BtnAjouter = gtk_button_new_with_label("+ Ajouter");
        g_signal_connect(t->BtnAjouter,  "clicked",
                         G_CALLBACK(_on_btn_clicked), t);
        gtk_box_pack_start(GTK_BOX(t->BarreActions),
                           t->BtnAjouter, FALSE, FALSE, 2);
    }
    if (modifier) {
        t->BtnModifier = gtk_button_new_with_label("✏ Modifier");
        g_signal_connect(t->BtnModifier, "clicked",
                         G_CALLBACK(_on_btn_clicked), t);
        gtk_box_pack_start(GTK_BOX(t->BarreActions),
                           t->BtnModifier, FALSE, FALSE, 2);
    }
    if (supprimer) {
        t->BtnSupprimer = gtk_button_new_with_label("🗑 Supprimer");
        g_signal_connect(t->BtnSupprimer,"clicked",
                         G_CALLBACK(_on_btn_clicked), t);
        gtk_box_pack_start(GTK_BOX(t->BarreActions),
                           t->BtnSupprimer, FALSE, FALSE, 2);
    }
    if (vider) {
        t->BtnVider = gtk_button_new_with_label("🗙 Vider");
        g_signal_connect(t->BtnVider,    "clicked",
                         G_CALLBACK(_on_btn_clicked), t);
        gtk_box_pack_start(GTK_BOX(t->BarreActions),
                           t->BtnVider, FALSE, FALSE, 2);
    }
}

/* ============================================================
   Lignes
   ============================================================ */
gint Ajouter_Ligne(Table *t, const TableRow *ligne)
{
    if (!t || !t->Modele || !ligne) return -1;
    GtkTreeIter iter;
    gtk_list_store_append(t->Modele, &iter);
    for (gint i = 0; i < t->NbColonnes; i++)
        gtk_list_store_set(t->Modele, &iter, i,
                           ligne->cellules[i] ? ligne->cellules[i] : "", -1);
    return gtk_tree_model_iter_n_children(
               GTK_TREE_MODEL(t->Modele), NULL) - 1;
}

void Supprimer_Ligne(Table *t, gint index)
{
    if (!t || !t->Modele) return;
    GtkTreeIter iter;
    gchar *path = g_strdup_printf("%d", index);
    if (gtk_tree_model_get_iter_from_string(
            GTK_TREE_MODEL(t->Modele), &iter, path))
        gtk_list_store_remove(t->Modele, &iter);
    g_free(path);
}

void Vider_Table(Table *t)
{
    if (!t || !t->Modele) return;
    gtk_list_store_clear(t->Modele);
}

/* ============================================================
   Actions CRUD
   ============================================================ */
void Action_Ajouter(Table *t)
{
    GtkWidget **entries = NULL;
    GtkWidget  *dialog  = _creer_dialog_saisie(t, "Ajouter",
                                                NULL, NULL, &entries);
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_OK) {
        GtkTreeIter iter;
        gtk_list_store_append(t->Modele, &iter);
        for (gint i = 0; i < t->NbColonnes; i++)
            gtk_list_store_set(t->Modele, &iter, i,
                               gtk_entry_get_text(GTK_ENTRY(entries[i])), -1);
    }
    g_free(entries);
    gtk_widget_destroy(dialog);
}

void Action_Modifier(Table *t)
{
    GtkTreeSelection *sel   = gtk_tree_view_get_selection(
                                  GTK_TREE_VIEW(t->VueTableau));
    GtkTreeIter       iter;
    GtkTreeModel     *model;
    if (!gtk_tree_selection_get_selected(sel, &model, &iter)) return;

    GtkWidget **entries = NULL;
    GtkWidget  *dialog  = _creer_dialog_saisie(t, "Modifier",
                                                model, &iter, &entries);
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_OK) {
        for (gint i = 0; i < t->NbColonnes; i++)
            gtk_list_store_set(GTK_LIST_STORE(model), &iter, i,
                               gtk_entry_get_text(GTK_ENTRY(entries[i])), -1);
    }
    g_free(entries);
    gtk_widget_destroy(dialog);
}

void Action_Supprimer(Table *t)
{
    GtkTreeSelection *sel   = gtk_tree_view_get_selection(
                                  GTK_TREE_VIEW(t->VueTableau));
    GtkTreeIter   iter;
    GtkTreeModel *model;
    if (gtk_tree_selection_get_selected(sel, &model, &iter))
        gtk_list_store_remove(GTK_LIST_STORE(model), &iter);
}

void Action_Vider(Table *t)
{
    if (!t || !t->Modele) return;

    GtkWidget *dlg = gtk_message_dialog_new(
        NULL, GTK_DIALOG_MODAL,
        GTK_MESSAGE_QUESTION, GTK_BUTTONS_YES_NO,
        "Vider toutes les lignes ?");
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_YES)
        gtk_list_store_clear(t->Modele);
    gtk_widget_destroy(dlg);
}

/* ============================================================
   Taille
   ============================================================ */
void Set_Table_Taille(Table *t, gint largeur, gint hauteur)
{
    if (!t) return;

    t->Largeur = largeur;
    t->Hauteur = hauteur;

    /* IMPORTANT : appliquer sur le PARENT (container) */
    GtkWidget *container = gtk_widget_get_parent(t->ScrollWindow);

    if (container)
        gtk_widget_set_size_request(container, largeur, hauteur);
}
/* ============================================================
   Accesseurs
   ============================================================ */
GtkWidget* Get_Table_Widget(Table *t)
{
    return t ? t->Widget : NULL;
}

gint Get_Table_Ligne_Selectionnee(Table *t)
{
    if (!t || !t->VueTableau) return -1;
    GtkTreeSelection *sel   = gtk_tree_view_get_selection(
                                  GTK_TREE_VIEW(t->VueTableau));
    GtkTreeIter   iter;
    GtkTreeModel *model;
    if (!gtk_tree_selection_get_selected(sel, &model, &iter)) return -1;
    gchar *path = gtk_tree_model_get_string_from_iter(model, &iter);
    gint   idx  = atoi(path);
    g_free(path);
    return idx;
}
