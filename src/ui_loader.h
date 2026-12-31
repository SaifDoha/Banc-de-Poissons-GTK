#ifndef UI_LOADER_H_INCLUDED
#define UI_LOADER_H_INCLUDED

#include "xmlparser.h"
#include "fenetre.h"
#include <gtk/gtk.h>

/* Stack global — utilisable depuis actions.c pour la navigation */
extern GtkWidget *ui_stack_global;

Fenetre* UI_Charger_Fichier (const char *chemin);
Fenetre* UI_Construire      (const XmlNode *root);

#endif
