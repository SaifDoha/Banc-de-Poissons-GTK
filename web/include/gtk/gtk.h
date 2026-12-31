/* Le strict nécessaire pour compiler le cœur de la simulation sans GTK. */
#ifndef GTK_WEB_H
#define GTK_WEB_H

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <cairo.h>

typedef int gboolean;
typedef unsigned int guint;
typedef void *gpointer;
typedef struct _GtkWidget GtkWidget;

#define TRUE 1
#define FALSE 0
#define GTK_IS_WIDGET(w) ((w) != NULL)

/* Il n'y a qu'un widget : le canvas de la page. */
int  gtk_widget_get_allocated_width (GtkWidget *w);
int  gtk_widget_get_allocated_height(GtkWidget *w);
void gtk_widget_queue_draw          (GtkWidget *w);

#endif
