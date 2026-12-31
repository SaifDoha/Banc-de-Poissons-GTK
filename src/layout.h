#ifndef LAYOUT_H
#define LAYOUT_H

#include <gtk/gtk.h>
#include <stdlib.h>
#include <stdio.h>

/* ============================================================
   Layout — Structure de placement et marges
   Peut être embarquée dans n'importe quel widget
   ============================================================ */

typedef struct {
    /* --- Alignement horizontal --- */
    GtkAlign    HAlign;       /* GTK_ALIGN_START / CENTER / END / FILL */

    /* --- Alignement vertical --- */
    GtkAlign    VAlign;       /* GTK_ALIGN_START / CENTER / END / FILL */

    /* --- Marges extérieures (px) --- */
    gint        MarginTop;
    gint        MarginBottom;
    gint        MarginLeft;
    gint        MarginRight;

    gint PaddingTop;
    gint PaddingBottom;
    gint PaddingRight;
    gint PaddingLeft;
} Layout;

/* --- Alignement --- */
#define 	START   	GTK_ALIGN_START
#define 	CENTER  	GTK_ALIGN_CENTER
#define 	END     	GTK_ALIGN_END
#define 	FILL    	GTK_ALIGN_FILL

/* --- Marges courantes --- */
#define 	MARGE_AUCUNE     		0
#define	MARGE_PETITE     		5
#define 	MARGE_NORMALE    		10
#define 	MARGE_GRANDE     		20
#define 	MARGE_TRES_GRANDE 	30

/* --- Padding courant --- */
#define 	PADDING_AUCUN    		0
#define 	PADDING_PETIT    		4
#define 	PADDING_NORMAL   		8
#define 	PADDING_GRAND    		12
#define 	PADDING_TRES_GRAND 	20


/* layout.h */

Layout* Creer_Layout        (void);
void    Detruire_Layout     (Layout *l);
void    Init_Layout         (Layout *l);

int Set_Layout_HAlign       (Layout *l, GtkAlign align);
int Set_Layout_VAlign       (Layout *l, GtkAlign align);

int Set_Layout_Margins      (Layout *l, gint top, gint bottom, gint left, gint right);
int Set_Layout_MarginTop    (Layout *l, gint val);
int Set_Layout_MarginBottom (Layout *l, gint val);
int Set_Layout_MarginLeft   (Layout *l, gint val);
int Set_Layout_MarginRight  (Layout *l, gint val);

int Set_Layout_Padding      (Layout *l, gint top, gint bottom, gint left, gint right);
int Set_Layout_PaddingTop   (Layout *l, gint val);
int Set_Layout_PaddingBottom(Layout *l, gint val);
int Set_Layout_PaddingLeft  (Layout *l, gint val);
int Set_Layout_PaddingRight (Layout *l, gint val);

int Appliquer_Layout        (Layout *l, GtkWidget *widget);

#endif /* LAYOUT_H */