/* ============================================================
   ui_loader.c — Construit l'interface GTK depuis un XmlNode*
   Utilise UNIQUEMENT les 22 widgets de la bibliothèque.
   ============================================================ */

#include "ui_loader.h"
#include "ui_callbacks.h"
#include "xmlvalidateur.h"
#include "actions.h"
#include "app.h"
#include "dialogbox.h"
#include "xmlparser.h"
#include "fenetre.h"
#include "box.h"
#include "Label.h"
#include "entryfield.h"
#include "button.h"
#include "checkbox.h"
#include "radio.h"
#include "textarea.h"
#include "textstyle.h"
#include "layout.h"
#include "HeaderBar.h"
#include "frame.h"
#include "scroll.h"
#include "toolbar.h"
#include "ProgressBar.h"
#include "table.h"
#include "menu.h"
#include "sousmenu.h"
#include "switch.h"
#include "image.h"
#include "searchbar.h"
#include "calendar.h"
#include "datepicker.h"
#include "dropbutton.h"

#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ============================================================
   Forward declaration
   ============================================================ */
static GtkWidget* _dispatch(const XmlNode *node);

/* ============================================================
   Bridge : adapte AppCallback(gpointer) → signal GTK "clicked"
   ============================================================ */
static void _bridge_clicked(GtkWidget *w, gpointer data)
{
    (void)w;
    AppCallback fn = (AppCallback)data;
    if (fn) fn(NULL);
}

/* ============================================================
   TextStyle — lit les attributs de style communs
   ============================================================ */
static TextStyle* _lire_textstyle(const XmlNode *node)
{
    TextStyle *ts = Init_TextStyle_Default();
    const char *v;
    if ((v = Xml_Get_Attr(node, "police")))   Set_TextStyle_Font(ts, v);
    if ((v = Xml_Get_Attr(node, "taille")))   Set_TextStyle_FontSize(ts, atoi(v));
    if ((v = Xml_Get_Attr(node, "couleur")))  Set_TextStyle_Color(ts, v);
    if (Xml_Attr_Bool(node, "gras"))          Set_TextStyle_Bold(ts, TRUE);
    if (Xml_Attr_Bool(node, "italique"))      Set_TextStyle_Italic(ts, TRUE);
    if (Xml_Attr_Bool(node, "souligne"))      Set_TextStyle_Underline(ts, TRUE);
    return ts;
}

/* ============================================================
   Layout — lit les attributs de mise en page communs
   ============================================================ */
static void _lire_layout(const XmlNode *node, Layout *lay)
{
    if (!lay) return;
    const char *v;

    /* --- Marges (aliases : margin_* et marge_*) --- */
    if (!(v = Xml_Get_Attr(node, "margin_top")))    v = Xml_Get_Attr(node, "marge_top");
    if (v) Set_Layout_MarginTop(lay, atoi(v));

    if (!(v = Xml_Get_Attr(node, "margin_bottom"))) v = Xml_Get_Attr(node, "marge_bottom");
    if (v) Set_Layout_MarginBottom(lay, atoi(v));

    if (!(v = Xml_Get_Attr(node, "margin_left")))   v = Xml_Get_Attr(node, "marge_left");
    if (v) Set_Layout_MarginLeft(lay, atoi(v));

    if (!(v = Xml_Get_Attr(node, "margin_right")))  v = Xml_Get_Attr(node, "marge_right");
    if (v) Set_Layout_MarginRight(lay, atoi(v));

    /* marge= applique la même valeur sur les 4 côtés */
    if ((v = Xml_Get_Attr(node, "marge"))) {
        int m = atoi(v);
        Set_Layout_MarginTop(lay, m); Set_Layout_MarginBottom(lay, m);
        Set_Layout_MarginLeft(lay, m); Set_Layout_MarginRight(lay, m);
    }

    /* --- Padding (aliases : padding_* et pad_*) --- */
    if (!(v = Xml_Get_Attr(node, "padding_top")))    v = Xml_Get_Attr(node, "pad_top");
    if (v) Set_Layout_PaddingTop(lay, atoi(v));

    if (!(v = Xml_Get_Attr(node, "padding_bottom"))) v = Xml_Get_Attr(node, "pad_bottom");
    if (v) Set_Layout_PaddingBottom(lay, atoi(v));

    if (!(v = Xml_Get_Attr(node, "padding_left")))   v = Xml_Get_Attr(node, "pad_left");
    if (v) Set_Layout_PaddingLeft(lay, atoi(v));

    if (!(v = Xml_Get_Attr(node, "padding_right")))  v = Xml_Get_Attr(node, "pad_right");
    if (v) Set_Layout_PaddingRight(lay, atoi(v));

    /* padding= applique la même valeur sur les 4 côtés */
    if ((v = Xml_Get_Attr(node, "padding"))) {
        int p = atoi(v);
        Set_Layout_PaddingTop(lay, p); Set_Layout_PaddingBottom(lay, p);
        Set_Layout_PaddingLeft(lay, p); Set_Layout_PaddingRight(lay, p);
    }

    /* --- Alignement horizontal : align= ou halign= --- */
    if (!(v = Xml_Get_Attr(node, "align"))) v = Xml_Get_Attr(node, "halign");
    if (v) {
        if      (strcmp(v,"debut")  ==0 || strcmp(v,"gauche")==0 || strcmp(v,"start")==0)
            Set_Layout_HAlign(lay, GTK_ALIGN_START);
        else if (strcmp(v,"centre")==0 || strcmp(v,"center")==0)
            Set_Layout_HAlign(lay, GTK_ALIGN_CENTER);
        else if (strcmp(v,"fin")   ==0 || strcmp(v,"droite")==0 || strcmp(v,"end")==0)
            Set_Layout_HAlign(lay, GTK_ALIGN_END);
        else if (strcmp(v,"remplir")==0 || strcmp(v,"fill") ==0)
            Set_Layout_HAlign(lay, GTK_ALIGN_FILL);
    }

    /* --- Alignement vertical : valign= --- */
    if ((v = Xml_Get_Attr(node, "valign"))) {
        if      (strcmp(v,"debut") ==0 || strcmp(v,"haut")  ==0 || strcmp(v,"start")==0)
            Set_Layout_VAlign(lay, GTK_ALIGN_START);
        else if (strcmp(v,"centre")==0 || strcmp(v,"center")==0)
            Set_Layout_VAlign(lay, GTK_ALIGN_CENTER);
        else if (strcmp(v,"fin")   ==0 || strcmp(v,"bas")   ==0 || strcmp(v,"end")==0)
            Set_Layout_VAlign(lay, GTK_ALIGN_END);
        else if (strcmp(v,"remplir")==0 || strcmp(v,"fill") ==0)
            Set_Layout_VAlign(lay, GTK_ALIGN_FILL);
    }
}

/* ============================================================
   _appliquer_layout_xml — lit le layout depuis le XML et
   l'applique immédiatement sur le GtkWidget cible.
   À appeler après Appliquer_XXX_Style(), sur n'importe quel
   widget qui possède un champ ->lay (ou directement sur widget).
   ============================================================ */
static void _appliquer_layout_xml(const XmlNode *node, Layout *lay, GtkWidget *widget)
{
    if (!node || !lay || !widget) return;
    _lire_layout(node, lay);
    Appliquer_Layout(lay, widget);
}

/* ============================================================
   01. LABEL
   XML : <label id="l1" texte="Bonjour" taille="14" gras="oui"
                couleur="#2c3e50" italique="oui" souligne="oui"
                wrap="oui" selectable="oui"/>
   ============================================================ */
static GtkWidget* _construire_label(const XmlNode *node)
{
    const char *texte = Xml_Get_Attr_Default(node, "texte", "");
    MonLabel *lbl = Creer_Label(texte);
    if (!lbl) return NULL;

    TextStyle *ts = _lire_textstyle(node);
    /* Fusionner ts dans lbl->style */
    if (ts->Font)    Set_TextStyle_Font(lbl->style, ts->Font);
    if (ts->FontSize > 0) Set_TextStyle_FontSize(lbl->style, ts->FontSize);
    if (ts->Color)   Set_TextStyle_Color(lbl->style, ts->Color);
    Set_TextStyle_Bold(lbl->style,      ts->Bold);
    Set_TextStyle_Italic(lbl->style,    ts->Italic);
    Set_TextStyle_Underline(lbl->style, ts->Underline);
    Detruire_TextStyle(ts);

    if (Xml_Attr_Bool(node, "wrap"))       Set_Label_Wrap(lbl, TRUE);
    /* B4 FIX : accepter "selectable" (anglais) ET "selectionnable" (français) */
    if (Xml_Attr_Bool(node, "selectable") || Xml_Attr_Bool(node, "selectionnable"))
        Set_Label_Selectable(lbl, TRUE);

    const char *just = Xml_Get_Attr(node, "justification");
    if (just) {
        if (strcmp(just,"centre") ==0) Set_Label_Justification(lbl, JUSTIFY_CENTRE);
        if (strcmp(just,"droite") ==0) Set_Label_Justification(lbl, JUSTIFY_DROITE);
        if (strcmp(just,"remplir")==0) Set_Label_Justification(lbl, JUSTIFY_REMPLIR);
    }
    Appliquer_Label_Style(lbl);

    /* Layout universel : margin_*, padding_*, align=, valign= */
    _appliquer_layout_xml(node, lbl->lay, lbl->Widget);

    /* largeur fixe optionnelle */
    int larg = Xml_Attr_Int(node, "largeur", -1);
    if (larg > 0) gtk_widget_set_size_request(lbl->Widget, larg, -1);

    return lbl->Widget;
}

/* ============================================================
   02. ENTRYFIELD
   XML : <entryfield id="ent_nom" placeholder="ex: Karim"
                     largeur="300" hauteur="36"
                     max_length="64" visible="oui" editable="oui"
                     border_size="2" border_radius="6"
                     border_color="#cccccc" bg_color="#ffffff"/>
   ============================================================ */
