#include "label.h"

/* ============================================================
   Création / Destruction
   ============================================================ */

MonLabel* Creer_Label(const gchar *texte)
{
    MonLabel *l = g_malloc0(sizeof(MonLabel));
    if (!l) return NULL;

    l->texte  = g_strdup(texte ? texte : "");
    l->Widget = gtk_label_new(l->texte);
    l->Css    = gtk_css_provider_new();

    l->Id         = NULL;
    l->style      = Init_TextStyle_Default();
    l->lay        = Creer_Layout();
    l->Selectable = FALSE;
    l->Wrap       = FALSE;
    l->Justify    = GTK_JUSTIFY_LEFT;

    if (!l->Widget || !l->style || !l->lay) {
        Detruire_Label(l);
        return NULL;
    }

    return l;
}

void Detruire_Label(MonLabel *l)
{
    if (!l) return;
    /* Widget détruit par le parent GTK */
    if (l->Id)    g_free(l->Id);
    if (l->texte) g_free(l->texte);
    if (l->style) Detruire_TextStyle(l->style);
    if (l->lay)   Detruire_Layout(l->lay);
    if (l->Css)   g_object_unref(l->Css);
    g_free(l);
}

/* ============================================================
   Contenu
   ============================================================ */

void Set_Label_Texte(MonLabel *l, const gchar *texte)
{
    if (!l || !texte) return;
    g_free(l->texte);
    l->texte = g_strdup(texte);
    gtk_label_set_text(GTK_LABEL(l->Widget), l->texte);
}

/* ============================================================
   Comportement
   ============================================================ */

void Set_Label_Selectable(MonLabel *l, gboolean active)
{
    if (!l || !l->Widget) return;
    l->Selectable = active;
    gtk_label_set_selectable(GTK_LABEL(l->Widget), active);
}

void Set_Label_Wrap(MonLabel *l, gboolean active)
{
    if (!l || !l->Widget) return;
    l->Wrap = active;
    gtk_label_set_line_wrap(GTK_LABEL(l->Widget), active);
}

void Set_Label_Justification(MonLabel *l, GtkJustification justify)
{
    if (!l || !l->Widget) return;
    l->Justify = justify;
    gtk_label_set_justify(GTK_LABEL(l->Widget), justify);
}

/* ============================================================
   Application style
   ============================================================ */

void Appliquer_Label_Style(MonLabel *l)
{
    if (!l || !l->Widget) return;
    Appliquer_TextStyle(l->style, l->Widget);
    Appliquer_Layout   (l->lay,   l->Widget);
}

/* ============================================================
   Utilitaires
   ============================================================ */

GtkWidget* Get_Label_Widget(MonLabel *l)
{
    if (!l) return NULL;
    return l->Widget;
}