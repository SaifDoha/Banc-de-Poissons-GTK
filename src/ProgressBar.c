#include "ProgressBar.h"
#include "fenetre.h"

/* ============================================================
   Timer interne pour PROGRESSBAR_PULSE
   ============================================================ */
static gboolean _pulse_tick(gpointer data)
{
    ProgressBar *p = (ProgressBar *)data;
    if (!p || !p->Widget || !GTK_IS_WIDGET(p->Widget)) return FALSE;
    gtk_progress_bar_pulse(GTK_PROGRESS_BAR(p->Widget));
    return TRUE;
}

/* ============================================================
   Timer interne pour Animer_ProgressBar
   ============================================================ */
static gboolean _animer_tick(gpointer data)
{
    ProgressBar *p = (ProgressBar *)data;
    if (!p || !p->Widget || !GTK_IS_WIDGET(p->Widget)) return FALSE;

    gdouble nv = p->Valeur + PAS_ANIMATION;
    Set_ProgressBar_Value(p, nv);

    gchar *txt = g_strdup_printf("%d%%", (int)(CLAMP(nv, 0.0, 1.0) * 100));
    Set_ProgressBar_Text(p, txt);
    g_free(txt);

    if (nv >= 1.0) return FALSE;
    return TRUE;
}

/* ============================================================
   Action interne declenchee a 100%
   ============================================================ */
static void _traiter_action(ProgressBar *p)
{
    if (!p || p->ActionFinale == ACTION_AUCUNE) return;

    switch (p->ActionFinale) {

        case ACTION_QUITTER:
            gtk_main_quit();
            break;

        case ACTION_MESSAGE: {
            GtkWidget *dlg = gtk_message_dialog_new(
                NULL, GTK_DIALOG_MODAL,
                GTK_MESSAGE_INFO, GTK_BUTTONS_OK,
                "Operation terminee !"
            );
            gtk_dialog_run(GTK_DIALOG(dlg));
            gtk_widget_destroy(dlg);
            break;
        }

        case ACTION_FERMER_FENETRE:
            if (p->Target && GTK_IS_WIDGET(p->Target))
                gtk_widget_destroy(GTK_WIDGET(p->Target));
            break;

        case ACTION_AFFICHER_WIDGET:
            if (p->Target && GTK_IS_WIDGET(p->Target))
                gtk_widget_show_all(GTK_WIDGET(p->Target));
            break;

        case ACTION_CHANGER_FENETRE:
            if (p->Target) {
                TransitionFenetre *trans = (TransitionFenetre *)p->Target;
                if (trans->FenetreActuelle)
                    Detruire_Fenetre((Fenetre *)trans->FenetreActuelle);
                if (trans->FenetreSuivante) {
                    Fenetre *next = (Fenetre *)trans->FenetreSuivante;
                    Construire_Fenetre(next);
                    Afficher_Fenetre(next);
                }
                g_free(trans);
            }
            break;

        default: break;
    }

    p->ActionFinale = ACTION_AUCUNE;
}

/* ============================================================
   Cycle de vie
   ============================================================ */
ProgressBar *Creer_ProgressBar(const gchar *id)
{
    ProgressBar *p = g_malloc0(sizeof(ProgressBar));
    if (!p) return NULL;

    p->Widget       = gtk_progress_bar_new();
    p->Provider     = NULL;
    p->Id           = id ? g_strdup(id) : NULL;
    p->Valeur       = 0.0;
    p->ActionFinale = ACTION_AUCUNE;
    p->Target       = NULL;
    p->Type         = PROGRESSBAR_HORIZONTAL;
    p->Width        = -1;
    p->Height       = -1;
    p->TimerAnim    = 0;

    if (id) gtk_widget_set_name(p->Widget, id);

    return p;
}

void Detruire_ProgressBar(ProgressBar *p)
{
    if (!p) return;

    if (p->TimerAnim > 0) {
        g_source_remove(p->TimerAnim);
        p->TimerAnim = 0;
    }

    g_free(p->Id);
    if (p->Provider) g_object_unref(p->Provider);
    if (p->Widget && GTK_IS_WIDGET(p->Widget))
        gtk_widget_destroy(p->Widget);

    g_free(p);
}

/* ============================================================
   Type et taille
   ============================================================ */