static GtkWidget* _construire_entryfield(const XmlNode *node)
{
    EntryField *ef = Creer_EntryField(Xml_Get_Attr_Default(node,"id","entry"));
    if (!ef) return NULL;

    const char *v;
    if ((v = Xml_Get_Attr(node, "placeholder")))  Set_EntryField_Placeholder(ef, v);
    if ((v = Xml_Get_Attr(node, "texte")))        Set_EntryField_Text(ef, v);
    if ((v = Xml_Get_Attr(node, "bg_color")))     Set_EntryField_BgColor(ef, v);

    int w = Xml_Attr_Int(node, "largeur", -1);
    int h = Xml_Attr_Int(node, "hauteur",  36);
    /* B6 FIX : accepter "max" et "max_length" */
    int m = Xml_Attr_Int(node, "max", 0);
    if (m == 0) m = Xml_Attr_Int(node, "max_length", 0);

    /* Par défaut GTK3 gtk_entry a hexpand=TRUE → s'étale sur toute la fenêtre.
       On bloque ce comportement :
         - expand="oui" ou largeur="max" → on laisse hexpand=TRUE libre
         - largeur=N  → taille fixe exacte, hexpand=FALSE
         - absent     → largeur par défaut 220px, hexpand=FALSE            */
    const char *larg_attr  = Xml_Get_Attr(node, "largeur");
    int expand_demande = Xml_Attr_Bool(node, "expand")
                      || (larg_attr && strcmp(larg_attr,"max")==0);

    if (expand_demande) {
        /* Champ pleine largeur explicitement demandé */
        gtk_widget_set_hexpand(ef->Widget, TRUE);
        gtk_widget_set_halign(ef->Widget, GTK_ALIGN_FILL);
        Set_EntryField_Size(ef, -1, h);
    } else if (w > 0) {
        /* Largeur fixe demandée */
        gtk_widget_set_hexpand(ef->Widget, FALSE);
        gtk_widget_set_halign(ef->Widget, GTK_ALIGN_START);
        Set_EntryField_Size(ef, w, h);
    } else {
        /* Aucune largeur précisée → 220px par défaut, pas d'expansion */
        gtk_widget_set_hexpand(ef->Widget, FALSE);
        gtk_widget_set_halign(ef->Widget, GTK_ALIGN_START);
        Set_EntryField_Size(ef, 220, h);
    }
    if (m > 0) Set_EntryField_MaxLength(ef, m);

    /* FIX : si visible="non" → masquer (INVISIBLE), sinon visible par défaut */
    if (Xml_Get_Attr(node, "visible") && !Xml_Attr_Bool(node, "visible"))
        Set_EntryField_Visible(ef, INVISIBLE);
    if (!Xml_Attr_Bool(node, "editable") && Xml_Get_Attr(node,"editable"))
        Set_EntryField_Editable(ef, LECTURE_SEULE);

    int bs = Xml_Attr_Int(node, "border_size",   0);
    int br = Xml_Attr_Int(node, "border_radius",  0);
    if (!(v = Xml_Get_Attr(node, "border_color"))) v = Xml_Get_Attr(node,"couleur_bordure");
    if (v && (bs > 0 || br > 0))
        Set_EntryField_Border(ef, bs ? bs : 1, br, v);

    const char *masque = Xml_Get_Attr(node, "masque");
    if (masque != NULL && strcmp(masque, "oui") == 0) {
        /* Cache le texte (ex: mot de passe, CNSS, RIB) */
        gtk_entry_set_visibility(GTK_ENTRY(ef->Widget), FALSE);
    } else {
        /* Force l'affichage du texte normal pour tous les autres champs */
        gtk_entry_set_visibility(GTK_ENTRY(ef->Widget), TRUE);
    }

    /* Layout universel */
    _appliquer_layout_xml(node, ef->lay, ef->Widget);

    return ef->Widget;
}

/* ============================================================
   03. BOUTON
   XML : <bouton id="btn_ok" label="Valider"
                 bg_color="#3498db" border_color="#2980b9"
                 border_radius="6" largeur="120" hauteur="36"
                 couleur_texte="#ffffff" gras="oui"
                 action="mon_callback"/>
   ============================================================ */
static GtkWidget* _construire_bouton(const XmlNode *node)
{
    const char *id    = Xml_Get_Attr_Default(node, "id",    "btn");
    const char *label = Xml_Get_Attr_Default(node, "label", "");
    Button *btn = Creer_Button(id, label);
    if (!btn) return NULL;

    const char *v;
    if ((v = Xml_Get_Attr(node, "bg_color")))     Set_Button_BgColor(btn, v);
    if ((v = Xml_Get_Attr(node, "border_color"))) Set_Button_BorderColor(btn, v);
    if ((v = Xml_Get_Attr(node, "couleur_texte")))Set_TextStyle_Color(btn->text, v);

    int br = Xml_Attr_Int(node, "border_radius",  6);
    int bs = Xml_Attr_Int(node, "border_size",    1);
    int w  = Xml_Attr_Int(node, "largeur",      BTN_WIDTH_DEFAULT);
    int h  = Xml_Attr_Int(node, "hauteur",      BTN_HEIGHT_DEFAULT);
    Set_Button_BorderRadius(btn, br);
    Set_Button_BorderSize(btn, bs);
    Set_Button_Size(btn, w, h);
    if (Xml_Attr_Bool(node, "gras")) Set_TextStyle_Bold(btn->text, TRUE);

    /* image_fond= OU background= */
    if (!(v = Xml_Get_Attr(node,"image_fond"))) v = Xml_Get_Attr(node,"background");
    if (v) Set_Button_Background(btn, v);
    /* couleur_fond= alias bg_color= */
    if (!Xml_Get_Attr(node,"bg_color") && (v = Xml_Get_Attr(node,"couleur_fond")))
        Set_Button_BgColor(btn, v);
    /* texte= alias label= */
    if (!Xml_Get_Attr(node,"label") && (v = Xml_Get_Attr(node,"texte")))
        Set_Button_Label(btn, v);
    /* taille= */
    if ((v = Xml_Get_Attr(node,"taille"))) Set_TextStyle_FontSize(btn->text, atoi(v));
    /* AJOUT : désactiver le bouton */
    if (Xml_Get_Attr(node, "sensible") && !Xml_Attr_Bool(node, "sensible"))
        Set_Button_Sensible(btn, FALSE);

    Appliquer_Button_Style(btn);
    Afficher_Button(btn);

    /* Connecter le callback */
    const char *act = Xml_Get_Attr(node, "action");
    if (act) {
        AppCallback fn = CB_Resoudre(act);
        if (fn)
            g_signal_connect(btn->Widget, "clicked",
                             G_CALLBACK(_bridge_clicked), (gpointer)fn);
        else
            fprintf(stderr, "[ui_loader] callback '%s' non enregistre\n", act);
    }
    /* Layout universel */
    _appliquer_layout_xml(node, btn->lay, btn->Widget);
    return btn->Widget;
}

/* ============================================================
   04. CHECKBOX
   XML : <checkbox id="cb_sql" label="SQL"
                   actif="oui" bg_color="#fff" couleur_label="#000"/>
   ============================================================ */
static GtkWidget* _construire_checkbox(const XmlNode *node)
{
    CheckBox *cb = Creer_CheckBox(
        Xml_Get_Attr_Default(node,"id","cb"),
        Xml_Get_Attr_Default(node,"label",""));
    if (!cb) return NULL;

    const char *v;
    if (Xml_Attr_Bool(node,"actif"))               Set_CheckBox_Active(cb, TRUE);
    if ((v = Xml_Get_Attr(node,"bg_color")))       Set_CheckBox_BgColor(cb, v);
    if ((v = Xml_Get_Attr(node,"couleur_label")))  Set_CheckBox_LabelColor(cb, v);
    Appliquer_CheckBox_Style(cb);
    /* Layout universel */
    _appliquer_layout_xml(node, cb->lay, cb->Widget);
    return cb->Widget;
}

/* ============================================================
   05. GROUPE RADIO
   XML :
     <groupe_radio id="gr_contrat" defaut="CDI">
       <radio id="CDI"  label="CDI"/>
       <radio id="CDD"  label="CDD"/>
     </groupe_radio>
   ============================================================ */
static GtkWidget* _construire_groupe_radio(const XmlNode *node)
{
    /* B7 FIX : lire orientation et espacement depuis le XML */
    const char *orient_s = Xml_Get_Attr_Default(node, "orientation", "horiz");
    GtkOrientation orient;
    if (strcmp(orient_s,"vert")==0 || strcmp(orient_s,"vertical")==0)
        orient = ORIENT_VERT;
    else
        orient = ORIENT_HORIZ;
    int spacing = Xml_Attr_Int(node, "espacement", 10);
    if (spacing == 0) spacing = Xml_Attr_Int(node, "spacing", 10);

    Box *hbox = Creer_Box(
        Xml_Get_Attr_Default(node,"id","gr"),
        orient, spacing);
    if (!hbox) return NULL;

    // ✅ NOUVEAU CODE
GroupeRadio *groupe = Creer_Groupe_Radio(
    Xml_Get_Attr_Default(node, "id", "gr"));
const char *defaut  = Xml_Get_Attr(node, "defaut");

for (int i = 0; i < node->nb_enfants; i++) {
    const XmlNode *e = node->enfants[i];
    if (strcmp(e->tag,"radio") != 0) continue;
    RadioButton *rb = Creer_RadioButton(
        Xml_Get_Attr_Default(e,"id","r"),
        Xml_Get_Attr_Default(e,"label",""));
    if (!rb) continue;
    { const char *rc = Xml_Get_Attr(e,"couleur_label");
      if (rc) Set_RadioButton_LabelColor(rb, rc); }
    { const char *rbg = Xml_Get_Attr(e,"bg_color");
      if (rbg) Set_RadioButton_BgColor(rb, rbg); }
    Ajouter_RadioButton(groupe, rb);
    Appliquer_RadioButton_Style(rb);
    Ajouter_Box(hbox, rb->Widget);
}

if (defaut && groupe) {
    RadioButton *rb = Get_Radio_Par_Id(groupe, defaut);  // ← nouvelle fonction
    if (rb) Set_RadioButton_Active(rb, TRUE);
}
    Appliquer_Box_Style(hbox);
    return Get_Box_Container(hbox);
}

