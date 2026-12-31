#include "calendar.h"

#include <string.h>
#include <stdio.h>
#include <stdlib.h>

/* ============================================================
   Déclarations anticipées
   ============================================================ */

static void _on_combo_mois(GtkComboBox *cb, Calendar *c);
static void _on_spin_annee(GtkSpinButton *sb, Calendar *c);

/* ============================================================
   Jours fériés marocains
   ============================================================ */

static const char *_get_ferie(int j, int m)
{
    if (m == 1  && j == 1 ) return "Jour de l'An";
    if (m == 5  && j == 1 ) return "Fête du Travail";
    if (m == 7  && j == 30) return "Fête du Trône";
    if (m == 11 && j == 6 ) return "Marche Verte";
    if (m == 11 && j == 18) return "Fête de l'Indép.";

    return NULL;
}

/* ============================================================
   Calculs calendaires
   ============================================================ */

static int _bissextile(int a)
{
    return (a % 4 == 0 && a % 100 != 0) || (a % 400 == 0);
}

static int _jours_du_mois(int m, int a)
{
    int d[] = {31,28,31,30,31,30,31,31,30,31,30,31};

    return (m == 2 && _bissextile(a)) ? 29 : d[m - 1];
}

static int _premier_jour(int m, int a)
{
    static const int t[] = {0,3,2,5,0,3,5,1,4,6,2,4};

    if (m < 3)
        a--;

    return (a + a/4 - a/100 + a/400 + t[m-1] + 1) % 7;
}

/* ============================================================
   Style boutons
   ============================================================ */

static void _styler_bouton(
    GtkWidget *btn,
    GtkCssProvider **slot,
    int is_today,
    int is_sel,
    int is_we
)
{
    GtkStyleContext *ctx = gtk_widget_get_style_context(btn);

    if (*slot) {
        gtk_style_context_remove_provider(
            ctx,
            GTK_STYLE_PROVIDER(*slot)
        );

        g_object_unref(*slot);

        *slot = NULL;
    }

    const char *css = NULL;

    if (is_sel)
    {
        css =
            "button {"
            "background: none;"
            "color: black;"
            "font-weight: bold;"
            "}";
    }
    else if (is_today)
    {
        css =
            "button {"
            "border: 2px solid #FF6B6B;"
            "font-weight: bold;"
            "}";
    }
    else if (is_we)
    {
        css =
            "button {"
            "color: #888888;"
            "}";
    }

    if (css)
    {
        *slot = gtk_css_provider_new();

        gtk_css_provider_load_from_data(
            *slot,
            css,
            -1,
            NULL
        );

        gtk_style_context_add_provider(
            ctx,
            GTK_STYLE_PROVIDER(*slot),
            GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
        );
    }
}

/* ============================================================
   Set Size
   ============================================================ */
void Calendar_Set_Size(Calendar *c, int largeur, int hauteur)
{
    if (!c)
        return;

    /* ───────── Fenêtre popup ───────── */

    if (c->Window)
    {
        gtk_window_resize(
            GTK_WINDOW(c->Window),
            largeur,
            hauteur
        );

        /* Empêche la fenêtre de s'étirer au-delà de la taille demandée */
        gtk_window_set_resizable(GTK_WINDOW(c->Window), FALSE);
    }

    /* ───────── Widget principal ───────── */

    if (c->Widget)
    {
        gtk_widget_set_size_request(c->Widget, largeur, hauteur);

        gtk_widget_set_halign(c->Widget, GTK_ALIGN_START);
        gtk_widget_set_valign(c->Widget, GTK_ALIGN_START);
        gtk_widget_set_hexpand(c->Widget, FALSE);
        gtk_widget_set_vexpand(c->Widget, FALSE);
    }

    /* ───────── Frame ───────── */

    if (c->Frame)
    {
        gtk_widget_set_size_request(c->Frame, largeur, hauteur);

        /* Bloque l'expansion du frame dans son parent */
        gtk_widget_set_halign(c->Frame, GTK_ALIGN_START);
        gtk_widget_set_valign(c->Frame, GTK_ALIGN_START);
        gtk_widget_set_hexpand(c->Frame, FALSE);
        gtk_widget_set_vexpand(c->Frame, FALSE);
    }

    /* ───────── Calcul tailles internes ───────── */

    int marge_x = 20;
    int marge_y = 120;

    int grille_w = largeur - marge_x;
    int grille_h = hauteur - marge_y;

    if (grille_w < 50)
        grille_w = 50;

    if (grille_h < 50)
        grille_h = 50;

    /* ───────── Grille ───────── */

    if (c->Grille)
    {
        gtk_widget_set_size_request(
            c->Grille,
            grille_w,
            grille_h
        );
    }

    /* ───────── Cases jours ───────── */

    int case_w = grille_w / 7;
    int case_h = grille_h / 7;

    for (int i = 0; i < 42; i++)
    {
        if (c->BoutonJours[i])
        {
            gtk_widget_set_size_request(
                c->BoutonJours[i],
                case_w,
                case_h
            );
        }
    }
}

