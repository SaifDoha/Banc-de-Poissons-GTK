#include "xmlparser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ============================================================
   Contexte interne du parser
   ============================================================ */
typedef struct {
    const char *src;    /* source complète                    */
    int         pos;    /* position courante                  */
    int         ligne;  /* numéro de ligne courant            */
    int         err;    /* code erreur                        */
    char       *emsg;   /* buffer message d'erreur            */
    int         emsz;   /* taille du buffer                   */
} Ctx;

/* ── Helpers ───────────────────────────────────────────────── */
#define CUR(c)     ((c)->src[(c)->pos])
#define AVANCE(c)  do { if(CUR(c)=='\n')(c)->ligne++; (c)->pos++; } while(0)
#define FIN(c)     (CUR(c) == '\0')

static void _err(Ctx *c, int code, const char *msg)
{
    c->err = code;
    if (c->emsg && c->emsz > 0)
        snprintf(c->emsg, c->emsz,
                 "Ligne %d : %s", c->ligne, msg);
}

static char* _strdup_n(const char *s, int n)
{
    char *r = malloc(n + 1);
    if (!r) return NULL;
    memcpy(r, s, n);
    r[n] = '\0';
    return r;
}

/* ── Sauter espaces et commentaires <!-- ... --> ───────────── */
static void _sauter_espaces(Ctx *c)
{
    while (!FIN(c)) {
        /* Commentaire XML <!-- ... --> */
        if (c->src[c->pos]=='<'  &&
            c->src[c->pos+1]=='!' &&
            c->src[c->pos+2]=='-' &&
            c->src[c->pos+3]=='-')
        {
            c->pos += 4;
            while (!FIN(c)) {
                if (c->src[c->pos]=='-' &&
                    c->src[c->pos+1]=='-' &&
                    c->src[c->pos+2]=='>')
                { c->pos += 3; break; }
                AVANCE(c);
            }
            continue;
        }
        if (!isspace((unsigned char)CUR(c))) break;
        AVANCE(c);
    }
}

/* ── Lire un nom (tag ou clé d'attribut) ───────────────────── */
static char* _lire_nom(Ctx *c)
{
    int debut = c->pos;
    while (!FIN(c) && (isalnum((unsigned char)CUR(c)) ||
           CUR(c)=='_' || CUR(c)=='-' || CUR(c)=='.'))
        c->pos++;
    if (c->pos == debut) return NULL;
    return _strdup_n(c->src + debut, c->pos - debut);
}

/* ── Lire une valeur entre guillemets "..." ─────────────────── */
static char* _lire_valeur(Ctx *c)
{
    if (FIN(c) || CUR(c) != '"') {
        _err(c, XML_ERR_ATTR, "guillemet ouvrant attendu");
        return NULL;
    }
    AVANCE(c); /* sauter " */
    int debut = c->pos;
    while (!FIN(c) && CUR(c) != '"') AVANCE(c);
    if (FIN(c)) {
        _err(c, XML_ERR_ATTR, "guillemet fermant manquant");
        return NULL;
    }
    char *val = _strdup_n(c->src + debut, c->pos - debut);
    AVANCE(c); /* sauter " fermant */
    return val;
}

/* ── Créer / détruire un nœud ──────────────────────────────── */
static XmlNode* _creer_node(const char *tag, int ligne)
{
    XmlNode *n   = calloc(1, sizeof(XmlNode));
    if (!n) return NULL;
    n->tag       = strdup(tag);
    n->ligne     = ligne;
    n->cap_enfants = 4;
    n->enfants   = malloc(sizeof(XmlNode*) * n->cap_enfants);
    if (!n->enfants) { free(n->tag); free(n); return NULL; }
    return n;
}

static void _ajouter_enfant(XmlNode *parent, XmlNode *enfant)
{
    if (parent->nb_enfants >= parent->cap_enfants) {
        parent->cap_enfants *= 2;
        parent->enfants = realloc(parent->enfants,
            sizeof(XmlNode*) * parent->cap_enfants);
    }
    parent->enfants[parent->nb_enfants++] = enfant;
}

static void _ajouter_attr(XmlNode *n, char *cle, char *val)
{
    n->attrs = realloc(n->attrs,
        sizeof(XmlAttr) * (n->nb_attrs + 1));
    n->attrs[n->nb_attrs].cle    = cle;
    n->attrs[n->nb_attrs].valeur = val;
    n->nb_attrs++;
}

/* ── Parser récursif ────────────────────────────────────────── */
static XmlNode* _parse_element(Ctx *c, int profondeur);

