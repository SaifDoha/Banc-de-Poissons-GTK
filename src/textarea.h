/* textarea.h */
#ifndef TEXTAREA_H
#define TEXTAREA_H

#include <gtk/gtk.h>
#include <stdlib.h>
#include <stdio.h>
#include "textstyle.h"
#include "layout.h"

/* --- Édition --- */
#define 	MODIFIABLE          	TRUE
#define	LECTURE_SEULE       	FALSE

/* --- Retour à la ligne --- */
#define 	WRAP                	TRUE
#define	 NO_WRAP          FALSE

/* --- Tailles courantes --- */
#define 	TEXTAREA_PETIT     	 	-1, 80
#define 	TEXTAREA_NORMAL     	-1, 150
#define 	TEXTAREA_GRAND      	-1, 250

/* --- Bordure --- */
#define 	BORDURE_AUCUNE      	0
#define 	BORDURE_FINE        		1
#define 	BORDURE_NORMALE     	2
#define 	BORDURE_EPAISSE     	4

/* --- Border radius --- */
#define 	COINS_DROITS        		0
#define 	COINS_ARRONDIS      		6
#define 	COINS_TRES_ARRONDIS 	12


typedef struct {
    GtkWidget      *Widget;
    GtkWidget      *ScrolledWin;
    GtkTextBuffer  *Buffer;
    GtkCssProvider *Style;
    gchar          *Id;
    TextStyle      *text;
    gboolean        Editable;
    gboolean        WrapMode;
    gint            Width;
    gint            Height;
    gint            BorderRadius;
    gint            BorderSize;
    gchar          *BorderColor;
    gchar          *BgColor;
    Layout         *lay;
} TextArea;

TextArea*    Creer_TextArea         (const gchar *id);
void         Detruire_TextArea      (TextArea *ta);

int Set_TextArea_Text               (TextArea *ta, const gchar *text);
int Set_TextArea_Editable           (TextArea *ta, gboolean editable);
int Set_TextArea_WrapMode           (TextArea *ta, gboolean wrap);
int Set_TextArea_Size               (TextArea *ta, gint width, gint height);
int Set_TextArea_Border             (TextArea *ta, gint size, gint radius, const gchar *color);
int Set_TextArea_BgColor            (TextArea *ta, const gchar *color);
void         Appliquer_TextArea_Style  (TextArea *ta);
GtkWidget*   Get_TextArea_Widget       (TextArea *ta);

#endif /* TEXTAREA_H */