/* ============================================================
   Navigation callbacks
   ============================================================ */

static void _on_precedent(GtkButton *b, Calendar *c)
{
    (void)b;
    Calendar_Mois_Precedent(c);
}

static void _on_suivant(GtkButton *b, Calendar *c)
{
    (void)b;
    Calendar_Mois_Suivant(c);
}

static void _on_combo_mois(GtkComboBox *cb, Calendar *c)
{
    int a = gtk_spin_button_get_value_as_int(
        GTK_SPIN_BUTTON(c->SpinAnnee)
    );

    Afficher_Calendar(
        c,
        gtk_combo_box_get_active(cb) + 1,
        a
    );
}

static void _on_spin_annee(GtkSpinButton *sb, Calendar *c)
{
    int m = gtk_combo_box_get_active(
        GTK_COMBO_BOX(c->ComboMois)
    ) + 1;

    Afficher_Calendar(
        c,
        m,
        gtk_spin_button_get_value_as_int(sb)
    );
}

/* ============================================================
   Jour cliqué
   ============================================================ */

static void _on_jour_clique(GtkButton *b, Calendar *c)
{
    GtkWidget *label = gtk_bin_get_child(GTK_BIN(b));

    if (!label)
        return;

    const char *texte =
        gtk_label_get_text(GTK_LABEL(label));

    if (!texte || !*texte)
        return;

    c->SelD = atoi(texte);
    c->SelM = c->Mois;
    c->SelY = c->Annee;

    char msg[256];

    snprintf(
        msg,
        sizeof(msg),
        "<span size='large'>"
        "Date : <b>%02d/%02d/%04d</b>"
        "</span>",
        c->SelD,
        c->SelM,
        c->SelY
    );

    gtk_label_set_markup(
        GTK_LABEL(c->LabelInfo),
        msg
    );

    Afficher_Calendar(c, c->Mois, c->Annee);
}

/* ============================================================
   Construction contenu
   ============================================================ */