/* ============================================================
   06. GROUPE CHECKBOX
   XML :
     <groupe_checkbox id="gc_comp">
       <checkbox id="Python" label="Python"/>
       <checkbox id="SQL"    label="SQL"/>
     </groupe_checkbox>
   ============================================================ */
static GtkWidget* _construire_groupe_checkbox(const XmlNode *node)
{
    /* B7 FIX : lire orientation et espacement depuis le XML */
    const char *orient_s = Xml_Get_Attr_Default(node, "orientation", "horiz");
    GtkOrientation orient;
    if (strcmp(orient_s,"vert")==0 || strcmp(orient_s,"vertical")==0)
        orient = ORIENT_VERT;
    else
        orient = ORIENT_HORIZ;
    int spacing = Xml_Attr_Int(node, "espacement", 10);
    if (spacing == 0) spacing = Xml_Attr_Int(node, "spacing", 10);

    Box *hbox = Creer_Box(
        Xml_Get_Attr_Default(node,"id","gc"),
        orient, spacing);
    if (!hbox) return NULL;

    for (int i = 0; i < node->nb_enfants; i++) {
        const XmlNode *e = node->enfants[i];
        if (strcmp(e->tag,"checkbox") != 0) continue;
        GtkWidget *w = _construire_checkbox(e);
        if (w) Ajouter_Box(hbox, w);
    }
    Appliquer_Box_Style(hbox);
    return Get_Box_Container(hbox);
}

/* ============================================================
   07. TEXTAREA
   XML : <textarea id="ta1" editable="oui" wrap="oui"
                   hauteur="200" bg_color="#fdfefe"
                   border_size="1" border_radius="6"
                   border_color="#bdc3c7" expand="oui"
                   texte="Contenu initial"/>
   ============================================================ */
static GtkWidget* _construire_textarea(const XmlNode *node)
{
    TextArea *ta = Creer_TextArea(Xml_Get_Attr_Default(node,"id","ta"));
    if (!ta) return NULL;

    int w = Xml_Attr_Int(node, "largeur", -1);
    int h = Xml_Attr_Int(node, "hauteur", 200);

    Set_TextArea_Editable(ta,
        Xml_Attr_Bool(node,"editable") ? MODIFIABLE : LECTURE_SEULE);
    Set_TextArea_WrapMode(ta,
        Xml_Attr_Bool(node,"wrap") ? WRAP : NO_WRAP);

    const char *v;
    if ((v = Xml_Get_Attr(node,"bg_color"))) Set_TextArea_BgColor(ta, v);

    int bs = Xml_Attr_Int(node,"border_size",   0);
    int br = Xml_Attr_Int(node,"border_radius",  0);
    if (!(v = Xml_Get_Attr(node,"border_color"))) v = Xml_Get_Attr(node,"couleur_bordure");
    if (v && (bs>0||br>0))
        Set_TextArea_Border(ta, bs?bs:1, br, v);

    if ((v = Xml_Get_Attr(node,"texte"))) Set_TextArea_Text(ta, v);

    GtkWidget *sc = ta->ScrolledWin;

    /* Même logique que entryfield : bloquer l'expansion par défaut */
    const char *larg_attr = Xml_Get_Attr(node, "largeur");
    int expand_demande = Xml_Attr_Bool(node, "expand")
                      || (larg_attr && strcmp(larg_attr,"max")==0);

    if (expand_demande) {
        /* Pleine largeur et hauteur expandable */
        gtk_widget_set_hexpand(sc, TRUE);
        gtk_widget_set_vexpand(sc, TRUE);
        gtk_widget_set_halign(sc, GTK_ALIGN_FILL);
        Set_TextArea_Size(ta, -1, h);
    } else if (w > 0) {
        /* Largeur fixe demandée */
        gtk_widget_set_hexpand(sc, FALSE);
        gtk_widget_set_vexpand(sc, FALSE);
        gtk_widget_set_halign(sc, GTK_ALIGN_START);
        Set_TextArea_Size(ta, w, h);
    } else {
        /* Aucune largeur → 300px par défaut, hauteur fixe */
        gtk_widget_set_hexpand(sc, FALSE);
        gtk_widget_set_vexpand(sc, FALSE);
        gtk_widget_set_halign(sc, GTK_ALIGN_START);
        Set_TextArea_Size(ta, 300, h);
    }
    Appliquer_TextArea_Style(ta);
    /* Layout universel (appliqué sur le ScrolledWin) */
    _appliquer_layout_xml(node, ta->lay, ta->ScrolledWin);
    return sc;
}

/* ============================================================
   08. PROGRESSBAR
   XML : <progressbar id="pb1" valeur="0.73"
                      largeur="400" hauteur="24"
                      couleur_barre="#3498db" couleur_fond="#dfe6e9"
                      texte="73%" afficher_texte="oui"/>
   ============================================================ */
static GtkWidget* _construire_progressbar(const XmlNode *node)
{
    ProgressBar *pb = Creer_ProgressBar(
        Xml_Get_Attr_Default(node,"id","pb"));
    if (!pb) return NULL;

    /* AJOUT : type configurable (horizontal par défaut) */
    const char *type_s = Xml_Get_Attr_Default(node,"type","horizontal");
    ProgressBarType pb_type = PROGRESSBAR_HORIZONTAL;
    if (strcmp(type_s,"vertical")==0) pb_type = PROGRESSBAR_VERTICAL;
    if (strcmp(type_s,"pulse")   ==0) pb_type = PROGRESSBAR_PULSE;
    Set_ProgressBar_Type(pb, pb_type);
    Set_ProgressBar_Size(pb,
        Xml_Attr_Int(node,"largeur", 400),
        Xml_Attr_Int(node,"hauteur",  24));

    const char *v;
    double val = 0.0;
    if ((v = Xml_Get_Attr(node,"valeur"))) val = atof(v);
    Set_ProgressBar_Value(pb, val);

    if (Xml_Attr_Bool(node,"afficher_texte")) {
        Set_ProgressBar_ShowText(pb, TRUE);
        if ((v = Xml_Get_Attr(node,"texte"))) Set_ProgressBar_Text(pb, v);
    }

    const char *cb = Xml_Get_Attr(node,"couleur_barre");
    const char *cf = Xml_Get_Attr(node,"couleur_fond");
    if (cb || cf)
        Set_ProgressBar_Color(pb,
            cb ? cb : "#3498db",
            cf ? cf : "#dfe6e9");

    Appliquer_ProgressBar_Style(pb);
    return pb->Widget;
}

/* ============================================================
   09. SWITCH
   XML : <switch id="sw1" label="Dark mode"
                 label_position="droite" actif="oui"
                 couleur_on="#2c3e50" largeur="60" hauteur="28"
                 action="theme_basculer"/>
   ============================================================ */
static GtkWidget* _construire_switch(const XmlNode *node)
{
    SwitchButton *sw = Creer_SwitchButton(
        Xml_Get_Attr_Default(node,"id","sw"));
    if (!sw) return NULL;

    const char *label = Xml_Get_Attr(node,"label");
    if (label) {
        const char *lpos  = Xml_Get_Attr_Default(node,"label_position","droite");
        SwitchLabelPos pos = SWITCH_LABEL_DROITE;
        if (strcmp(lpos,"gauche")==0) pos = SWITCH_LABEL_GAUCHE;
        if (strcmp(lpos,"aucun") ==0) pos = SWITCH_LABEL_AUCUN;
        Set_SwitchButton_Label(sw, label, pos);
    }

    Set_SwitchButton_Actif(sw, Xml_Attr_Bool(node,"actif"));

    int larg = Xml_Attr_Int(node,"largeur", SWITCH_LARGEUR_DEFAUT);
    int haut = Xml_Attr_Int(node,"hauteur", SWITCH_HAUTEUR_DEFAUT);
    Set_SwitchButton_Taille(sw, larg, haut);

    const char *v;
    if ((v = Xml_Get_Attr(node,"couleur_on")))    Set_SwitchButton_CouleurOn(sw, v);
    if ((v = Xml_Get_Attr(node,"couleur_off")))   Set_SwitchButton_CouleurOff(sw, v);
    if ((v = Xml_Get_Attr(node,"couleur_label"))) Set_SwitchButton_CouleurLabel(sw, v);

    /* action déclenchée au changement d'état */
    if ((v = Xml_Get_Attr(node,"action"))) Set_SwitchButton_Action(sw, v);

    Construire_SwitchButton(sw);
    return sw->Widget;
}

/* ============================================================
   10. IMAGE
   XML : <image id="img1" largeur="120" hauteur="140"
                rayon_bordure="8" couleur_bordure="#3498db"
                epaisseur_bordure="2"
                placeholder_texte="Cliquer pour ajouter"
                placeholder_couleur="#ecf0f1"
                dialogue="oui" dragdrop="oui"/>
   ============================================================ */
