#ifndef XMLPARSER_H_INCLUDED
#define XMLPARSER_H_INCLUDED

/* ============================================================
   xmlparser.h — Parser XML pur C, sans GTK, sans libxml
   Produit un arbre de XmlNode* à partir d'un texte XML
   ============================================================ */

/* ── Codes d'erreur ─────────────────────────────────────────── */
#define XML_OK               0
#define XML_ERR_FICHIER     -1
#define XML_ERR_MEMOIRE     -2
#define XML_ERR_TAG         -3
#define XML_ERR_ATTR        -4
#define XML_ERR_FERMETURE   -5
#define XML_ERR_RACINE      -6

/* ── Attribut ───────────────────────────────────────────────── */
typedef struct {
    char *cle;
    char *valeur;
} XmlAttr;

/* ── Nœud ───────────────────────────────────────────────────── */
typedef struct XmlNode {
    char            *tag;
    XmlAttr         *attrs;
    int              nb_attrs;
    struct XmlNode **enfants;
    int              nb_enfants;
    int              cap_enfants;
    int              ligne;       /* numéro de ligne pour erreurs */
} XmlNode;

/* ── API ────────────────────────────────────────────────────── */

/* Lit un fichier texte → alloue et retourne le contenu (à libérer) */
char*     Xml_Lire_Fichier (const char *chemin);

/* Parse une chaîne XML → arbre (NULL si erreur)               */
XmlNode*  Xml_Parser       (const char *source, int *err_code,
                             int *err_ligne, char *err_msg,
                             int err_msg_size);

/* Libère tout l'arbre                                          */
void      Xml_Liberer       (XmlNode *node);

/* Retourne la valeur d'un attribut ou NULL                     */
const char* Xml_Get_Attr   (const XmlNode *node, const char *cle);

/* Retourne la valeur d'un attribut ou une valeur par défaut    */
const char* Xml_Get_Attr_Default(const XmlNode *node,
                                 const char *cle,
                                 const char *defaut);

/* Retourne le premier enfant dont le tag correspond            */
XmlNode* Xml_Get_Enfant    (const XmlNode *node, const char *tag);

/* Retourne 1 si la valeur d'attribut est "vrai"/"true"/"1"/"oui" */
int      Xml_Attr_Bool     (const XmlNode *node, const char *cle);

/* Retourne l'entier d'un attribut ou defaut                    */
int      Xml_Attr_Int      (const XmlNode *node, const char *cle,
                             int defaut);

/* Affiche l'arbre (debug)                                      */
void     Xml_Afficher       (const XmlNode *node, int profondeur);

/* Traduit un code d'erreur en message lisible                  */
const char* Xml_Erreur_Msg (int err_code);

#endif /* XMLPARSER_H_INCLUDED */
