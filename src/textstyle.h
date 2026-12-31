#ifndef TEXTSTYLE_H
#define TEXTSTYLE_H

#include <gtk/gtk.h>
#include <stdlib.h>
#include <stdio.h>

/* --- Tailles de police courantes --- */
#define TAILLE_PETIT        10
#define TAILLE_NORMAL       12
#define TAILLE_MOYEN        14
#define TAILLE_GRAND        18
#define TAILLE_TITRE        24
#define TAILLE_GROS_TITRE   32

/* --- Polices courantes --- */
#define POLICE_SANS         "Sans"
#define POLICE_SERIF        "Serif"
#define POLICE_MONO         "Monospace"
#define POLICE_ARIAL        "Arial"
#define POLICE_TIMES        "Times New Roman"

/* --- Couleurs de texte courantes --- */
#define TEXTE_NOIR          "#000000"
#define TEXTE_BLANC         "#ffffff"
#define TEXTE_GRIS          "#888888"
#define TEXTE_ROUGE         "#e74c3c"
#define TEXTE_BLEU          "#3498db"
#define TEXTE_VERT          "#2ecc71"
#define TEXTE_ORANGE        "#e67e22"

/* ============================================================
   TextStyle — Style CSS pur, intégré dans tous les widgets
   ============================================================ */

typedef struct {
    gchar    *Font;      /* Police        ex: "Sans"     */
    gint      FontSize;  /* Taille pts    ex: 12         */
    gchar    *Color;     /* Couleur hex   ex: "#000000"  */
    gboolean  Bold;      /* Gras                         */
    gboolean  Italic;    /* Italique                     */
    gboolean  Underline; /* Souligné                     */
    gboolean  Visible;   /* Visibilité du widget         */
} TextStyle;

TextStyle* Creer_TextStyle        (const gchar *font, gint size);
TextStyle* Init_TextStyle_Default (void);
void       Detruire_TextStyle     (TextStyle *ts);

int Set_TextStyle_Font     (TextStyle *ts, const gchar *font);
int Set_TextStyle_FontSize (TextStyle *ts, gint size);
int Set_TextStyle_Color    (TextStyle *ts, const gchar *color);
int Set_TextStyle_Bold     (TextStyle *ts, gboolean bold);
int Set_TextStyle_Italic   (TextStyle *ts, gboolean italic);
int Set_TextStyle_Underline(TextStyle *ts, gboolean underline);
int Set_TextStyle_Visible  (TextStyle *ts, gboolean visible);

int Appliquer_TextStyle(TextStyle *ts, GtkWidget *widget);

#endif /* TEXT_H */