static GtkWidget* _construire_image(const XmlNode *node)
{
    Image *img = Creer_Image(Xml_Get_Attr_Default(node,"id","img"));
    if (!img) return NULL;

    Set_Image_Taille(img,
        Xml_Attr_Int(node,"largeur", IMAGE_LARGEUR_DEFAUT),
        Xml_Attr_Int(node,"hauteur", IMAGE_HAUTEUR_DEFAUT));

    int r = Xml_Attr_Int(node,"rayon_bordure",     0);
    int e = Xml_Attr_Int(node,"epaisseur_bordure",  1);
    if (r > 0) Set_Image_Rayon_Bordure(img, r);
    Set_Image_Epaisseur_Bordure(img, e);

    const char *v;
    if ((v = Xml_Get_Attr(node,"couleur_bordure"))) Set_Image_Couleur_Bordure(img, v);
    /* chemin= OU fichier= OU src= */
    if (!(v = Xml_Get_Attr(node,"chemin")))
        v = Xml_Get_Attr(node,"fichier");
    if (!v) v = Xml_Get_Attr(node,"src");
    if (v) Set_Image_Chemin(img, v);

    const char *pt = Xml_Get_Attr(node,"placeholder_texte");
    const char *pc = Xml_Get_Attr(node,"placeholder_couleur");
    if (pt || pc)
        Set_Image_Placeholder(img, pt ? pt : "Image", pc ? pc : "#ecf0f1");

    /* Conserver_ratio : seulement si explicitement mis à "non" */
    const char *ratio_attr = Xml_Get_Attr(node,"conserver_ratio");
    if (ratio_attr) Set_Image_Conserver_Ratio(img, Xml_Attr_Bool(node,"conserver_ratio"));
    Construire_Image(img);
    if (Xml_Attr_Bool(node,"dialogue")) Activer_Image_Dialogue(img);
    if (Xml_Attr_Bool(node,"dragdrop")) Activer_Image_DragDrop(img);
    return Get_Image_Widget(img);
}

/* ============================================================
   11. SEARCHBAR
   XML : <searchbar id="sb1" placeholder="Rechercher..."
                    largeur="350" hauteur="36"
                    couleur_fond="#fff" couleur_texte="#222"
                    couleur_bordure="#3498db" rayon_bordure="6"/>
   ============================================================ */
static GtkWidget* _construire_searchbar(const XmlNode *node)
{
    SearchBar *sb = Creer_SearchBar(
        Xml_Get_Attr_Default(node,"id","sb"));
    if (!sb) return NULL;

    const char *v;
    if ((v = Xml_Get_Attr(node,"placeholder")))    Set_SearchBar_Placeholder(sb, v);
    if ((v = Xml_Get_Attr(node,"couleur_fond")))   Set_SearchBar_CouleurFond(sb, v);
    if ((v = Xml_Get_Attr(node,"couleur_texte")))  Set_SearchBar_CouleurTexte(sb, v);
    if ((v = Xml_Get_Attr(node,"couleur_bordure")))Set_SearchBar_CouleurBordure(sb, v);

    Set_SearchBar_Taille(sb,
        Xml_Attr_Int(node,"largeur", SEARCH_LARGEUR_DEFAUT),
        Xml_Attr_Int(node,"hauteur", SEARCH_HAUTEUR_DEFAUT));
    Set_SearchBar_RayonBordure(sb, Xml_Attr_Int(node,"rayon_bordure", SEARCH_RAYON_DEFAUT));

    Construire_SearchBar(sb);
    return sb->Widget;
}

/* ============================================================
   12. CALENDAR
   XML : <calendar id="cal1"
                   cible_entry="ent_date"
                   cible_label="lbl_date"/>
   Lie automatiquement à un EntryField par son id GTK name.
   ============================================================ */
static GtkWidget* _construire_calendar(const XmlNode *node)
{
    /* Creer_Calendar_Integre avec parent=NULL :
       le calendrier est construit en mode intégré mais sans
       être attaché à un conteneur — c'est UI_Construire qui
       l'ajoutera via Ajouter_Widget_Fenetre.               */
    Calendar *cal = Creer_Calendar_Integre(NULL, NULL, NULL);
    if (!cal) return NULL;

    /* Taille depuis le XML.
       Par défaut : 500×400 (taille raisonnable, non plein écran).
       expand="oui" → pleine largeur et hauteur.                  */
    int larg = Xml_Attr_Int(node, "largeur", 0);
    int haut = Xml_Attr_Int(node, "hauteur", 0);
    int expand_cal = Xml_Attr_Bool(node, "expand");

    if (expand_cal) {
        gtk_widget_set_hexpand(cal->Widget, TRUE);
        gtk_widget_set_vexpand(cal->Widget, TRUE);
        gtk_widget_set_halign(cal->Widget, GTK_ALIGN_FILL);
        gtk_widget_set_valign(cal->Widget, GTK_ALIGN_FILL);
        Calendar_Set_Size(cal,
            larg > 0 ? larg : CALENDAR_LARGEUR_DEFAUT,
            haut > 0 ? haut : CALENDAR_HAUTEUR_DEFAUT);
    } else {
        /* Taille fixe : utiliser les valeurs demandées ou un défaut raisonnable */
        int w_cal = larg > 0 ? larg : 500;
        int h_cal = haut > 0 ? haut : 400;
        gtk_widget_set_hexpand(cal->Widget, FALSE);
        gtk_widget_set_vexpand(cal->Widget, FALSE);
        gtk_widget_set_halign(cal->Widget, GTK_ALIGN_START);
        gtk_widget_set_valign(cal->Widget, GTK_ALIGN_START);
        Calendar_Set_Size(cal, w_cal, h_cal);
    }

    /* Mois/année de départ si précisés */
    int mois  = Xml_Attr_Int(node, "mois",  cal->AujourdM);
    int annee = Xml_Attr_Int(node, "annee", cal->AujourdY);
    if (mois != cal->AujourdM || annee != cal->AujourdY)
        Afficher_Calendar(cal, mois, annee);

    gtk_widget_show_all(cal->Widget);
    return cal->Widget;
}

/* ============================================================
   13. FRAME
   XML : <frame id="fr1" titre="Mon cadre"
                bg_color="#fff" border_width="2"
                border_radius="6" border_color="#ccc"
                label_align="gauche">
           ... un seul enfant ...
         </frame>
   ============================================================ */
static GtkWidget* _construire_frame(const XmlNode *node)
{
    Frame *fr = Creer_Frame(
        Xml_Get_Attr_Default(node,"id","fr"),
        Xml_Get_Attr_Default(node,"titre",""));
    if (!fr) return NULL;

    const char *v;
    /* bg_color= OU couleur_fond= */
    if (!(v = Xml_Get_Attr(node,"bg_color"))) v = Xml_Get_Attr(node,"couleur_fond");
    if (v) Set_Frame_BgColor(fr, v);

    int bw = Xml_Attr_Int(node,"border_width", 0);
    if (bw == 0) bw = Xml_Attr_Int(node,"bordure", 0);
    int br = Xml_Attr_Int(node,"border_radius", 0);
    if (br == 0) br = Xml_Attr_Int(node,"bordure_rayon", 0);
    if (!(v = Xml_Get_Attr(node,"border_color"))) v = Xml_Get_Attr(node,"couleur_bordure");
    if (v && (bw>0||br>0))
        Set_Frame_Border(fr, bw?bw:1, br, v);

    /* label_align= OU align_titre= */
    const char *la = Xml_Get_Attr(node,"label_align");
    if (!la) la = Xml_Get_Attr(node,"align_titre");
    if (la) {
        if (strcmp(la,"gauche")==0) Set_Frame_Label_Align(fr, GTK_ALIGN_START);
        if (strcmp(la,"centre")==0) Set_Frame_Label_Align(fr, GTK_ALIGN_CENTER);
        if (strcmp(la,"droite")==0) Set_Frame_Label_Align(fr, GTK_ALIGN_END);
    }

    if ((v = Xml_Get_Attr(node,"largeur"))) {
        int w = atoi(v);
        int h = Xml_Attr_Int(node,"hauteur",-1);
        Set_Frame_Size(fr, w, h);
    }

    /* AJOUT : frame scrollable */
    if (Xml_Attr_Bool(node,"scrollable")) Set_Frame_Scrollable(fr, TRUE);

    /* Premier enfant → contenu du frame */
    if (node->nb_enfants > 0) {
        GtkWidget *enfant = _dispatch(node->enfants[0]);
        if (enfant) Set_Frame_Child(fr, enfant);
    }
    Appliquer_Frame_Style(fr);
    /* Layout universel */
    _appliquer_layout_xml(node, fr->lay, Get_Frame_Container(fr));
    return Get_Frame_Container(fr);
}

/* ============================================================
   14. SCROLL
   XML : <scroll id="sc1" largeur="-1" hauteur="400"
                 politique_h="auto" politique_v="auto">
           ... enfant unique ...
         </scroll>
   ============================================================ */