static GtkWidget *_creer_contenu(Calendar *c)
{
    time_t now = time(NULL);

    struct tm *t = localtime(&now);

    c->AujourdD = t->tm_mday;
    c->AujourdM = t->tm_mon + 1;
    c->AujourdY = t->tm_year + 1900;

    c->Frame = gtk_frame_new("Calendrier");

    GtkWidget *frame = c->Frame;

    gtk_container_set_border_width(
        GTK_CONTAINER(frame),
        4
    );

    /* Contraintes de taille dès la création */
    gtk_widget_set_halign(frame, GTK_ALIGN_START);
    gtk_widget_set_valign(frame, GTK_ALIGN_START);
    gtk_widget_set_hexpand(frame, FALSE);
    gtk_widget_set_vexpand(frame, FALSE);

    GtkWidget *vbox =
        gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);

    gtk_container_set_border_width(
        GTK_CONTAINER(vbox),
        8
    );

    /* Contraintes de taille sur le vbox aussi */
    gtk_widget_set_halign(vbox, GTK_ALIGN_FILL);
    gtk_widget_set_valign(vbox, GTK_ALIGN_FILL);
    gtk_widget_set_hexpand(vbox, FALSE);
    gtk_widget_set_vexpand(vbox, FALSE);

    gtk_container_add(
        GTK_CONTAINER(frame),
        vbox
    );

    /* Navigation */

    GtkWidget *hbar =
        gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);

    GtkWidget *btn_prec =
        gtk_button_new_with_label("<");

    GtkWidget *btn_suiv =
        gtk_button_new_with_label(">");

    c->ComboMois =
        gtk_combo_box_text_new();

    c->SpinAnnee =
        gtk_spin_button_new_with_range(
            CALENDAR_ANNEE_MIN,
            CALENDAR_ANNEE_MAX,
            1
        );

    const char *mois[] =
    {
        "Janvier",
        "Fevrier",
        "Mars",
        "Avril",
        "Mai",
        "Juin",
        "Juillet",
        "Aout",
        "Septembre",
        "Octobre",
        "Novembre",
        "Decembre"
    };

    for (int i = 0; i < 12; i++)
    {
        gtk_combo_box_text_append_text(
            GTK_COMBO_BOX_TEXT(c->ComboMois),
            mois[i]
        );
    }

    g_signal_connect(
        btn_prec,
        "clicked",
        G_CALLBACK(_on_precedent),
        c
    );

    g_signal_connect(
        btn_suiv,
        "clicked",
        G_CALLBACK(_on_suivant),
        c
    );

    g_signal_connect(
        c->ComboMois,
        "changed",
        G_CALLBACK(_on_combo_mois),
        c
    );

    g_signal_connect(
        c->SpinAnnee,
        "value-changed",
        G_CALLBACK(_on_spin_annee),
        c
    );

    gtk_box_pack_start(GTK_BOX(hbar), btn_prec, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbar), c->ComboMois, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbar), c->SpinAnnee, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbar), btn_suiv, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(vbox), hbar, FALSE, FALSE, 0);

    /* Grille */

    c->Grille = gtk_grid_new();

    gtk_grid_set_row_spacing(GTK_GRID(c->Grille), 2);

    gtk_grid_set_column_spacing(GTK_GRID(c->Grille), 2);

    const char *jours[] =
    {
        "Lun",
        "Mar",
        "Mer",
        "Jeu",
        "Ven",
        "Sam",
        "Dim"
    };

    for (int i = 0; i < 7; i++)
    {
        GtkWidget *lbl =
            gtk_label_new(jours[i]);

        gtk_grid_attach(
            GTK_GRID(c->Grille),
            lbl,
            i,
            0,
            1,
            1
        );
    }

    for (int i = 0; i < 42; i++)
    {
        c->BoutonJours[i] =
            gtk_button_new_with_label("");

        gtk_widget_set_size_request(
            c->BoutonJours[i],
            CALENDAR_LARGEUR_CASE,
            CALENDAR_HAUTEUR_CASE
        );

        g_signal_connect(
            c->BoutonJours[i],
            "clicked",
            G_CALLBACK(_on_jour_clique),
            c
        );

        gtk_grid_attach(
            GTK_GRID(c->Grille),
            c->BoutonJours[i],
            i % 7,
            i / 7 + 1,
            1,
            1
        );
    }

    gtk_box_pack_start(
        GTK_BOX(vbox),
        c->Grille,
        FALSE,
        FALSE,
        0
    );

    c->LabelInfo =
        gtk_label_new("Selectionnez une date");

    gtk_box_pack_start(
        GTK_BOX(vbox),
        c->LabelInfo,
        FALSE,
        FALSE,
        6
    );

    c->Widget = frame;

    return frame;
}

/* ============================================================
   Création popup
   ============================================================ */
Calendar *Creer_Calendar(void)
{
    Calendar *c = g_malloc0(sizeof(Calendar));

    c->ModeIntegre = 0;

    _creer_contenu(c);

    /* ───────── Fenêtre popup ───────── */

    c->Window = gtk_window_new(GTK_WINDOW_TOPLEVEL);

    gtk_window_set_title(
        GTK_WINDOW(c->Window),
        "Calendrier"
    );

    gtk_container_add(
        GTK_CONTAINER(c->Window),
        c->Frame
    );

    /* ───────── Taille ───────── */

    Calendar_Set_Size(
        c,
        CALENDAR_LARGEUR_DEFAUT,
        CALENDAR_HAUTEUR_DEFAUT
    );

    gtk_widget_show_all(c->Window);

    /* ───────── Initialisation ───────── */

    c->Mois  = c->AujourdM;
    c->Annee = c->AujourdY;

    Afficher_Calendar(
        c,
        c->Mois,
        c->Annee
    );

    return c;
}

Calendar *Creer_Calendar_Integre(
    GtkWidget *parent,
    CalendarCallback cb,
    gpointer data
)
{
    Calendar *c = g_malloc0(sizeof(Calendar));

    c->ModeIntegre  = 1;
    c->Callback     = cb;
    c->CallbackData = data;

    _creer_contenu(c);

    if (parent && GTK_IS_CONTAINER(parent))
    {
        gtk_container_add(
            GTK_CONTAINER(parent),
            c->Frame
        );
    }

    Calendar_Set_Size(
        c,
        CALENDAR_LARGEUR_DEFAUT,
        CALENDAR_HAUTEUR_DEFAUT
    );

    gtk_widget_show_all(c->Frame);

    c->Mois  = c->AujourdM;
    c->Annee = c->AujourdY;

    Afficher_Calendar(
        c,
        c->Mois,
        c->Annee
    );

    return c;
}

