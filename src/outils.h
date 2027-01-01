/* outils.h : petites fonctions communes aux callbacks (lecture / ecriture des widgets)
   + noms des fichiers de donnees du projet Carthage Airways */
#ifndef OUTILS_H
#define OUTILS_H
#include <gtk/gtk.h>

#define FICHIER_UTILISATEURS "utilisateurs.txt"
#define FICHIER_VOLS_APP     "vols.txt"
#define FICHIER_AVIONS       "avions.txt"
#define FICHIER_PASSAGERS    "passager.txt"
#define FICHIER_AEROPORTS    "aeroports.txt"
#define FICHIER_RESERV_APP   "reservations.txt"
#define FICHIER_PERSONNEL    "personnel.txt"
#define FICHIER_AFFECTATIONS "affectations.txt"

/* utilisateur connecte (rempli par la fenetre de connexion) */
extern char utilisateur_connecte[30];
extern char role_connecte[20];

/* lecture / ecriture des widgets (w = n'importe quel widget de la fenetre) */
void  lire_entry   (GtkWidget *w, const char *nom, char *dest, int taille);
void  ecrire_entry (GtkWidget *w, const char *nom, const char *texte);
void  ecrire_label (GtkWidget *w, const char *nom, const char *texte);
void  ecrire_markup(GtkWidget *w, const char *nom, const char *markup);
int   lire_spin    (GtkWidget *w, const char *nom);
float lire_spin_f  (GtkWidget *w, const char *nom);
void  ecrire_spin  (GtkWidget *w, const char *nom, double valeur);
int   lire_toggle  (GtkWidget *w, const char *nom);
void  ecrire_toggle(GtkWidget *w, const char *nom, int actif);
void  lire_combo   (GtkWidget *w, const char *nom, char *dest, int taille);
void  choisir_combo(GtkWidget *w, const char *nom, const char *texte);
void  vider_combo  (GtkWidget *w, const char *nom);
void  ajouter_combo(GtkWidget *w, const char *nom, const char *texte);
void  lire_textview(GtkWidget *w, const char *nom, char *dest, int taille);
void  sensible     (GtkWidget *w, const char *nom, int oui);

/* tableau (GtkTreeView) de colonnes texte */
void  preparer_tableau(GtkWidget *tv, const char *titres[], int nb);
void  ajouter_ligne   (GtkWidget *tv, const char *valeurs[], int nb);
int   ligne_choisie   (GtkWidget *tv, int colonne, char *dest, int taille);

/* "Tunis (TUN)" -> "Tunis"  ;  "TS-IMA - Airbus A320 (180 places)" -> "TS-IMA" */
void  premier_mot(const char *texte, char *dest, int taille);
int   compter_lignes(const char *fichier);
void  aller_onglet(GtkWidget *w, int page);
void  message_info(GtkWidget *parent, const char *texte);

/* fonctions de remplissage des espaces (callbacks.c) */
void  actualiser_tableau_de_bord(GtkWidget *w);
void  remplir_espace_admin(GtkWidget *fenetre);
void  remplir_espace_passager(GtkWidget *fenetre);
void  remplir_espace_personnel(GtkWidget *fenetre);
void  personnel_afficher_admin(GtkWidget *w);
void  personnel_afficher_espace(GtkWidget *w);
void  avions_afficher_admin(GtkWidget *w);
void  initialiser_admin(GtkWidget *fenetre);
void  initialiser_passager(GtkWidget *fenetre, char *id_passager);

#endif
