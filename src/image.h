#ifndef IMAGE_H_INCLUDED
#define IMAGE_H_INCLUDED

#include <gtk/gtk.h>
#include "layout.h"

/* ── Valeurs par défaut ─────────────────────────────────────── */
#define IMAGE_LARGEUR_DEFAUT        200
#define IMAGE_HAUTEUR_DEFAUT        200
#define IMAGE_RAYON_DEFAUT            0
#define IMAGE_COULEUR_BORDURE      "#cccccc"
#define IMAGE_EPAISSEUR_BORDURE       1
#define IMAGE_COULEUR_PLACEHOLDER  "#ecf0f1"
#define IMAGE_TEXTE_PLACEHOLDER    "Image introuvable"

/* ============================================================
   Structure Image
   ============================================================ */
typedef struct {

    GtkWidget      *Widget;     /* GtkBox conteneur          */
    GtkWidget      *ImageGtk;   /* GtkDrawingArea Cairo      */
    GtkCssProvider *Css;

    gchar          *Id;
    gchar          *Chemin;

    gint            Largeur;
    gint            Hauteur;
    gboolean        ConserverRatio;

    gint            RayonBordure;
    gchar          *CouleurBordure;
    gint            EpaisseurBordure;

    gchar          *TextePlaceholder;
    gchar          *CouleurPlaceholder;

    Layout         *lay;

} Image;

/* ── Création / Destruction ─────────────────────────────────── */
Image* Creer_Image   (const gchar *id);
void   Construire_Image(Image *img);
void   Detruire_Image  (Image *img);

/* ── Chargement ─────────────────────────────────────────────── */
void Set_Image_Chemin (Image *img, const gchar *chemin);
void Recharger_Image  (Image *img);

/* ── Dimensions ─────────────────────────────────────────────── */
void Set_Image_Taille         (Image *img, gint largeur, gint hauteur);
void Set_Image_Conserver_Ratio(Image *img, gboolean conserver);

/* ── Style ──────────────────────────────────────────────────── */
void Set_Image_Rayon_Bordure    (Image *img, gint rayon);
void Set_Image_Couleur_Bordure  (Image *img, const gchar *couleur);
void Set_Image_Epaisseur_Bordure(Image *img, gint epaisseur);

/* ── Placeholder ────────────────────────────────────────────── */
void Set_Image_Placeholder(Image *img, const gchar *texte,
                                        const gchar *couleur_fond);

/* ── Intégration ────────────────────────────────────────────── */
void       Attacher_Image_Box(Image *img, GtkWidget *box);
GtkWidget* Get_Image_Widget  (Image *img);

/* ── Interaction utilisateur ────────────────────────────────── */
void Activer_Image_Dialogue  (Image *img);   /* clic → dialogue fichier  */
void Activer_Image_DragDrop  (Image *img);   /* glisser-deposer fichier  */

#endif /* IMAGE_H_INCLUDED */