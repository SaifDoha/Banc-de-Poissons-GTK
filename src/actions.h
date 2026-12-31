#ifndef ACTIONS_H_INCLUDED
#define ACTIONS_H_INCLUDED

/*
 * ============================================================
 *  actions.h — Catalogue complet des actions prédéfinies
    pour Xml

 *
 *  Utilisation dans le fichier XML :
 *    action="nom_de_l_action"
 *
 *  Aucun code GTK n'est nécessaire dans main.c.
 *  Il suffit d'appeler Actions_Init() une fois au démarrage
 *  (fait automatiquement par UI_Charger_Fichier).
 * ============================================================
 *
 *  ── ACTIONS APPLICATION ─────────────────────────────────────
 *  "quitter"            → quitte l'application
 *  "plein_ecran"        → bascule plein écran
 *
 *  ── ACTIONS DIALOGUE ────────────────────────────────────────
 *  "dialog_info"        → boite info générique
 *  "dialog_ok"          → boite message "OK !"
 *  "dialog_question"    → boite Oui / Non / Annuler
 *  "dialog_erreur"      → boite erreur générique
 *  "dialog_image"       → "Voulez-vous afficher une image ?"
 *
 *  ── ACTIONS FENÊTRE ─────────────────────────────────────────
 *  "minimiser"          → réduit la fenêtre
 *  "maximiser"          → agrandit la fenêtre
 *  "restaurer"          → restaure la taille normale
 *
 *  ── ACTIONS THÈME ───────────────────────────────────────────
 *  "theme_sombre"       → active le thème sombre
 *  "theme_clair"        → active le thème clair
 *  "theme_basculer"     → bascule sombre / clair
 *
 *  ── ACTIONS PRESSE-PAPIER ───────────────────────────────────
 *  "presse_copier"      → copie la sélection
 *  "presse_coller"      → colle le presse-papier
 *  "presse_couper"      → coupe la sélection
 *
 *  ── ACTIONS FICHIER ─────────────────────────────────────────
 *  "fichier_ouvrir"     → dialogue d'ouverture de fichier
 *  "fichier_sauver"     → dialogue de sauvegarde
 *  "fichier_imprimer"   → dialogue d'impression
 *
 *  ── ACTIONS DEBUG ───────────────────────────────────────────
 *  "debug_info"         → affiche les infos du système
 *  "debug_print"        → imprime "Action déclenchée" sur stdout
 *
 * ============================================================
 */

/* Enregistre toutes les actions dans le registre ui_callbacks.
 * Appelé automatiquement par UI_Charger_Fichier.             */
void Actions_Init(void);

#endif /* ACTIONS_H_INCLUDED */