#define XML_MAX_PROFONDEUR 50

static XmlNode* _parse_element(Ctx *c, int profondeur)
{
    if (profondeur > XML_MAX_PROFONDEUR) {
        _err(c, XML_ERR_TAG, "profondeur maximale XML depassee (imbrication trop profonde)");
        return NULL;
    }
    _sauter_espaces(c);
    if (FIN(c)) return NULL;

    /* Doit commencer par '<' */
    if (CUR(c) != '<') {
        _err(c, XML_ERR_TAG, "balise ouvrante attendue");
        return NULL;
    }
    AVANCE(c); /* '<' */

    /* Tag fermant ?  </tag> → signal pour le parent */
    if (!FIN(c) && CUR(c) == '/') return NULL;



    /* Commentaire <!-- ... --> dans _parse_element → ignorer */
    if (!FIN(c) && CUR(c) == '!' &&
        c->src[c->pos+1]=='-' && c->src[c->pos+2]=='-') {
        c->pos += 3;
        while (!FIN(c)) {
            if (c->src[c->pos]=='-' &&
                c->src[c->pos+1]=='-' &&
                c->src[c->pos+2]=='>')
            { c->pos += 3; break; }
            AVANCE(c);
        }
        return _parse_element(c, profondeur);
    }

    int ligne_debut = c->ligne;
    char *tag = _lire_nom(c);
    if (!tag) {
        _err(c, XML_ERR_TAG, "nom de balise invalide");
        return NULL;
    }

    XmlNode *node = _creer_node(tag, ligne_debut);
    free(tag);
    if (!node) { _err(c, XML_ERR_MEMOIRE, "allocation échouée"); return NULL; }

    /* ── Attributs ──────────────────────────────────────────── */
    while (!FIN(c)) {
        _sauter_espaces(c);
        if (CUR(c) == '>' || CUR(c) == '/') break;

        char *cle = _lire_nom(c);
        if (!cle) {
            _err(c, XML_ERR_ATTR, "nom d'attribut invalide");
            Xml_Liberer(node);
            return NULL;
        }
        _sauter_espaces(c);
        if (FIN(c) || CUR(c) != '=') {
            _err(c, XML_ERR_ATTR, "'=' attendu après attribut");
            free(cle); Xml_Liberer(node);
            return NULL;
        }
        AVANCE(c); /* '=' */
        _sauter_espaces(c);

        char *val = _lire_valeur(c);
        if (!val && c->err) { free(cle); Xml_Liberer(node); return NULL; }
        if (!val) val = strdup("");

        _ajouter_attr(node, cle, val);
    }

    /* ── Auto-fermant <tag/> ────────────────────────────────── */
    if (!FIN(c) && CUR(c) == '/') {
        AVANCE(c); /* '/' */
        if (!FIN(c) && CUR(c) == '>') AVANCE(c);
        return node;
    }

    /* ── Balise > → parser les enfants ─────────────────────── */
    if (!FIN(c) && CUR(c) == '>') {
        AVANCE(c);

        while (!FIN(c) && !c->err) {
            _sauter_espaces(c);
            if (FIN(c)) break;

            /* Balise fermante ? */
            if (CUR(c) == '<' && c->src[c->pos+1] == '/') {
                c->pos += 2; /* "</")*/
                char *ftag = _lire_nom(c);
                _sauter_espaces(c);
                if (!FIN(c) && CUR(c) == '>') AVANCE(c);

                if (!ftag || strcmp(ftag, node->tag) != 0) {
                    char msg[128];
                    snprintf(msg, sizeof(msg),
                        "balise fermante </%s> inattendue (attendu </%s>)",
                        ftag ? ftag : "?", node->tag);
                    _err(c, XML_ERR_FERMETURE, msg);
                    free(ftag); Xml_Liberer(node);
                    return NULL;
                }
                free(ftag);
                break;
            }

            /* Enfant */
            if (CUR(c) == '<') {
                XmlNode *enfant = _parse_element(c, profondeur + 1);
                if (c->err) { Xml_Liberer(node); return NULL; }
                if (enfant) _ajouter_enfant(node, enfant);
            } else {
                /* Texte entre balises → ignorer */
                while (!FIN(c) && CUR(c) != '<') AVANCE(c);
            }
        }
    }

    return node;
}

/* ============================================================
   API publique
   ============================================================ */