void Set_ProgressBar_Type(ProgressBar *p, ProgressBarType type)
{
    if (!p || !p->Widget) return;

    if (p->TimerAnim > 0) {
        g_source_remove(p->TimerAnim);
        p->TimerAnim = 0;
    }

    p->Type = type;

    switch (type) {
        case PROGRESSBAR_HORIZONTAL:
            gtk_orientable_set_orientation(GTK_ORIENTABLE(p->Widget),
                                           GTK_ORIENTATION_HORIZONTAL);
            gtk_progress_bar_set_inverted(GTK_PROGRESS_BAR(p->Widget), FALSE);
            break;

        case PROGRESSBAR_VERTICAL:
            gtk_orientable_set_orientation(GTK_ORIENTABLE(p->Widget),
                                           GTK_ORIENTATION_VERTICAL);
            gtk_progress_bar_set_inverted(GTK_PROGRESS_BAR(p->Widget), TRUE);
            break;

        case PROGRESSBAR_PULSE:
            gtk_orientable_set_orientation(GTK_ORIENTABLE(p->Widget),
                                           GTK_ORIENTATION_HORIZONTAL);
            p->TimerAnim = g_timeout_add(VITESSE_FLUIDE, _pulse_tick, p);
            break;
    }
}

void Set_ProgressBar_Size(ProgressBar *p, gint width, gint height)
{
    if (!p || !p->Widget) return;
    p->Width  = width;
    p->Height = height;
    gtk_widget_set_size_request(p->Widget, width, height);
}

/* ============================================================
   Controle de la valeur
   ============================================================ */
void Set_ProgressBar_Value(ProgressBar *p, gdouble val)
{
    if (!p || !p->Widget || !GTK_IS_WIDGET(p->Widget)) return;

    p->Valeur = CLAMP(val, 0.0, 1.0);
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(p->Widget), p->Valeur);

    if (p->Valeur >= 1.0 && p->ActionFinale != ACTION_AUCUNE)
        _traiter_action(p);
}

void Set_ProgressBar_Action(ProgressBar *p, TypeAction action, gpointer target)
{
    if (!p) return;
    p->ActionFinale = action;
    p->Target       = target;
}

void Pulse_ProgressBar(ProgressBar *p)
{
    if (!p || !p->Widget || !GTK_IS_WIDGET(p->Widget)) return;
    gtk_progress_bar_pulse(GTK_PROGRESS_BAR(p->Widget));
}

void Animer_ProgressBar(ProgressBar *p, guint vitesse_ms)
{
    if (!p || !p->Widget) return;

    Set_ProgressBar_Value(p, 0.0);
    Set_ProgressBar_Text (p, "0%");

    if (vitesse_ms == 0) vitesse_ms = VITESSE_STANDARD;
    g_timeout_add(vitesse_ms, _animer_tick, p);
}

/* ============================================================
   Affichage / Style
   ============================================================ */
void Set_ProgressBar_Text(ProgressBar *p, const gchar *text)
{
    if (!p || !p->Widget || !GTK_IS_WIDGET(p->Widget)) return;
    if (!text) {
        gtk_progress_bar_set_text(GTK_PROGRESS_BAR(p->Widget), "");
        return;
    }
    if (g_utf8_validate(text, -1, NULL))
        gtk_progress_bar_set_text(GTK_PROGRESS_BAR(p->Widget), text);
    else
        gtk_progress_bar_set_text(GTK_PROGRESS_BAR(p->Widget), "Chargement...");
}

void Set_ProgressBar_ShowText(ProgressBar *p, gboolean show)
{
    if (!p || !p->Widget) return;
    gtk_progress_bar_set_show_text(GTK_PROGRESS_BAR(p->Widget), show);
}

void Set_ProgressBar_Color(ProgressBar *p,
                            const gchar *bar_color,
                            const gchar *bg_color)
{
    if (!p || !p->Widget || !p->Id) return;

    if (p->Provider) {
        g_object_unref(p->Provider);
        p->Provider = NULL;
    }

    p->Provider = gtk_css_provider_new();

    const gchar *bar = bar_color ? bar_color : "#3498db";
    const gchar *bg  = bg_color  ? bg_color  : "#ecf0f1";

    gchar *css = g_strdup_printf(
        "progressbar#%s trough   { background-color: %s; border-radius: 4px; }"
        "progressbar#%s progress { background-color: %s; border-radius: 4px; }",
        p->Id, bg,
        p->Id, bar
    );

    gtk_css_provider_load_from_data(p->Provider, css, -1, NULL);
    g_free(css);

    Appliquer_ProgressBar_Style(p);
}

void Appliquer_ProgressBar_Style(ProgressBar *p)
{
    if (!p || !p->Provider || !p->Widget) return;

    gtk_style_context_add_provider_for_screen(
        gdk_screen_get_default(),
        GTK_STYLE_PROVIDER(p->Provider),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
    );
}