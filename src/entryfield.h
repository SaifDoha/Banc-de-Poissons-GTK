#ifndef ENTRYFIELD_H
#define ENTRYFIELD_H

#include <gtk/gtk.h>
#include <stdlib.h>
#include <stdio.h>
#include "textstyle.h"
#include "layout.h"

/* --- Visibilite du texte --- */
#define VISIBLE             TRUE
#define INVISIBLE           FALSE

/* --- Edition --- */
#define MODIFIABLE          TRUE
#define LECTURE_SEULE       FALSE

/* --- Longueur maximale --- */
#define LONGUEUR_ILLIMITEE  0
#define LONGUEUR_COURTE     32
#define LONGUEUR_NORMALE    64
#define LONGUEUR_LONGUE     128
#define LONGUEUR_MAX        256

/* --- Bordure --- */
#define BORDURE_AUCUNE      0
#define BORDURE_FINE        1
#define BORDURE_NORMALE     2
#define BORDURE_EPAISSE     4

/* --- Border radius --- */
#define COINS_DROITS        0
#define COINS_ARRONDIS      6
#define COINS_TRES_ARRONDIS 12
#define COINS_ROND          50


typedef struct {
    GtkWidget      *Widget;
    GtkCssProvider *Css;       /* BUG 1 CORRIGE : manquait dans la struct originale */
    gchar          *Id;
    TextStyle      *text;
    gchar          *Placeholder;
    gint            MaxLength;
    gboolean        Visible;
    gboolean        Editable;
    gint            Width;
    gint            Height;
    gint            BorderRadius;
    gint            BorderSize;
    gchar          *BorderColor;
    gchar          *BgColor;
    Layout         *lay;
} EntryField;

EntryField*  Creer_EntryField       (const gchar *id);
void         Detruire_EntryField    (EntryField *e);

int Set_EntryField_Placeholder  (EntryField *e, const gchar *placeholder);
int Set_EntryField_Text         (EntryField *e, const gchar *text);
int Set_EntryField_MaxLength    (EntryField *e, gint max);
int Set_EntryField_Visible      (EntryField *e, gboolean visible);
int Set_EntryField_Editable     (EntryField *e, gboolean editable);
int Set_EntryField_Size         (EntryField *e, gint width, gint height);
int Set_EntryField_Border       (EntryField *e, gint size, gint radius, const gchar *color);
int Set_EntryField_BgColor      (EntryField *e, const gchar *color);
int Set_EntryField_Layout       (EntryField *e, Layout *l);
void Appliquer_EntryField_Style (EntryField *e);

#endif /* ENTRYFIELD_H */
