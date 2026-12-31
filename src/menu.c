#include "menu.h"
#include <string.h>

static void _apply_css(BarreMenu *m)
{
    if (!m->Css) m->Css = gtk_css_provider_new();

    const gchar *fond         = m->CouleurFond        ? m->CouleurFond        : MENU_COULEUR_FOND;
    const gchar *texte        = m->CouleurTexte       ? m->CouleurTexte       : MENU_COULEUR_TEXTE;
    const gchar *survol       = m->CouleurFondSurvol  ? m->CouleurFondSurvol  : MENU_COULEUR_FOND_SURVOL;
    const gchar *texte_survol = m->CouleurTexteSurvol ? m->CouleurTexteSurvol : MENU_COULEUR_TEXTE_SURVOL;
    const gchar *actif        = m->CouleurActif       ? m->CouleurActif       : MENU_COULEUR_ACTIF;
    const gchar *texte_actif  = m->CouleurTexteActif  ? m->CouleurTexteActif  : MENU_COULEUR_TEXTE_ACTIF;

    gint taille = m->TailleBarre > 0 ? m->TailleBarre
                : (m->Orientation == MENU_HORIZONTAL
                       ? MENU_TAILLE_BARRE_HORIZ
                       : MENU_TAILLE_BARRE_VERTI);

    GString *css = g_string_new("");

    if (m->Orientation == MENU_HORIZONTAL) {
        g_string_append_printf(css,
            ".barre-menu {\n"
            "  background-color: %s;\n"
            "  min-height: %dpx;\n"
            "  padding: 0 8px;\n"
            "  border-bottom: 2px solid rgba(0,0,0,0.15);\n"
            "}\n", fond, taille);
    } else {
        g_string_append_printf(css,
            ".barre-menu {\n"
            "  background-color: %s;\n"
            "  min-width: %dpx;\n"
            "  padding: 8px 0;\n"
            "  border-right: 2px solid rgba(0,0,0,0.15);\n"
            "}\n", fond, taille);
    }

    g_string_append_printf(css,
        ".barre-menu > menuitem {\n"
        "  color: %s;\n"
        "  padding: %s;\n"
        "  border-radius: 4px;\n"
        "  margin: %s;\n"
        "}\n"
        ".barre-menu > menuitem:hover {\n"
        "  background-color: %s;\n"
        "  color: %s !important;\n"
        "}\n"
        ".barre-menu > menuitem.actif {\n"
        "  background-color: %s;\n"
        "  color: %s;\n"
        "  font-weight: bold;\n"
        "}\n",
        texte,
        m->Orientation == MENU_HORIZONTAL ? "0 14px" : "10px 16px",
        m->Orientation == MENU_HORIZONTAL ? "0 2px"  : "2px 6px",
        survol, texte_survol,
        actif,  texte_actif);

    if (m->StyleTexte) {
        g_string_append(css, ".barre-menu > menuitem label {\n");
        if (m->StyleTexte->Font)
            g_string_append_printf(css, "  font-family: %s;\n", m->StyleTexte->Font);
        if (m->StyleTexte->FontSize > 0)
            g_string_append_printf(css, "  font-size: %dpx;\n", m->StyleTexte->FontSize);
        if (m->StyleTexte->Bold)
            g_string_append(css, "  font-weight: bold;\n");
        g_string_append(css, "}\n");
    }

    gtk_css_provider_load_from_data(m->Css, css->str, -1, NULL);
    gtk_style_context_add_provider(
        gtk_widget_get_style_context(m->Widget),
        GTK_STYLE_PROVIDER(m->Css),
        GTK_STYLE_PROVIDER_PRIORITY_USER + 1);

    g_string_free(css, TRUE);
}

static void _appliquer_orientation(BarreMenu *m)
{
    if (m->Orientation == MENU_VERTICAL) {
        gtk_menu_bar_set_pack_direction(GTK_MENU_BAR(m->Widget), GTK_PACK_DIRECTION_TTB);
        gtk_menu_bar_set_child_pack_direction(GTK_MENU_BAR(m->Widget), GTK_PACK_DIRECTION_LTR);
    } else {
        gtk_menu_bar_set_pack_direction(GTK_MENU_BAR(m->Widget), GTK_PACK_DIRECTION_LTR);
        gtk_menu_bar_set_child_pack_direction(GTK_MENU_BAR(m->Widget), GTK_PACK_DIRECTION_LTR);
    }
}

Menu* Creer_Menu(const gchar *id)
{
    if (!id) return NULL;

    BarreMenu *m          = g_malloc0(sizeof(BarreMenu));
    m->Widget             = gtk_menu_bar_new();
    m->Css                = gtk_css_provider_new();
    m->Id                 = g_strdup(id);
    m->SousMenus          = NULL;
    m->NbSousMenus        = 0;
    m->Orientation        = MENU_HORIZONTAL;
    m->Position           = MENU_EN_HAUT;
    m->TailleBarre        = 0;
    m->IdActif            = NULL;
    m->CouleurFond        = g_strdup(MENU_COULEUR_FOND);
    m->CouleurTexte       = g_strdup(MENU_COULEUR_TEXTE);
    m->CouleurFondSurvol  = g_strdup(MENU_COULEUR_FOND_SURVOL);
    m->CouleurTexteSurvol = g_strdup(MENU_COULEUR_TEXTE_SURVOL);
    m->CouleurActif       = g_strdup(MENU_COULEUR_ACTIF);
    m->CouleurTexteActif  = g_strdup(MENU_COULEUR_TEXTE_ACTIF);
    m->StyleTexte         = NULL;
    m->lay                = Creer_Layout();

    gtk_style_context_add_class(gtk_widget_get_style_context(m->Widget), "barre-menu");
    _appliquer_orientation(m);
    _apply_css(m);

    return (Menu *)m;
}