static GtkWidget* _construire_scroll(const XmlNode *node)
{
    Scroll *sc = Creer_Scroll(
        Xml_Get_Attr_Default(node,"id","sc"));
    if (!sc) return NULL;

    const char *ph = Xml_Get_Attr_Default(node,"politique_h","auto");
    const char *pv = Xml_Get_Attr_Default(node,"politique_v","auto");

    GtkPolicyType polh = SCROLL_AUTO, polv = SCROLL_AUTO;
    if (strcmp(ph,"jamais")   ==0) polh = SCROLL_JAMAIS;
    if (strcmp(ph,"toujours") ==0) polh = SCROLL_TOUJOURS;
    if (strcmp(pv,"jamais")   ==0) polv = SCROLL_JAMAIS;
    if (strcmp(pv,"toujours") ==0) polv = SCROLL_TOUJOURS;
    Set_Scroll_Policy(sc, polh, polv);

    /* Hauteur : si non definie ou -1, le scroll s'adapte au contenu */
    int w = Xml_Attr_Int(node,"largeur",-1);
    int h = Xml_Attr_Int(node,"hauteur",-1);
    if (w > 0 || h > 0) Set_Scroll_Size(sc, w, h);

    /* Construire TOUS les enfants dans une box interne */
    if (node->nb_enfants > 0) {
        if (node->nb_enfants == 1) {
            GtkWidget *enfant = _dispatch(node->enfants[0]);
            if (enfant) Ajouter_Scroll(sc, enfant);
        } else {
            /* Plusieurs enfants → les empiler dans une box */
            GtkWidget *inner = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
            gtk_widget_set_hexpand(inner, TRUE);
            for (int i = 0; i < node->nb_enfants; i++) {
                GtkWidget *w2 = _dispatch(node->enfants[i]);
                if (w2) gtk_box_pack_start(GTK_BOX(inner), w2, FALSE, FALSE, 0);
            }
            Ajouter_Scroll(sc, inner);
        }
    }
    Appliquer_Scroll_Style(sc);

    GtkWidget *w_sc = Get_Scroll_Widget(sc);
    gtk_widget_set_hexpand(w_sc, TRUE);
    gtk_widget_set_halign(w_sc, GTK_ALIGN_FILL);

    /* vexpand seulement si demande explicitement */
    if (Xml_Attr_Bool(node,"expand")) {
        gtk_widget_set_vexpand(w_sc, TRUE);
        gtk_widget_set_valign(w_sc, GTK_ALIGN_FILL);
    }

    /* Layout universel */
    _appliquer_layout_xml(node, sc->lay, w_sc);
    return w_sc;
}

/* ============================================================
   15. TOOLBAR
   XML :
     <toolbar id="tb1" lier_textarea="ta_id">
       <tb_bouton type="nouveau"/>
       <tb_bouton type="ouvrir"/>
       <tb_bouton type="sauver"/>
       <tb_bouton type="imprimer"/>
       <tb_bouton type="chercher"/>
       <tb_bouton type="quitter"/>
       <tb_sep/>
     </toolbar>
   ============================================================ */
static GtkWidget* _construire_toolbar(const XmlNode *node)
{
    Toolbar *tb = Creer_Toolbar(
        Xml_Get_Attr_Default(node,"id","tb"));
    if (!tb) return NULL;

    /* AJOUT : couleur de fond et orientation */
    const char *bg = Xml_Get_Attr(node,"bg_color");
    if (bg) Set_Toolbar_BgColor(tb, bg);

    const char *orient = Xml_Get_Attr(node,"orientation");
    if (orient) {
        if (strcmp(orient,"vert")==0 || strcmp(orient,"vertical")==0 || strcmp(orient,"1")==0)
            Set_Toolbar_Orientation(tb, TOOLBAR_VERT);
        else
            Set_Toolbar_Orientation(tb, TOOLBAR_HORIZ);
    }

    for (int i = 0; i < node->nb_enfants; i++) {
        const XmlNode *e = node->enfants[i];

        /* Accepter "separateur" OU "tb_sep" */
        if (strcmp(e->tag, "separateur") == 0 || strcmp(e->tag, "tb_sep") == 0) {
            Toolbar_Ajouter_Separateur(tb);
        }
        /* Accepter "bouton" OU "tb_bouton" */
        else if (strcmp(e->tag, "bouton") == 0 || strcmp(e->tag, "tb_bouton") == 0) {
            const char *type = Xml_Get_Attr_Default(e, "type", "");
            if      (strcmp(type,"nouveau")  ==0) Toolbar_Ajouter_Nouveau(tb);
            else if (strcmp(type,"ouvrir")   ==0) Toolbar_Ajouter_Ouvrir(tb);
            else if (strcmp(type,"sauver")   ==0) Toolbar_Ajouter_Sauver(tb);
            else if (strcmp(type,"imprimer") ==0) Toolbar_Ajouter_Imprimer(tb);
            else if (strcmp(type,"chercher") ==0) Toolbar_Ajouter_Chercher(tb);
            else if (strcmp(type,"quitter")  ==0) Toolbar_Ajouter_Quitter(tb);
        }
    }
    gtk_widget_set_hexpand(tb->Widget, TRUE);
    gtk_widget_set_halign(tb->Widget, GTK_ALIGN_FILL);
    Appliquer_Toolbar_Style(tb);
    return Get_Toolbar_Widget(tb);
}

/* ============================================================
   16. TABLE
   XML :
     <table id="tbl1" hauteur="300">
       <colonnes>
         <colonne titre="Nom"   type="texte"/>
         <colonne titre="Email" type="texte"/>
       </colonnes>
       <crud ajouter="oui" modifier="oui" supprimer="oui" vider="oui"/>
       <donnees>
         <ligne c1="Alice" c2="alice@ex.com"/>
         <ligne c1="Bob"   c2="bob@ex.com"/>
       </donnees>
     </table>
   ============================================================ */
static GtkWidget* _construire_table(const XmlNode *node)
{
    Table *tbl = Creer_Table(Xml_Get_Attr_Default(node,"id","tbl"));
    if (!tbl) return NULL;

    int nb_cols = 0;

    /* Colonnes */
    const XmlNode *cols = Xml_Get_Enfant(node,"colonnes");
    if (cols) {
        for (int i = 0; i < cols->nb_enfants; i++) {
            const XmlNode *c = cols->enfants[i];
            if (strcmp(c->tag,"colonne")!=0) continue;
            const char *titre = Xml_Get_Attr_Default(c,"titre","Col");
            const char *type  = Xml_Get_Attr_Default(c,"type","texte");
            ColType ct = COL_TEXT;
            if (strcmp(type,"editable")==0) ct = COL_EDIT;
            if (strcmp(type,"checkbox")==0) ct = COL_CHECK;
            if (strcmp(type,"icone")   ==0) ct = COL_ICON;
            Ajouter_Colonne(tbl, titre, ct);
            nb_cols++;
        }
    }

    /* CRUD */
    const XmlNode *crud = Xml_Get_Enfant(node,"crud");
    if (crud)
        Afficher_Barre_Actions(tbl,
            Xml_Attr_Bool(crud,"ajouter"),
            Xml_Attr_Bool(crud,"modifier"),
            Xml_Attr_Bool(crud,"supprimer"),
            Xml_Attr_Bool(crud,"vider"));

    Construire_Table(tbl);

    /* Données */
    const XmlNode *donnees = Xml_Get_Enfant(node,"donnees");
    if (donnees) {
        for (int i = 0; i < donnees->nb_enfants; i++) {
            const XmlNode *l = donnees->enfants[i];
            if (strcmp(l->tag,"ligne")!=0) continue;
            TableRow r;
            memset(&r, 0, sizeof(r));
            char attr[4];
            for (int j=0; j<nb_cols && j<64; j++) {
                snprintf(attr, sizeof(attr), "c%d", j+1);
                r.cellules[j] = Xml_Get_Attr_Default(l, attr, "");
            }
            Ajouter_Ligne(tbl, &r);
        }
    }

    /* Envelopper dans un Scroll */
    Scroll *sc = Creer_Scroll("sc_tbl");
    Set_Scroll_Policy(sc, SCROLL_AUTO, SCROLL_AUTO);
    int h = Xml_Attr_Int(node,"hauteur", 300);
    Set_Scroll_Size(sc, -1, h);
    Ajouter_Scroll(sc, Get_Table_Widget(tbl));
    Appliquer_Scroll_Style(sc);
    return Get_Scroll_Widget(sc);
}

/* ============================================================
   17. MENU + SOUSMENU
   XML :
     <menu id="menu1" fond="#2c3e50" couleur_texte="#ecf0f1"
           couleur_survol="#3498db" couleur_actif="#1abc9c">
       <sousmenu id="sm1" titre="Employes">
         <item id="it1" label="Liste" action="nav_employes"/>
         <item id="it2" label="Nouveau" action="nav_formulaire"/>
         <separateur/>
       </sousmenu>
     </menu>
   ============================================================ */
