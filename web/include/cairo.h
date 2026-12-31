/* Les fonctions Cairo utilisées par la simulation, dessinées dans un canvas (voir cairo_web.c). */
#ifndef CAIRO_WEB_H
#define CAIRO_WEB_H

typedef struct _cairo_t cairo_t;
typedef struct { int id, largeur, hauteur; } cairo_surface_t;
typedef struct { int id; } cairo_pattern_t;
typedef struct { double x_bearing, y_bearing, width, height, x_advance, y_advance; } cairo_text_extents_t;
typedef enum { CAIRO_STATUS_SUCCESS = 0, CAIRO_STATUS_FILE_NOT_FOUND = 18 } cairo_status_t;
typedef enum { CAIRO_LINE_CAP_BUTT, CAIRO_LINE_CAP_ROUND, CAIRO_LINE_CAP_SQUARE } cairo_line_cap_t;

void cairo_save(cairo_t *cr);
void cairo_restore(cairo_t *cr);
void cairo_translate(cairo_t *cr, double x, double y);
void cairo_scale(cairo_t *cr, double x, double y);
void cairo_rotate(cairo_t *cr, double angle);

void cairo_new_path(cairo_t *cr);
void cairo_close_path(cairo_t *cr);
void cairo_move_to(cairo_t *cr, double x, double y);
void cairo_line_to(cairo_t *cr, double x, double y);
void cairo_curve_to(cairo_t *cr, double x1, double y1, double x2, double y2, double x3, double y3);
void cairo_arc(cairo_t *cr, double x, double y, double rayon, double debut, double fin);
void cairo_rectangle(cairo_t *cr, double x, double y, double l, double h);

void cairo_set_line_width(cairo_t *cr, double largeur);
void cairo_set_line_cap(cairo_t *cr, cairo_line_cap_t forme);
void cairo_set_source_rgb(cairo_t *cr, double r, double g, double b);
void cairo_set_source_rgba(cairo_t *cr, double r, double g, double b, double a);
void cairo_set_source(cairo_t *cr, cairo_pattern_t *motif);
void cairo_set_source_surface(cairo_t *cr, cairo_surface_t *image, double x, double y);
void cairo_fill(cairo_t *cr);
void cairo_fill_preserve(cairo_t *cr);
void cairo_stroke(cairo_t *cr);
void cairo_paint(cairo_t *cr);
void cairo_paint_with_alpha(cairo_t *cr, double alpha);

cairo_pattern_t *cairo_pattern_create_linear(double x0, double y0, double x1, double y1);
cairo_pattern_t *cairo_pattern_create_radial(double x0, double y0, double r0, double x1, double y1, double r1);
void cairo_pattern_add_color_stop_rgb(cairo_pattern_t *m, double position, double r, double g, double b);
void cairo_pattern_add_color_stop_rgba(cairo_pattern_t *m, double position, double r, double g, double b, double a);
void cairo_pattern_destroy(cairo_pattern_t *m);

void cairo_set_font_size(cairo_t *cr, double taille);
void cairo_text_extents(cairo_t *cr, const char *texte, cairo_text_extents_t *e);
void cairo_show_text(cairo_t *cr, const char *texte);

cairo_surface_t *cairo_image_surface_create_from_png(const char *chemin);
cairo_status_t cairo_surface_status(cairo_surface_t *s);
int cairo_image_surface_get_width(cairo_surface_t *s);
int cairo_image_surface_get_height(cairo_surface_t *s);
void cairo_surface_destroy(cairo_surface_t *s);

#endif
