#include "xmlvalidateur.h"
#include <string.h>
#include <stdio.h>

typedef struct {
    const char *tag;
    const char *requis[4];
} Schema;

static const Schema _schema[] = {
    /* Navigation */
    { "fenetre",      { "id", "titre", NULL } },
    { "layout",       { NULL } },
    { "stack",        { NULL } },
    { "page",         { "nom", NULL } },
    { "sidebar",      { NULL } },
    /* Conteneurs */
    { "box",          { "id", NULL } },
    { "frame",        { "id", NULL } },
    { "scroll",       { "id", NULL } },
    { "defilement",   { "id", NULL } },    /* alias de scroll */
    /* Widgets feuilles */
    { "label",        { "texte", NULL } },
    { "entryfield",   { "id", NULL } },
    { "bouton",       { NULL } },
    { "button",       { NULL } },          /* alias de bouton */
    { "textarea",     { "id", NULL } },
    { "image",        { "id", NULL } },
    { "switch",       { "id", NULL } },
    { "searchbar",    { "id", NULL } },
    { "progressbar",  { "id", NULL } },
    { "calendar",     { NULL } },          /* ✅ ajouté */
    /* Groupes */
    { "radiogroup",   { "id", NULL } },
    { "radio",        { "id", "label", NULL } },
    { "checkgroup",   { "id", NULL } },
    { "checkboxgroup",{ "id", NULL } },    /* ✅ alias ajouté */
    { "checkbox",     { "id", "label", NULL } },
    /* Table */
    { "table",        { "id", NULL } },
    { "colonnes",     { NULL } },
    { "colonne",      { "titre", NULL } },
    { "crud",         { NULL } },
    { "donnees",      { NULL } },
    { "ligne",        { NULL } },
    /* Menu */
    { "menu",         { "id", NULL } },
    { "sousmenu",     { "id", "titre", NULL } },
    { "item",         { "id", "label", NULL } },
    { "choix",        { "id", "label", NULL } },   /* alias de item */
    { "sep",          { NULL } },
    { "separateur",   { NULL } },
    /* Toolbar */
    { "toolbar",      { "id", NULL } },
    /* B9 FIX : balises enfants de toolbar ajoutées au schema */
    { "tb_bouton",    { NULL } },
    { "tb_sep",       { NULL } },
    /* Alias tool (ancien format c2txt) */
    { "tool",         { NULL } },
    /* Switch — alias switchbtn (ancien format c2txt) */
    { "switchbtn",    { "id", NULL } },
    /* HeaderBar */
    { "headerbar",    { "id", NULL } },
    { "icone",        { NULL } },
    /* DatePicker — widget sélecteur de date */
    { "datepicker",   { "id", NULL } },
    /* DropButton — liste déroulante */
    { "dropbutton",   { "id", NULL } },
    /* option — enfant de dropbutton (texte seul, pas d'id requis) */
    { "option",       { NULL } },
    { NULL,           { NULL } }
};

static const Schema* _trouver(const char *tag)
{
    for (int i = 0; _schema[i].tag; i++)
        if (strcmp(_schema[i].tag, tag) == 0)
            return &_schema[i];
    return NULL;
}

static int _valider_node(const XmlNode *node, char *err_msg, int sz)
{
    const Schema *s = _trouver(node->tag);
    if (!s) {
        snprintf(err_msg, sz,
            "Ligne %d : balise inconnue <%s>", node->ligne, node->tag);
        return VALID_ERR_TAG_INCONNU;
    }
    for (int i = 0; s->requis[i]; i++) {
        if (!Xml_Get_Attr(node, s->requis[i])) {
            snprintf(err_msg, sz,
                "Ligne %d : attribut \"%s\" requis dans <%s>",
                node->ligne, s->requis[i], node->tag);
            return VALID_ERR_ATTR_REQUIS;
        }
    }
    for (int i = 0; i < node->nb_enfants; i++) {
        int r = _valider_node(node->enfants[i], err_msg, sz);
        if (r != VALID_OK) return r;
    }
    return VALID_OK;
}

int Xml_Valider(const XmlNode *root, char *err_msg, int sz)
{
    if (!root) {
        snprintf(err_msg, sz, "Arbre XML vide");
        return VALID_ERR_RACINE;
    }
    if (strcmp(root->tag, "fenetre") != 0) {
        snprintf(err_msg, sz,
            "Racine doit etre <fenetre>, trouve <%s>", root->tag);
        return VALID_ERR_RACINE;
    }
    return _valider_node(root, err_msg, sz);
}