static SousMenu* _construire_sousmenu(const XmlNode *node)
{
    SousMenu *sm = Creer_SousMenu(
        Xml_Get_Attr_Default(node, "id", "sm"),
        Xml_Get_Attr_Default(node, "titre", ""));
    if (!sm) return NULL;

    const char *v;
    if ((v = Xml_Get_Attr(node, "fond")))           Set_SousMenu_CouleurFond(sm, v);
    if ((v = Xml_Get_Attr(node, "couleur_texte")))  Set_SousMenu_CouleurTexte(sm, v);
    if ((v = Xml_Get_Attr(node, "couleur_survol"))) Set_SousMenu_CouleurSurvol(sm, v);

    const char *dir = Xml_Get_Attr(node, "direction");
    if (dir) {
        if      (strcmp(dir, "gauche") == 0) Set_SousMenu_Direction(sm, SOUSMENU_VERS_GAUCHE);
        else if (strcmp(dir, "droite") == 0) Set_SousMenu_Direction(sm, SOUSMENU_VERS_DROITE);
        else if (strcmp(dir, "haut")   == 0) Set_SousMenu_Direction(sm, SOUSMENU_VERS_HAUT);
        else                                 Set_SousMenu_Direction(sm, SOUSMENU_VERS_BAS);
    }

    /* ── Mode d'affichage des items : mode="horiz" | "vert" ── */
    /* IMPORTANT : doit être lu AVANT Ajouter_Item_SousMenu()   */
    const char *mode_s = Xml_Get_Attr(node, "mode");
    if (mode_s) {
        if (strcmp(mode_s, "horiz") == 0 || strcmp(mode_s, "horizontal") == 0)
            SM_MODE_HORIZ(sm);
        else
            SM_MODE_VERTI(sm);
    }

    /* ── Largeur du panneau de défilement horizontal (px) ──── */
    /* Alias acceptés : largeur_horiz= ou largeur= en mode horiz */
    int lh = Xml_Attr_Int(node, "largeur_horiz", 0);
    if (lh == 0) lh = Xml_Attr_Int(node, "largeur_scroll", 0);
    if (lh > 0) SM_LARGEUR_HORIZ(sm, lh);

    /* ── Contrôle du défilement ─────────────────────────────── */
    /* scroll="non"         → désactive les deux                 */
    /* scroll_horiz="oui"   → active uniquement horizontal       */
    /* scroll_verti="non"   → désactive uniquement vertical      */
    const char *scroll_all = Xml_Get_Attr(node, "scroll");
    if (scroll_all) {
        if (strcmp(scroll_all, "non") == 0 || strcmp(scroll_all, "0") == 0)
            SM_SCROLL_OFF(sm);
        else
            SM_SCROLL_ON(sm);
    }
    const char *scroll_h = Xml_Get_Attr(node, "scroll_horiz");
    if (scroll_h) {
        if (strcmp(scroll_h, "oui") == 0 || strcmp(scroll_h, "1") == 0)
            SM_SCROLL_HORIZ_ON(sm);
        else
            SM_SCROLL_HORIZ_OFF(sm);
    }
    const char *scroll_v = Xml_Get_Attr(node, "scroll_verti");
    if (scroll_v) {
        if (strcmp(scroll_v, "oui") == 0 || strcmp(scroll_v, "1") == 0)
            SM_SCROLL_VERTI_ON(sm);
        else
            SM_SCROLL_VERTI_OFF(sm);
    }

    for (int i = 0; i < node->nb_enfants; i++) {
        const XmlNode *e = node->enfants[i];

        if (strcmp(e->tag, "separateur") == 0) {
            Ajouter_Sep_SousMenu(sm);
        }
        else if (strcmp(e->tag, "item") == 0) {
            const char *eid   = Xml_Get_Attr_Default(e, "id", "");
            const char *label = Xml_Get_Attr_Default(e, "label", "");
            const char *act   = Xml_Get_Attr(e, "action");
            AppCallback fn    = act ? CB_Resoudre(act) : NULL;
            Ajouter_Item_SousMenu(sm, eid, label,
                fn ? (GCallback)fn : NULL, NULL);
        }
        else if (strcmp(e->tag, "sousmenu") == 0) {
            SousMenu *sm_enfant = _construire_sousmenu(e);
            if (sm_enfant)
                Ajouter_SousMenu_SousMenu(sm, sm_enfant);
        }
    }

    Construire_SousMenu(sm);
    return sm;
}

static GtkWidget* _construire_menu(const XmlNode *node)
{
    Menu *m = Creer_Menu(Xml_Get_Attr_Default(node,"id","menu"));
    if (!m) return NULL;

    const char *v;
    if ((v = Xml_Get_Attr(node,"fond")))           Set_Menu_CouleurFond(m, v);
    if ((v = Xml_Get_Attr(node,"couleur_texte")))  Set_Menu_CouleurTexte(m, v);
    if ((v = Xml_Get_Attr(node,"couleur_survol"))) Set_Menu_CouleurSurvol(m, v);
    if ((v = Xml_Get_Attr(node,"couleur_actif")))  Set_Menu_CouleurActif(m, v);

    const char *orient = Xml_Get_Attr_Default(node,"orientation","horizontal");
    if (strcmp(orient,"vertical")==0) {
        Set_Menu_Orientation(m, MENU_VERTICAL);
        Set_Menu_Position(m, MENU_A_GAUCHE);
    } else {
        Set_Menu_Orientation(m, MENU_HORIZONTAL);
        Set_Menu_Position(m, MENU_EN_HAUT);
    }

    /* Position explicite dans le XML (prioritaire sur orientation) */
    const char *pos_s = Xml_Get_Attr(node, "position");
    if (pos_s) {
        if      (strcmp(pos_s,"haut")   == 0) Set_Menu_Position(m, MENU_EN_HAUT);
        else if (strcmp(pos_s,"bas")    == 0) Set_Menu_Position(m, MENU_EN_BAS);
        else if (strcmp(pos_s,"gauche") == 0) Set_Menu_Position(m, MENU_A_GAUCHE);
        else if (strcmp(pos_s,"droite") == 0) Set_Menu_Position(m, MENU_A_DROITE);
    }

    /* Taille de la barre selon l'orientation effective */
    int taille_def = (m->Orientation == MENU_VERTICAL)
                   ? MENU_TAILLE_BARRE_VERTI : MENU_TAILLE_BARRE_HORIZ;
    int taille = Xml_Attr_Int(node,"largeur", taille_def);
    Set_Menu_TailleBarre(m, taille);

    for (int i = 0; i < node->nb_enfants; i++) {
        const XmlNode *e = node->enfants[i];
        if (strcmp(e->tag,"sousmenu")==0) {
            SousMenu *sm = _construire_sousmenu(e);
            if (sm) Ajouter_SousMenu_Menu(m, sm);
        }
    }
    Construire_Menu(m);
    GtkWidget *mw = Get_Menu_Widget(m);
    if (mw) {
        gtk_widget_set_hexpand(mw, TRUE);
        gtk_widget_set_halign(mw, GTK_ALIGN_FILL);
    }
    return mw;
}

/* ============================================================
   18. HEADERBAR
   XML : <headerbar id="hb1" titre="Mon App"
                    sous_titre="Sous-titre"
                    fond="#2c3e50" hauteur="46"
                    btn_min="non" btn_max="non" btn_close="oui"/>
   ============================================================ */
static GtkWidget* _construire_headerbar(const XmlNode *node)
{
    HeaderBar *hb = Creer_HeaderBar(
        Xml_Get_Attr_Default(node,"id","hb"),
        Xml_Get_Attr_Default(node,"titre",""));
    if (!hb) return NULL;

    const char *v;
    if ((v = Xml_Get_Attr(node,"sous_titre"))) Set_HeaderBar_SousTitre(hb, v);
    if ((v = Xml_Get_Attr(node,"fond")))       Set_HeaderBar_BgColor(hb, v);

    /* AJOUT : icône dans la barre (chemin + taille optionnelle) */
    if ((v = Xml_Get_Attr(node,"icone"))) {
        int taille = Xml_Attr_Int(node,"icone_taille", 32);
        Set_HeaderBar_Icon(hb, v, taille);
    }

    const char *couleur_texte = Xml_Get_Attr(node, "couleur_texte");
    if (couleur_texte) {
        TextStyle *style = Init_TextStyle_Default();
        Set_TextStyle_Color(style, couleur_texte);
        Set_HeaderBar_TitleStyle(hb, style);
    }

    int h = Xml_Attr_Int(node,"hauteur", HEADERBAR_HEIGHT_DEFAULT);
    Set_HeaderBar_Height(hb, h);

    Set_HeaderBar_Toggles(hb,
        Xml_Attr_Bool(node,"btn_min"),
        Xml_Attr_Bool(node,"btn_max"),
        !Xml_Get_Attr(node,"btn_close") || Xml_Attr_Bool(node,"btn_close"));

    gtk_widget_set_hexpand(hb->Widget, TRUE);
    gtk_widget_set_halign(hb->Widget, GTK_ALIGN_FILL);
    Appliquer_HeaderBar_Style(hb);
    Afficher_HeaderBar(hb);

    /* B8 FIX : ajouter les icônes enfants <icone nom= position= action=/> */
    for (int i = 0; i < node->nb_enfants; i++) {
        const XmlNode *e = node->enfants[i];
        if (strcmp(e->tag, "icone") != 0) continue;
        const char *nom = Xml_Get_Attr(e, "nom");
        if (!nom) continue;
        const char *pos = Xml_Get_Attr_Default(e, "position", "droite");
        const char *act = Xml_Get_Attr(e, "action");
        GtkWidget *btn = gtk_button_new_from_icon_name(nom, GTK_ICON_SIZE_BUTTON);
        gtk_style_context_add_class(gtk_widget_get_style_context(btn), "image-button");
        gtk_widget_show(btn);
        if (act) {
            AppCallback fn = CB_Resoudre(act);
            if (fn)
                g_signal_connect(btn, "clicked",
                                 G_CALLBACK(_bridge_clicked), (gpointer)fn);
        }
        if (strcmp(pos, "gauche") == 0)
            gtk_header_bar_pack_start(GTK_HEADER_BAR(hb->Widget), btn);
        else
            gtk_header_bar_pack_end(GTK_HEADER_BAR(hb->Widget), btn);
    }

    return hb->Widget;
}

/* ============================================================
   19. BOX
   XML : <box id="vbox1" orient="vert" spacing="10"
              margin_top="20" margin_left="20"
              bg_color="#f0f2f5" expand="oui">
           ... widgets enfants ...
         </box>
   ============================================================ */