/* ============================================================
   Destruction
   ============================================================ */

void Detruire_Calendar(Calendar *c)
{
    if (!c)
        return;

    for (int i = 0; i < 42; i++)
    {
        if (c->CssJours[i])
            g_object_unref(c->CssJours[i]);
    }

    gtk_widget_destroy(c->Widget);

    g_free(c);
}

/* ============================================================
   Affichage calendrier
   ============================================================ */

void Afficher_Calendar(
    Calendar *c,
    int mois,
    int annee
)
{
    c->Mois  = mois;
    c->Annee = annee;

    gtk_combo_box_set_active(
        GTK_COMBO_BOX(c->ComboMois),
        mois - 1
    );

    gtk_spin_button_set_value(
        GTK_SPIN_BUTTON(c->SpinAnnee),
        annee
    );

    for (int i = 0; i < 42; i++)
    {
        GtkWidget *btn = c->BoutonJours[i];

        GtkWidget *label =
            gtk_bin_get_child(GTK_BIN(btn));

        if (label)
        {
            gtk_label_set_text(
                GTK_LABEL(label),
                ""
            );
        }

        gtk_widget_set_sensitive(btn, FALSE);

        _styler_bouton(
            btn,
            &c->CssJours[i],
            0,
            0,
            0
        );
    }

    int fd = (_premier_jour(mois, annee) + 6) % 7;

    int nd = _jours_du_mois(mois, annee);

    for (int j = 1; j <= nd; j++)
    {
        int idx = fd + j - 1;

        int col = idx % 7;

        int is_today =
            (
                j == c->AujourdD &&
                mois == c->AujourdM &&
                annee == c->AujourdY
            );

        int is_sel =
            (
                j == c->SelD &&
                mois == c->SelM &&
                annee == c->SelY
            );

        int is_we = (col == 5 || col == 6);

        char s[512];

        const char *ferie =
            _get_ferie(j, mois);

        if (ferie)
        {
            snprintf(
                s,
                sizeof(s),
                "<span size='large'>%d</span>\n"
                "<span size='x-small' color='#2E8B57'>%s</span>",
                j,
                ferie
            );
        }
        else
        {
            snprintf(
                s,
                sizeof(s),
                "<span size='large'>%d</span>",
                j
            );
        }

        GtkWidget *btn =
            c->BoutonJours[idx];

        GtkWidget *label =
            gtk_bin_get_child(GTK_BIN(btn));

        if (!label)
        {
            label = gtk_label_new(NULL);

            gtk_container_add(
                GTK_CONTAINER(btn),
                label
            );

            gtk_widget_show(label);
        }

        gtk_label_set_markup(
            GTK_LABEL(label),
            s
        );

        gtk_label_set_justify(
            GTK_LABEL(label),
            GTK_JUSTIFY_CENTER
        );

        gtk_widget_set_sensitive(btn, TRUE);

        _styler_bouton(
            btn,
            &c->CssJours[idx],
            is_today,
            is_sel,
            is_we
        );
    }
}

/* ============================================================
   Navigation
   ============================================================ */

void Calendar_Mois_Precedent(Calendar *c)
{
    c->Mois--;

    if (c->Mois < 1)
    {
        c->Mois = 12;
        c->Annee--;
    }

    Afficher_Calendar(
        c,
        c->Mois,
        c->Annee
    );
}

void Calendar_Mois_Suivant(Calendar *c)
{
    c->Mois++;

    if (c->Mois > 12)
    {
        c->Mois = 1;
        c->Annee++;
    }

    Afficher_Calendar(
        c,
        c->Mois,
        c->Annee
    );
}

/* ============================================================
   Résultat
   ============================================================ */

void Get_Calendar_Date(
    Calendar *c,
    int *j,
    int *m,
    int *a
)
{
    *j = c->SelD;
    *m = c->SelM;
    *a = c->SelY;
}

/* ============================================================
   Attacher entrée
   ============================================================ */

void Attacher_Calendar_Entree(
    Calendar *c,
    GtkWidget *cible,
    CalendarCallback cb,
    gpointer data
)
{
    if (!c || !cible)
        return;

    c->CibleWidget  = cible;
    c->Callback     = cb;
    c->CallbackData = data;
}
