#ifndef UI_CALLBACKS_H_INCLUDED
#define UI_CALLBACKS_H_INCLUDED

#include <gtk/gtk.h>

/* ============================================================
   Registre de callbacks
   Le main.c enregistre ses fonctions par nom.
   ui_loader.c les résout depuis l'attribut action="nom".
   ============================================================ */

typedef void (*AppCallback)(gpointer data);

void          CB_Enregistrer (const char *nom, AppCallback fn);
AppCallback   CB_Resoudre    (const char *nom);
void          CB_Liberer     (void);

#endif
