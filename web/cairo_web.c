/* Traduit Cairo vers le canvas du navigateur.
   Une différence compte : Cairo vide le chemin après fill et stroke, le canvas non. */
#include <cairo.h>
#include <emscripten.h>
#include <stdlib.h>

EM_JS(void, js_save,      (void), { Module.ctx.save(); });
EM_JS(void, js_restore,   (void), { Module.ctx.restore(); });
EM_JS(void, js_translate, (double x, double y), { Module.ctx.translate(x, y); });
EM_JS(void, js_scale,     (double x, double y), { Module.ctx.scale(x, y); });
EM_JS(void, js_rotate,    (double a), { Module.ctx.rotate(a); });
EM_JS(void, js_begin,     (void), { Module.ctx.beginPath(); });
EM_JS(void, js_close,     (void), { Module.ctx.closePath(); });
EM_JS(void, js_move,      (double x, double y), { Module.ctx.moveTo(x, y); });
EM_JS(void, js_line,      (double x, double y), { Module.ctx.lineTo(x, y); });
EM_JS(void, js_curve,     (double a, double b, double c, double d, double e, double f), { Module.ctx.bezierCurveTo(a, b, c, d, e, f); });
EM_JS(void, js_arc,       (double x, double y, double r, double a, double b), { Module.ctx.arc(x, y, Math.max(r, 0), a, b); });
EM_JS(void, js_rect,      (double x, double y, double l, double h), { Module.ctx.rect(x, y, l, h); });
EM_JS(void, js_width,     (double l), { Module.ctx.lineWidth = l; });
EM_JS(void, js_cap,       (int f), { Module.ctx.lineCap = ['butt', 'round', 'square'][f]; });
EM_JS(void, js_color,     (int r, int g, int b, double a), {
    Module.ctx.fillStyle = Module.ctx.strokeStyle = 'rgba(' + r + ',' + g + ',' + b + ',' + a + ')';
});
EM_JS(void, js_fill,      (void), { Module.ctx.fill(); });
EM_JS(void, js_stroke,    (void), { Module.ctx.stroke(); });
EM_JS(void, js_paint_all, (void), {
    const c = Module.ctx; c.save(); c.setTransform(1, 0, 0, 1, 0, 0); c.fillRect(0, 0, c.canvas.width, c.canvas.height); c.restore();
});
EM_JS(void, js_image,     (int id, double x, double y, double a), {
    const c = Module.ctx, avant = c.globalAlpha; c.globalAlpha = avant * a; c.drawImage(Module.surfaces[id], x, y); c.globalAlpha = avant;
});
EM_JS(int, js_linear,     (double a, double b, double c, double d), {
    Module.motifs[++Module.motif] = Module.ctx.createLinearGradient(a, b, c, d); return Module.motif;
});
EM_JS(int, js_radial,     (double a, double b, double r0, double c, double d, double r1), {
    Module.motifs[++Module.motif] = Module.ctx.createRadialGradient(a, b, r0, c, d, r1); return Module.motif;
});
EM_JS(void, js_stop,      (int id, double p, int r, int g, int b, double a), { Module.motifs[id].addColorStop(Math.min(Math.max(p, 0), 1), 'rgba(' + r + ',' + g + ',' + b + ',' + a + ')'); });
EM_JS(void, js_use,       (int id), { Module.ctx.fillStyle = Module.ctx.strokeStyle = Module.motifs[id]; });
EM_JS(void, js_forget,    (int id), { delete Module.motifs[id]; });
EM_JS(void, js_font,      (double t), { Module.ctx.font = t + 'px system-ui, sans-serif'; });
EM_JS(double, js_text_width, (const char *t), { return Module.ctx.measureText(UTF8ToString(t)).width; });
EM_JS(void, js_text,      (const char *t, double x, double y), { Module.ctx.fillText(UTF8ToString(t), x, y); });
EM_JS(int, js_surface,    (const char *chemin), { return Module.trouverImage(UTF8ToString(chemin)); });
EM_JS(int, js_surface_l,  (int id), { return Module.surfaces[id].width; });
EM_JS(int, js_surface_h,  (int id), { return Module.surfaces[id].height; });

static double _x, _y, _taille = 10.0;          /* point courant et taille du texte */
static cairo_surface_t *_image = NULL;         /* source courante, si c'est une image */
static double _image_x, _image_y;

static int octet(double v) { return v <= 0 ? 0 : v >= 1 ? 255 : (int)(v * 255.0 + 0.5); }

void cairo_save(cairo_t *cr)      { (void)cr; js_save(); }
void cairo_restore(cairo_t *cr)   { (void)cr; js_restore(); }
void cairo_translate(cairo_t *cr, double x, double y) { (void)cr; js_translate(x, y); }
void cairo_scale(cairo_t *cr, double x, double y)     { (void)cr; js_scale(x, y); }
void cairo_rotate(cairo_t *cr, double a)              { (void)cr; js_rotate(a); }