static GtkWidget* _construire_box(const XmlNode *node)
{
    /* Orientation : orientation= ou orient= */
    const char *orient_s = Xml_Get_Attr(node,"orientation");
    if (!orient_s) orient_s = Xml_Get_Attr_Default(node,"orient","vert");
    GtkOrientation orient;
    if (strcmp(orient_s,"horiz")==0 || strcmp(orient_s,"horizontal")==0)
        orient = ORIENT_HORIZ;
    else
        orient = ORIENT_VERT;

    /* Espacement : espacement= ou spacing= */
    int spacing = Xml_Attr_Int(node,"espacement",0);
    if (spacing==0) spacing = Xml_Attr_Int(node,"spacing",0);

    Box *b = Creer_Box(Xml_Get_Attr_Default(node,"id","box"), orient, spacing);
    if (!b) return NULL;

    _lire_layout(node, b->layout);

    const char *v;
    /* bg : bg_color= ou bg= */
    if (!(v = Xml_Get_Attr(node,"bg_color"))) v = Xml_Get_Attr(node,"bg");
    if (v) Set_Box_BgColor(b, v);

    int bw = Xml_Attr_Int(node,"border_width", 0);
    if (bw == 0) bw = Xml_Attr_Int(node,"bordure", 0);
    int br = Xml_Attr_Int(node,"border_radius", 0);
    if (br == 0) br = Xml_Attr_Int(node,"bordure_rayon", 0);
    if (!(v = Xml_Get_Attr(node,"border_color"))) v = Xml_Get_Attr(node,"couleur_bordure");
    if (v && (bw>0||br>0))
        Set_Box_Border(b, bw?bw:1, br, v);

    /* AJOUT : opacité */
    const char *op_s = Xml_Get_Attr(node,"opacite");
    if (op_s) Set_Box_Opacity(b, atof(op_s));

    /* AJOUT : taille fixe */
    int larg = Xml_Attr_Int(node,"largeur",-1);
    int haut = Xml_Attr_Int(node,"hauteur",-1);
    if (larg > 0 || haut > 0) Set_Box_Size(b, larg, haut);

    /* AJOUT : scrollable */
    if (Xml_Attr_Bool(node,"scrollable")) Set_Box_Scrollable(b, TRUE);

    /* Enfants — expand seulement si demande explicitement */
    for (int i = 0; i < node->nb_enfants; i++) {
        GtkWidget *w = _dispatch(node->enfants[i]);
        if (!w) continue;
        if (Xml_Attr_Bool(node->enfants[i],"expand"))
            Ajouter_Box_Complet(b, w, TRUE, TRUE, 0);
        else
            Ajouter_Box(b, w);
    }

    Appliquer_Box_Style(b);

    GtkWidget *container = Get_Box_Container(b);
    if (Xml_Attr_Bool(node,"expand")) {
        gtk_widget_set_vexpand(container, TRUE);
        gtk_widget_set_hexpand(container, TRUE);
    }
    return container;
}

/* ============================================================
   STACK — GtkStack avec navigation par nom de page
   XML : <stack id="s1" page_initiale="dashboard" transition="crossfade">
             <page nom="dashboard"> ... </page>
             <page nom="employes">  ... </page>
         </stack>
   ============================================================ */

/* Stack global — exposé pour que actions.c puisse naviguer */
GtkWidget *ui_stack_global = NULL;

static GtkWidget* _construire_stack(const XmlNode *node)
{
    GtkWidget *stack = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(stack),
                                  GTK_STACK_TRANSITION_TYPE_CROSSFADE);
    int dur = Xml_Attr_Int(node, "duree", 200);
    gtk_stack_set_transition_duration(GTK_STACK(stack), dur);
    gtk_widget_set_hexpand(stack, TRUE);
    gtk_widget_set_vexpand(stack, TRUE);

    ui_stack_global = stack;

    for (int i = 0; i < node->nb_enfants; i++) {
        const XmlNode *e = node->enfants[i];
        if (strcmp(e->tag, "page") != 0) continue;

        const char *nom = Xml_Get_Attr_Default(e, "nom", "page");

        /* Box verticale de la page */
        GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
        gtk_widget_set_hexpand(vbox, TRUE);
        gtk_widget_set_vexpand(vbox, TRUE);

        for (int j = 0; j < e->nb_enfants; j++) {
            GtkWidget *w = _dispatch(e->enfants[j]);
            if (!w) continue;

            const char *tag = e->enfants[j]->tag;
            int do_expand = (strcmp(tag,"scroll")==0)
                         || Xml_Attr_Bool(e->enfants[j],"expand");
            gtk_box_pack_start(GTK_BOX(vbox), w, do_expand, do_expand, 0);
        }

        /* Envelopper chaque page dans un GtkScrolledWindow */
        GtkWidget *sc_page = gtk_scrolled_window_new(NULL, NULL);
        gtk_scrolled_window_set_policy(
            GTK_SCROLLED_WINDOW(sc_page),
            GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
        gtk_widget_set_hexpand(sc_page, TRUE);
        gtk_widget_set_vexpand(sc_page, TRUE);
        gtk_container_add(GTK_CONTAINER(sc_page), vbox);

        gtk_stack_add_named(GTK_STACK(stack), sc_page, nom);
    }

    const char *pi = Xml_Get_Attr(node, "page_initiale");
    if (pi) gtk_stack_set_visible_child_name(GTK_STACK(stack), pi);

    return stack;
}

/* ============================================================
   SIDEBAR — layout horizontal : sidebar fixe + stack expand
   ============================================================ */
static GtkWidget* _construire_sidebar(const XmlNode *node)
{
    int larg = Xml_Attr_Int(node, "largeur", 200);
    const char *bg = Xml_Get_Attr(node, "bg");

    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_size_request(vbox, larg, -1);

    gtk_style_context_add_class(gtk_widget_get_style_context(vbox), "sidebar-box");

    if (bg) {
        GtkCssProvider *css = gtk_css_provider_new();
        char rule[160];
        snprintf(rule, sizeof(rule), ".sidebar-box { background-color: %s; }", bg);
        gtk_css_provider_load_from_data(css, rule, -1, NULL);
        gtk_style_context_add_provider(
            gtk_widget_get_style_context(vbox),
            GTK_STYLE_PROVIDER(css),
            GTK_STYLE_PROVIDER_PRIORITY_USER);
    }

    for (int i = 0; i < node->nb_enfants; i++) {
        const XmlNode *child = node->enfants[i];
        if (strcmp(child->tag, "menu") == 0) {
            Menu *m_obj = Creer_Menu(Xml_Get_Attr_Default(child, "id", "menu"));
            const char *v;
            if ((v = Xml_Get_Attr(child, "fond")))           Set_Menu_CouleurFond(m_obj, v);
            if ((v = Xml_Get_Attr(child, "couleur_texte")))  Set_Menu_CouleurTexte(m_obj, v);
            if ((v = Xml_Get_Attr(child, "couleur_survol"))) Set_Menu_CouleurSurvol(m_obj, v);
            if ((v = Xml_Get_Attr(child, "couleur_actif")))  Set_Menu_CouleurActif(m_obj, v);

            Set_Menu_Orientation(m_obj, MENU_VERTICAL);
            Set_Menu_Position(m_obj, MENU_A_GAUCHE);

            for (int j = 0; j < child->nb_enfants; j++) {
                if (strcmp(child->enfants[j]->tag, "sousmenu") == 0) {
                    SousMenu *sm = _construire_sousmenu(child->enfants[j]);
                    if (sm) Ajouter_SousMenu_Menu(m_obj, sm);
                }
            }
            Construire_Menu(m_obj);
            Attacher_Menu_Box(m_obj, vbox);
        } else {
            GtkWidget *w = _dispatch(child);
            if (w) gtk_box_pack_start(GTK_BOX(vbox), w, FALSE, FALSE, 0);
        }
    }

    return vbox;
}

/* ============================================================
   LAYOUT — sidebar + stack côte à côte
   ============================================================ */
static GtkWidget* _construire_layout(const XmlNode *node)
{
    GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_hexpand(hbox, TRUE);
    gtk_widget_set_vexpand(hbox, TRUE);

    for (int i = 0; i < node->nb_enfants; i++) {
        const XmlNode *e = node->enfants[i];
        GtkWidget *w = NULL;

        if (strcmp(e->tag, "sidebar") == 0) {
            w = _construire_sidebar(e);
            if (w) gtk_box_pack_start(GTK_BOX(hbox), w, FALSE, FALSE, 0);
        } else if (strcmp(e->tag, "stack") == 0) {
            w = _construire_stack(e);
            if (w) gtk_box_pack_start(GTK_BOX(hbox), w, TRUE, TRUE, 0);
        } else {
            w = _dispatch(e);
            if (w) gtk_box_pack_start(GTK_BOX(hbox), w, FALSE, FALSE, 0);
        }
    }

    gtk_widget_set_hexpand(GTK_WIDGET(hbox), TRUE);
    gtk_widget_set_vexpand(GTK_WIDGET(hbox), TRUE);

    return hbox;
}

/* ============================================================
   20. DATEPICKER
   XML : <datepicker id="dp1" titre="Choix de date"
                     largeur="320" hauteur="34"
                     bg_color="#fff" border_color="#ccc"
                     jour="1" mois="1" annee="2024"/>
   ============================================================ */
static GtkWidget* _construire_datepicker(const XmlNode *node)
{
    DatePicker *dp = Creer_DatePicker(
        Xml_Get_Attr_Default(node,"id","dp"));
    if (!dp) return NULL;

    const char *v;
    if ((v = Xml_Get_Attr(node,"titre")))        Set_DatePicker_Titre(dp, v);
    if ((v = Xml_Get_Attr(node,"bg_color")))     Set_DatePicker_BgColor(dp, v);
    if ((v = Xml_Get_Attr(node,"border_color"))) Set_DatePicker_BorderColor(dp, v);

    int larg = Xml_Attr_Int(node,"largeur", -1);
    int haut = Xml_Attr_Int(node,"hauteur", -1);
    Set_DatePicker_Size(dp, larg, haut);

    int j = Xml_Attr_Int(node,"jour",   0);
    int m = Xml_Attr_Int(node,"mois",   0);
    int a = Xml_Attr_Int(node,"annee",  0);
    if (j > 0) Set_DatePicker_Jour(dp, j);
    if (m > 0) Set_DatePicker_Mois(dp, m);
    if (a > 0) Set_DatePicker_Annee(dp, a);

    Appliquer_DatePicker_Style(dp);
    return dp->Widget;
}

/* ============================================================
   21. DROPBUTTON
   XML : <dropbutton id="db1" label="Choisir"
                     largeur="180" hauteur="34"
                     bg_color="#f0f0f0" fg_color="#333"
                     border_color="#bbb">
           <item texte="Option A"/>
           <item texte="Option B"/>
         </dropbutton>
   ============================================================ */
