#include "app.h"
#include <gtk/gtk.h>

void App_Init   (int *argc, char ***argv) { gtk_init(argc, argv); }
void App_Lancer (void)                    { gtk_main();           }
void App_Quitter(void)                    { gtk_main_quit();      }
