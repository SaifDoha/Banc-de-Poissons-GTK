#ifndef FENETRE_H
#define FENETRE_H

#include <gtk/gtk.h>
#include <stdlib.h>
#include <stdio.h>

/* ============================================================
   Utilitaires
   ============================================================ */
typedef struct { gint X; gint Y; } Position;

/* --- Type de fenêtre --- */
#define FENETRE_NORMALE     GTK_WINDOW_TOPLEVEL
#define FENETRE_POPUP       GTK_WINDOW_POPUP

/* --- Position --- */
#define POS_AUCUNE          GTK_WIN_POS_NONE
#define POS_CENTRE          GTK_WIN_POS_CENTER
#define POS_SOURIS          GTK_WIN_POS_MOUSE
#define POS_CENTRE_TOUJOURS GTK_WIN_POS_CENTER_ALWAYS
#define POS_CENTRE_PARENT   GTK_WIN_POS_CENTER_ON_PARENT

/* --- Opacité --- */
#define OPAQUE              1.0
#define SEMI_TRANSPARENT    0.5
#define TRANSPARENT         0.0

/* --- Tailles courantes --- */
#define TAILLE_SD           640,  480
#define TAILLE_HD           1280, 720
#define TAILLE_FHD          1920, 1080

/* ============================================================
   Structure Fenetre
   ============================================================ */
typedef struct {
    GtkWidget      *Widget;
    GtkWidget      *Container;
    GtkWidget      *Overlay;
    GtkWidget      *ScrollContainer;   /* NULL si pas de scroll          */
    GtkCssProvider *Provider;
    GtkWidget      *header_bar;
    gchar          *subtitle;
    gchar          *Title;
    gchar          *Icon;
    GtkWindowType   Type;
    gint            width;
    gint            height;
    gboolean        Resizable;
    gboolean        Fullscreen;
    gchar          *BgColor;
    Position        Pos;
    gint            Default_Position;
    gchar          *Id;
    gchar          *Background;
    gdouble         Opacity;
} Fenetre;

/* --- Création / Configuration --- */
Fenetre* Creer_Fenetre               (const gchar *id, const gchar *title, gint width, gint height);
void     Set_Fenetre_Subtitle        (Fenetre *f, const gchar *subtitle);
void     Set_Fenetre_Icon            (Fenetre *f, const gchar *icon_path);
void     Set_Fenetre_Type            (Fenetre *f, GtkWindowType type);
void     Set_Fenetre_Resizable       (Fenetre *f, gboolean resizable);
void     Set_Fenetre_Fullscreen      (Fenetre *f, gboolean fullscreen);
void     Set_Fenetre_BgColor         (Fenetre *f, const gchar *color);
void     Set_Fenetre_Background      (Fenetre *f, const gchar *bg_path);
void     Set_Fenetre_Position        (Fenetre *f, gint x, gint y);
void     Set_Fenetre_Default_Position(Fenetre *f, GtkWindowPosition pos);
void     Set_Fenetre_Opacity         (Fenetre *f, gdouble opacity);
void     Set_Fenetre_Scrollable      (Fenetre *f, gboolean scrollable);

/* --- Construction / Manipulation --- */
void     Construire_Fenetre          (Fenetre *f);
void     Ajouter_Widget_Fenetre      (Fenetre *f, GtkWidget *widget);
void     Afficher_Fenetre            (Fenetre *f);
void     Detruire_Fenetre            (Fenetre *f);

#endif /* FENETRE_H */