static GtkWidget* _construire_dropbutton(const XmlNode *node)
{
    DropButton *db = Creer_DropButton(
        Xml_Get_Attr_Default(node,"id",    "db"),
        Xml_Get_Attr_Default(node,"label", "Choisir"));
    if (!db) return NULL;

    const char *v;
    if ((v = Xml_Get_Attr(node,"bg_color")))     Set_DropButton_BgColor(db, v);
    if ((v = Xml_Get_Attr(node,"fg_color")))     Set_DropButton_FgColor(db, v);
    if ((v = Xml_Get_Attr(node,"border_color"))) Set_DropButton_BorderColor(db, v);

    Set_DropButton_Size(db,
        Xml_Attr_Int(node,"largeur", DROPBUTTON_WIDTH_DEFAULT),
        Xml_Attr_Int(node,"hauteur", DROPBUTTON_HEIGHT_DEFAULT));

    /* Enfants : <option texte="..."/> (préféré) ou <item label="..."/> */
    for (int i = 0; i < node->nb_enfants; i++) {
        const XmlNode *e = node->enfants[i];
        const char *texte = NULL;
        if (strcmp(e->tag,"option") == 0)
            texte = Xml_Get_Attr_Default(e,"texte","");
        else if (strcmp(e->tag,"item") == 0)
            texte = Xml_Get_Attr_Default(e,"label",
                    Xml_Get_Attr_Default(e,"texte",""));
        else continue;
        DropButton_Ajouter_Item(db, texte);
    }

    Appliquer_DropButton_Style(db);
    return db->Widget;
}

/* ============================================================
   DISPATCHER CENTRAL
   ============================================================ */
static GtkWidget* _dispatch(const XmlNode *node)
{
    if (!node) return NULL;
    const char *tag = node->tag;

    if (strcmp(tag,"layout")         ==0) return _construire_layout(node);
    if (strcmp(tag,"stack")          ==0) return _construire_stack(node);
    if (strcmp(tag,"sidebar")        ==0) return _construire_sidebar(node);
    if (strcmp(tag,"box")            ==0) return _construire_box(node);
    if (strcmp(tag,"frame")          ==0) return _construire_frame(node);
    if (strcmp(tag,"scroll")         ==0) return _construire_scroll(node);
    if (strcmp(tag,"label")          ==0) return _construire_label(node);
    if (strcmp(tag,"entryfield")     ==0) return _construire_entryfield(node);
    if (strcmp(tag,"bouton")==0 || strcmp(tag,"button")==0) return _construire_bouton(node);
    if (strcmp(tag,"checkbox")       ==0) return _construire_checkbox(node);
    if (strcmp(tag,"radiogroup")     ==0) return _construire_groupe_radio(node);
    if (strcmp(tag,"checkgroup")     ==0 ||
        strcmp(tag,"checkboxgroup")  ==0) return _construire_groupe_checkbox(node);
    if (strcmp(tag,"separateur")     ==0 ||
        strcmp(tag,"sep")            ==0) return gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    if (strcmp(tag,"textarea")       ==0) return _construire_textarea(node);
    if (strcmp(tag,"progressbar")    ==0) return _construire_progressbar(node);
    if (strcmp(tag,"switch")         ==0) return _construire_switch(node);
    if (strcmp(tag,"image")          ==0) return _construire_image(node);
    if (strcmp(tag,"searchbar")      ==0) return _construire_searchbar(node);
    if (strcmp(tag,"calendar")       ==0) return _construire_calendar(node);
    if (strcmp(tag,"toolbar")        ==0) return _construire_toolbar(node);
    if (strcmp(tag,"table")          ==0) return _construire_table(node);
    if (strcmp(tag,"menu")           ==0) return _construire_menu(node);
    if (strcmp(tag,"headerbar")      ==0) return _construire_headerbar(node);
    /* AJOUT : nouveaux widgets */
    if (strcmp(tag,"datepicker")     ==0) return _construire_datepicker(node);
    if (strcmp(tag,"dropbutton")     ==0) return _construire_dropbutton(node);

    /* Balises ignorées silencieusement */
    if (strcmp(tag,"donnees"  )==0) return NULL;
    if (strcmp(tag,"colonnes" )==0) return NULL;
    if (strcmp(tag,"crud"     )==0) return NULL;
    if (strcmp(tag,"page"     )==0) return NULL;

    fprintf(stderr, "[ui_loader] balise ignoree : <%s>\n", tag);
    return NULL;
}

/* ============================================================
   UI_CONSTRUIRE — point d'entrée principal
   La racine XML doit être <fenetre ...>
   ============================================================ */
Fenetre* UI_Construire(const XmlNode *root)
{
    if (!root || strcmp(root->tag,"fenetre")!=0) {
        fprintf(stderr, "[ui_loader] racine doit etre <fenetre>\n");
        return NULL;
    }

    Fenetre *f = Creer_Fenetre(
        Xml_Get_Attr_Default(root,"id",    "app"),
        Xml_Get_Attr_Default(root,"titre", "Application"),
        Xml_Attr_Int(root,"largeur", 800),
        Xml_Attr_Int(root,"hauteur", 600));
    if (!f) return NULL;

    const char *v;
    if ((v = Xml_Get_Attr(root,"icone")))      Set_Fenetre_Icon(f, v);
    /* couleur_fond= OU bgcolor= */
    if (!(v = Xml_Get_Attr(root,"couleur_fond"))) v = Xml_Get_Attr(root,"bgcolor");
    if (v) Set_Fenetre_BgColor(f, v);
    /* image_fond= OU background= */
    if (!(v = Xml_Get_Attr(root,"image_fond"))) v = Xml_Get_Attr(root,"background");
    if (v) Set_Fenetre_Background(f, v);
    if ((v = Xml_Get_Attr(root,"sous_titre"))) Set_Fenetre_Subtitle(f, v);
    /* redimensionnable= vrai/non */
    if (Xml_Get_Attr(root,"redimensionnable") &&
        Xml_Attr_Bool(root,"redimensionnable") == 0)
        Set_Fenetre_Resizable(f, FALSE);
    /* plein_ecran= oui */
    if (Xml_Attr_Bool(root,"plein_ecran")) Set_Fenetre_Fullscreen(f, TRUE);
    /* opacite= */
    if ((v = Xml_Get_Attr(root,"opacite"))) Set_Fenetre_Opacity(f, atof(v));
    /* scrollable= */
    if (Xml_Attr_Bool(root,"scrollable")) Set_Fenetre_Scrollable(f, TRUE);

    const char *pos = Xml_Get_Attr(root,"position");
    if (pos && strcmp(pos,"centre")==0)
        Set_Fenetre_Default_Position(f, POS_CENTRE);
    if (pos && strcmp(pos,"souris")==0)
        Set_Fenetre_Default_Position(f, POS_SOURIS);

    Construire_Fenetre(f);
    g_signal_connect(f->Widget, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    /* Passe 1 : headerbar en premier (gtk_window_set_titlebar) */
    for (int i = 0; i < root->nb_enfants; i++) {
        const XmlNode *child = root->enfants[i];
        if (strcmp(child->tag, "headerbar") != 0) continue;
        GtkWidget *w = _dispatch(child);
        if (w) {
            gtk_widget_set_hexpand(w, TRUE);
            gtk_widget_set_halign(w, GTK_ALIGN_FILL);
            gtk_window_set_titlebar(GTK_WINDOW(f->Widget), w);
            gtk_widget_show_all(w);
        }
    }
    /* Passe 2 : toolbar et menu (doivent être en haut de la fenêtre) */
    for (int i = 0; i < root->nb_enfants; i++) {
        const XmlNode *child = root->enfants[i];
        if (strcmp(child->tag, "toolbar") != 0 &&
            strcmp(child->tag, "menu")    != 0) continue;
        GtkWidget *w = _dispatch(child);
        if (w) {
            gtk_widget_set_hexpand(w, TRUE);
            gtk_widget_set_halign(w, GTK_ALIGN_FILL);
            Ajouter_Widget_Fenetre(f, w);
        }
    }
    /* Passe 3 : tous les autres widgets dans l'ordre XML */
    for (int i = 0; i < root->nb_enfants; i++) {
        const XmlNode *child = root->enfants[i];
        if (strcmp(child->tag, "headerbar") == 0 ||
            strcmp(child->tag, "toolbar")   == 0 ||
            strcmp(child->tag, "menu")      == 0) continue;
        GtkWidget *w = _dispatch(child);
        if (w) Ajouter_Widget_Fenetre(f, w);
    }

    return f;
}

/* ============================================================
   UI_CHARGER_FICHIER — lit, parse, valide, construit
   ============================================================ */
Fenetre* UI_Charger_Fichier(const char *chemin)
{
    Actions_Init();

    char *source = Xml_Lire_Fichier(chemin);
    if (!source) {
        fprintf(stderr, "[ui_loader] Impossible de lire '%s'\n", chemin);
        return NULL;
    }

    int  err_code = 0, err_ligne = 0;
    char err_msg[256] = "";
    XmlNode *root = Xml_Parser(source, &err_code, &err_ligne,
                                err_msg, sizeof(err_msg));
    free(source);
    if (!root) {
        fprintf(stderr, "[ui_loader] Erreur XML ligne %d : %s\n",
                err_ligne, err_msg[0] ? err_msg : Xml_Erreur_Msg(err_code));
        return NULL;
    }

    char vmsg[256] = "";
    if (Xml_Valider(root, vmsg, sizeof(vmsg)) != VALID_OK) {
        fprintf(stderr, "[ui_loader] Validation : %s\n", vmsg);
        Xml_Liberer(root);
        return NULL;
    }

    Fenetre *f = UI_Construire(root);
    Xml_Liberer(root);
    return f;
}
