/* ============================================================
   dropbutton.c — Bouton déroulant (label + flèche + items)
   ============================================================ */

#include "dropbutton.h"
#include <string.h>

/* ── Structure interne callback ── */
typedef struct {
    DropButtonCallback fn;
    gpointer           data;
} _DBCallbackData;

static void _on_changed(GtkComboBox *combo, gpointer user_data)
{
    _DBCallbackData *cbd = (_DBCallbackData *)user_data;
    if (!cbd || !cbd->fn) return;
    gchar *val = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(combo));
    if (val) {
        cbd->fn(val, cbd->data);
        g_free(val);
    }
}

/* ── Creer_DropButton ── */
DropButton* Creer_DropButton(const gchar *id, const gchar *label)
{
    DropButton *db = g_malloc0(sizeof(DropButton));
    if (!db) return NULL;

    db->Id          = g_strdup(id);
    db->Label       = g_strdup(label ? label : "Faire un choix");
    db->BgColor     = g_strdup(DROPBUTTON_BG_DEFAULT);
    db->FgColor     = g_strdup(DROPBUTTON_FG_DEFAULT);
    db->BorderColor = g_strdup(DROPBUTTON_BORDER_DEFAULT);
    db->Largeur     = DROPBUTTON_WIDTH_DEFAULT;
    db->Hauteur     = DROPBUTTON_HEIGHT_DEFAULT;

    /* GtkComboBoxText */
    db->Combo = gtk_combo_box_text_new();
    db->Widget = db->Combo;

    /* Ajouter le label par défaut comme premier item */
    gtk_combo_box_text_prepend(GTK_COMBO_BOX_TEXT(db->Combo),
                               "default", db->Label);
    gtk_combo_box_set_active(GTK_COMBO_BOX(db->Combo), 0);

    gtk_widget_set_size_request(db->Widget, db->Largeur, db->Hauteur);
    gtk_widget_set_hexpand(db->Widget, FALSE);
    gtk_widget_set_halign(db->Widget, GTK_ALIGN_START);
    gtk_widget_show_all(db->Widget);
    return db;
}

/* ── Setters ── */
void Set_DropButton_BgColor(DropButton *db, const gchar *color)
{ if (db) { g_free(db->BgColor); db->BgColor = g_strdup(color); } }

void Set_DropButton_FgColor(DropButton *db, const gchar *color)
{ if (db) { g_free(db->FgColor); db->FgColor = g_strdup(color); } }

void Set_DropButton_BorderColor(DropButton *db, const gchar *color)
{ if (db) { g_free(db->BorderColor); db->BorderColor = g_strdup(color); } }

void Set_DropButton_Size(DropButton *db, gint largeur, gint hauteur)
{
    if (!db) return;
    db->Largeur = largeur;
    db->Hauteur = hauteur;
    gtk_widget_set_size_request(db->Widget, largeur, hauteur);
    gtk_widget_set_hexpand(db->Widget, FALSE);
    gtk_widget_set_halign(db->Widget, GTK_ALIGN_START);
}

/* ── Items ── */
void DropButton_Ajouter_Item(DropButton *db, const gchar *item)
{
    if (!db || !item) return;
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(db->Combo), item);
}

void DropButton_Vider(DropButton *db)
{
    if (!db) return;
    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(db->Combo));
    /* Remettre le label par défaut */
    gtk_combo_box_text_prepend(GTK_COMBO_BOX_TEXT(db->Combo),
                               "default", db->Label);
    gtk_combo_box_set_active(GTK_COMBO_BOX(db->Combo), 0);
}

void DropButton_Supprimer_Item(DropButton *db, gint index)
{
    if (!db) return;
    gtk_combo_box_text_remove(GTK_COMBO_BOX_TEXT(db->Combo), index);
}

/* ── Getters ── */
gchar* Get_DropButton_Valeur(DropButton *db)
{
    if (!db) return g_strdup("");
    gchar *val = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(db->Combo));
    return val ? val : g_strdup("");
}

gint Get_DropButton_Index(DropButton *db)
{
    return db ? gtk_combo_box_get_active(GTK_COMBO_BOX(db->Combo)) : -1;
}

void Set_DropButton_Index(DropButton *db, gint index)
{
    if (db) gtk_combo_box_set_active(GTK_COMBO_BOX(db->Combo), index);
}

/* ── Callback ── */
void Set_DropButton_OnChange(DropButton *db, DropButtonCallback callback, gpointer data)
{
    if (!db || !callback) return;
    _DBCallbackData *cbd = g_malloc0(sizeof(_DBCallbackData));
    cbd->fn   = callback;
    cbd->data = data;
    g_signal_connect(db->Combo, "changed", G_CALLBACK(_on_changed), cbd);
}

/* ── Appliquer_DropButton_Style ── */
void Appliquer_DropButton_Style(DropButton *db)
{
    if (!db) return;

    GtkCssProvider *css = gtk_css_provider_new();
    gchar *rule = g_strdup_printf(
        "combobox { background-color: %s; color: %s; border: 1px solid %s;"
        " border-radius: 4px; }",
        db->BgColor, db->FgColor, db->BorderColor);

    gtk_css_provider_load_from_data(css, rule, -1, NULL);
    gtk_style_context_add_provider(
        gtk_widget_get_style_context(db->Widget),
        GTK_STYLE_PROVIDER(css),
        GTK_STYLE_PROVIDER_PRIORITY_USER);

    g_free(rule);
    g_object_unref(css);
}