char* Xml_Lire_Fichier(const char *chemin)
{
    FILE *f = fopen(chemin, "r");
    if (!f) return NULL;

    fseek(f, 0, SEEK_END);
    long taille = ftell(f);
    rewind(f);

    char *buf = malloc(taille + 1);
    if (!buf) { fclose(f); return NULL; }

    long lu = (long)fread(buf, 1, taille, f);
    buf[lu] = '\0';
    fclose(f);
    return buf;
}

XmlNode* Xml_Parser(const char *source, int *err_code,
                    int *err_ligne, char *err_msg, int err_msg_size)
{
    if (!source) {
        if (err_code) *err_code = XML_ERR_FICHIER;
        return NULL;
    }

    Ctx c;
    c.src   = source;
    c.pos   = 0;
    c.ligne = 1;
    c.err   = XML_OK;
    c.emsg  = err_msg;
    c.emsz  = err_msg_size;
    if (err_msg && err_msg_size > 0) err_msg[0] = '\0';

    XmlNode *root = _parse_element(&c, 0);

    if (err_code)  *err_code  = c.err;
    if (err_ligne) *err_ligne = c.ligne;

    if (c.err != XML_OK) {
        Xml_Liberer(root);
        return NULL;
    }
    if (!root) {
        if (err_code) *err_code = XML_ERR_RACINE;
        if (err_msg)
            snprintf(err_msg, err_msg_size,
                     "Aucun élément racine trouvé");
    }
    return root;
}

void Xml_Liberer(XmlNode *node)
{
    if (!node) return;
    free(node->tag);
    for (int i = 0; i < node->nb_attrs; i++) {
        free(node->attrs[i].cle);
        free(node->attrs[i].valeur);
    }
    free(node->attrs);
    for (int i = 0; i < node->nb_enfants; i++)
        Xml_Liberer(node->enfants[i]);
    free(node->enfants);
    free(node);
}

const char* Xml_Get_Attr(const XmlNode *node, const char *cle)
{
    if (!node || !cle) return NULL;
    for (int i = 0; i < node->nb_attrs; i++)
        if (strcmp(node->attrs[i].cle, cle) == 0)
            return node->attrs[i].valeur;
    return NULL;
}

const char* Xml_Get_Attr_Default(const XmlNode *node,
                                  const char *cle,



                                  const char *defaut)
{
    const char *v = Xml_Get_Attr(node, cle);
    return v ? v : defaut;
}

XmlNode* Xml_Get_Enfant(const XmlNode *node, const char *tag)
{
    if (!node || !tag) return NULL;
    for (int i = 0; i < node->nb_enfants; i++)
        if (strcmp(node->enfants[i]->tag, tag) == 0)
            return node->enfants[i];
    return NULL;
}

int Xml_Attr_Bool(const XmlNode *node, const char *cle)
{
    const char *v = Xml_Get_Attr(node, cle);
    if (!v) return 0;
    return (strcmp(v,"vrai")==0 || strcmp(v,"true")==0 ||
            strcmp(v,"1")==0    || strcmp(v,"oui")==0);
}

int Xml_Attr_Int(const XmlNode *node, const char *cle, int defaut)
{
    const char *v = Xml_Get_Attr(node, cle);
    if (!v) return defaut;
    char *end;
    long val = strtol(v, &end, 10);
    return (*end == '\0') ? (int)val : defaut;
}

void Xml_Afficher(const XmlNode *node, int prof)
{
    if (!node) return;
    for (int i = 0; i < prof; i++) printf("  ");
    printf("<%s", node->tag);
    for (int i = 0; i < node->nb_attrs; i++)
        printf(" %s=\"%s\"", node->attrs[i].cle, node->attrs[i].valeur);
    if (node->nb_enfants == 0) { printf("/>\n"); return; }
    printf(">\n");
    for (int i = 0; i < node->nb_enfants; i++)
        Xml_Afficher(node->enfants[i], prof + 1);
    for (int i = 0; i < prof; i++) printf("  ");
    printf("</%s>\n", node->tag);
}

const char* Xml_Erreur_Msg(int err_code)
{
    switch (err_code) {
        case XML_OK:            return "OK";
        case XML_ERR_FICHIER:   return "Fichier introuvable ou illisible";
        case XML_ERR_MEMOIRE:   return "Erreur d'allocation mémoire";
        case XML_ERR_TAG:       return "Balise invalide";
        case XML_ERR_ATTR:      return "Attribut malformé";
        case XML_ERR_FERMETURE: return "Balise fermante incorrecte";
        case XML_ERR_RACINE:    return "Aucun élément racine";
        default:                return "Erreur inconnue";
    }
}