/* CORRECTION :
 *   1. 'z' parasite supprim� apr�s "if (!entree) return;"
 *   2. Get_SousMenu_Entree d�sormais d�clar�e dans sousmenu.h
 */
void Ajouter_SousMenu_Menu(Menu *m, SousMenu *sm)
{
    if (!m || !sm) return;

    m->SousMenus = g_list_append(m->SousMenus, sm);
    m->NbSousMenus++;

    GtkWidget *entree = Get_SousMenu_Entree(sm);
    if (!entree) return;

    if (m->IdActif && g_strcmp0(sm->Id, m->IdActif) == 0)
        gtk_style_context_add_class(gtk_widget_get_style_context(entree), "actif");

    gtk_menu_shell_append(GTK_MENU_SHELL(m->Widget), entree);
    gtk_widget_show(entree);
}

void Construire_Menu(Menu *m)
{
    if (!m) return;
    _appliquer_orientation((BarreMenu *)m);
    _apply_css((BarreMenu *)m);
    if (m->lay) Appliquer_Layout(m->lay, m->Widget);
    gtk_widget_show_all(m->Widget);
}

void Detruire_Menu(Menu *m)
{
    if (!m) return;
    g_free(m->Id);
    g_free(m->IdActif);
    g_free(m->CouleurFond);
    g_free(m->CouleurTexte);
    g_free(m->CouleurFondSurvol);
    g_free(m->CouleurTexteSurvol);
    g_free(m->CouleurActif);
    g_free(m->CouleurTexteActif);
    if (m->StyleTexte) Detruire_TextStyle(m->StyleTexte);
    if (m->Css)        g_object_unref(m->Css);
    if (m->lay)        Detruire_Layout(m->lay);
    for (GList *l = m->SousMenus; l; l = l->next)
        Detruire_SousMenu((SousMenu *)l->data);
    g_list_free(m->SousMenus);
    g_free(m);
}

void Set_Menu_Orientation(Menu *m, MenuOrientation orientation)
{
    if (!m) return;
    m->Orientation = orientation;
    if (m->Widget) {
        _appliquer_orientation((BarreMenu *)m);
        _apply_css((BarreMenu *)m);
    }
}

void Set_Menu_Position(Menu *m, MenuPosition position)
{
    if (m) m->Position = position;
}

void Set_Menu_TailleBarre(Menu *m, gint taille)
{
    if (!m || taille <= 0) return;
    m->TailleBarre = taille;
    if (m->Widget) _apply_css((BarreMenu *)m);
}

void Set_Menu_Actif(Menu *m, const gchar *id)
{
    if (!m) return;
    g_free(m->IdActif);
    m->IdActif = id ? g_strdup(id) : NULL;
}

const gchar* Get_Menu_Actif(Menu *m)
{
    return m ? m->IdActif : NULL;
}

/* CORRECTION : mise sur lignes s�par�es pour �viter le warning
   "this 'if' clause does not guard..." sur les quatre setters. */
void Set_Menu_CouleurFond(Menu *m, const gchar *c)
{
    if (!m || !c) return;
    g_free(m->CouleurFond);
    m->CouleurFond = g_strdup(c);
    if (m->Widget) _apply_css((BarreMenu *)m);
}

void Set_Menu_CouleurTexte(Menu *m, const gchar *c)
{
    if (!m || !c) return;
    g_free(m->CouleurTexte);
    m->CouleurTexte = g_strdup(c);
    if (m->Widget) _apply_css((BarreMenu *)m);
}

void Set_Menu_CouleurSurvol(Menu *m, const gchar *c)
{
    if (!m || !c) return;
    g_free(m->CouleurFondSurvol);
    m->CouleurFondSurvol = g_strdup(c);
    if (m->Widget) _apply_css((BarreMenu *)m);
}

void Set_Menu_CouleurActif(Menu *m, const gchar *c)
{
    if (!m || !c) return;
    g_free(m->CouleurActif);
    m->CouleurActif = g_strdup(c);
    if (m->Widget) _apply_css((BarreMenu *)m);
}

void Set_Menu_StyleTexte(Menu *m, TextStyle *style)
{
    if (!m || !style) return;
    if (m->StyleTexte) Detruire_TextStyle(m->StyleTexte);
    m->StyleTexte = style;
    if (m->Widget) _apply_css((BarreMenu *)m);
}

void Attacher_Menu_Box(Menu *m, GtkWidget *box)
{
    if (!m || !box || !GTK_IS_BOX(box)) return;
    gtk_box_pack_start(GTK_BOX(box), m->Widget, FALSE, FALSE, 0);
    gtk_widget_show(m->Widget);
}

GtkWidget* Get_Menu_Widget(Menu *m)
{
    return m ? m->Widget : NULL;
}