void cairo_new_path(cairo_t *cr)   { (void)cr; js_begin(); }
void cairo_close_path(cairo_t *cr) { (void)cr; js_close(); }
void cairo_move_to(cairo_t *cr, double x, double y) { (void)cr; _x = x; _y = y; js_move(x, y); }
void cairo_line_to(cairo_t *cr, double x, double y) { (void)cr; _x = x; _y = y; js_line(x, y); }
void cairo_curve_to(cairo_t *cr, double a, double b, double c, double d, double e, double f) { (void)cr; _x = e; _y = f; js_curve(a, b, c, d, e, f); }
void cairo_arc(cairo_t *cr, double x, double y, double r, double a, double b) { (void)cr; js_arc(x, y, r, a, b); }
void cairo_rectangle(cairo_t *cr, double x, double y, double l, double h) { (void)cr; js_rect(x, y, l, h); }

void cairo_set_line_width(cairo_t *cr, double l)          { (void)cr; js_width(l); }
void cairo_set_line_cap(cairo_t *cr, cairo_line_cap_t f)  { (void)cr; js_cap(f); }
void cairo_set_source_rgba(cairo_t *cr, double r, double g, double b, double a) { (void)cr; _image = NULL; js_color(octet(r), octet(g), octet(b), a); }
void cairo_set_source_rgb(cairo_t *cr, double r, double g, double b) { cairo_set_source_rgba(cr, r, g, b, 1.0); }
void cairo_set_source(cairo_t *cr, cairo_pattern_t *m)    { (void)cr; _image = NULL; js_use(m->id); }
void cairo_set_source_surface(cairo_t *cr, cairo_surface_t *s, double x, double y) { (void)cr; _image = s; _image_x = x; _image_y = y; }
void cairo_fill_preserve(cairo_t *cr) { (void)cr; js_fill(); }
void cairo_fill(cairo_t *cr)          { (void)cr; js_fill(); js_begin(); }
void cairo_stroke(cairo_t *cr)        { (void)cr; js_stroke(); js_begin(); }
void cairo_paint_with_alpha(cairo_t *cr, double a) { (void)cr; if (_image) js_image(_image->id, _image_x, _image_y, a); else js_paint_all(); }
void cairo_paint(cairo_t *cr)         { cairo_paint_with_alpha(cr, 1.0); }

static cairo_pattern_t *motif(int id) { cairo_pattern_t *m = malloc(sizeof *m); m->id = id; return m; }
cairo_pattern_t *cairo_pattern_create_linear(double a, double b, double c, double d) { return motif(js_linear(a, b, c, d)); }
cairo_pattern_t *cairo_pattern_create_radial(double a, double b, double r0, double c, double d, double r1) { return motif(js_radial(a, b, r0, c, d, r1)); }
void cairo_pattern_add_color_stop_rgba(cairo_pattern_t *m, double p, double r, double g, double b, double a) { js_stop(m->id, p, octet(r), octet(g), octet(b), a); }
void cairo_pattern_add_color_stop_rgb(cairo_pattern_t *m, double p, double r, double g, double b) { cairo_pattern_add_color_stop_rgba(m, p, r, g, b, 1.0); }
void cairo_pattern_destroy(cairo_pattern_t *m) { js_forget(m->id); free(m); }

void cairo_set_font_size(cairo_t *cr, double t) { (void)cr; _taille = t; js_font(t); }
void cairo_text_extents(cairo_t *cr, const char *t, cairo_text_extents_t *e)
{
    (void)cr;
    double l = js_text_width(t);
    *e = (cairo_text_extents_t){ 0, -_taille * 0.72, l, _taille * 0.72, l, 0 };
}
void cairo_show_text(cairo_t *cr, const char *t) { (void)cr; js_text(t, _x, _y); js_begin(); }

cairo_surface_t *cairo_image_surface_create_from_png(const char *chemin)
{
    int id = js_surface(chemin);
    if (id < 0) return NULL;
    cairo_surface_t *s = malloc(sizeof *s);
    s->id = id; s->largeur = js_surface_l(id); s->hauteur = js_surface_h(id);
    return s;
}
cairo_status_t cairo_surface_status(cairo_surface_t *s) { return s ? CAIRO_STATUS_SUCCESS : CAIRO_STATUS_FILE_NOT_FOUND; }
int  cairo_image_surface_get_width (cairo_surface_t *s) { return s->largeur; }
int  cairo_image_surface_get_height(cairo_surface_t *s) { return s->hauteur; }
void cairo_surface_destroy(cairo_surface_t *s) { free(s); }
