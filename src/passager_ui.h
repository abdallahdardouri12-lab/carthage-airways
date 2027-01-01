#ifndef PASSAGER_UI_H
#define PASSAGER_UI_H
#include <gtk/gtk.h>

void passager_ui_ajouter(GtkWidget *w);
void passager_ui_modifier(GtkWidget *w);
void passager_ui_supprimer(GtkWidget *w);
void passager_ui_rechercher(GtkWidget *w);
void passager_ui_trier(GtkWidget *w);
void passager_ui_ligne(GtkTreeView *tv, GtkTreePath *path);
void passager_ui_quitter(GtkWidget *w);
void passager_ui_espace(GtkWidget *fen, char *cin);
void passager_ui_maj_espace(GtkWidget *w);
void passager_ui_retour(GtkWidget *w);

#endif
