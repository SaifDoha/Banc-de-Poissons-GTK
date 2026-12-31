#ifndef XMLVALIDATEUR_H_INCLUDED
#define XMLVALIDATEUR_H_INCLUDED

#include "xmlparser.h"

#define VALID_OK               0
#define VALID_ERR_TAG_INCONNU -10
#define VALID_ERR_ATTR_REQUIS -11
#define VALID_ERR_RACINE      -12

int Xml_Valider(const XmlNode *root, char *err_msg, int err_msg_size);

#endif
