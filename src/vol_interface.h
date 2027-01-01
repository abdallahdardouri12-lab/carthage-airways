/* vol_interface.h : partie graphique du module "Gestion des vols".
   Les callbacks de callbacks.c appellent ces fonctions ; w = widget qui a declenche le signal */
#ifndef VOL_INTERFACE_H
#define VOL_INTERFACE_H
#include <gtk/gtk.h>

/* remplissage a l'ouverture des espaces */
void vol_remplir_admin(GtkWidget *fenetre);
void vol_remplir_passager(GtkWidget *fenetre);

/* espace administrateur */
void vol_ajouter(GtkWidget *w);
void vol_modifier(GtkWidget *w);
void vol_supprimer(GtkWidget *w);
void vol_selectionner(GtkWidget *w);
void vol_rechercher(GtkWidget *w);
void vol_tout_afficher(GtkWidget *w);
void vol_filtrer(GtkWidget *w);
void vol_maj_coherence(GtkWidget *w);
void vol_date_depart_changee(GtkWidget *w);
void vol_maj_affectation(GtkWidget *w);
void vol_affecter_avion(GtkWidget *w);

/* fenetre d'annulation en cascade */
void vol_ouvrir_annulation(GtkWidget *w);
void vol_confirmer_annulation(GtkWidget *w);

/* espace passager */
void vol_rechercher_passager(GtkWidget *w);
void vol_tout_afficher_passager(GtkWidget *w);
void vol_detail_passager(GtkWidget *w);

/* active les champs d'un filtre quand sa case est cochee */
void vol_activer_ville(GtkWidget *w, const char *combo);
void vol_activer_date(GtkWidget *w, const char *suffixe);

#endif
