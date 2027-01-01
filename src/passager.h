#ifndef PASSAGER_H
#define PASSAGER_H

#include <gtk/gtk.h>
#include "reservation.h"   /* Date {jour, mois, annee} */

typedef struct
{
    char cin[20];
    char nom[30];
    char prenom[30];
    Date date_naissance;
    char sexe[10];
    char ville[30];
    char email[50];
    char telephone[15];
    int pmr;
    int newsletter;
    int points;
} passager;

passager chercher(char *filename, char *cin);
int ajouter(char *filename, passager p);
int modifier(char *filename, char *cin, passager nouv);
int supprimer(char *filename, char *cin);
int trier(char *filename, int ordre);
int rechercher(char *fichier, char *valeur, char *sortie);
void niveau_fidelite(int points, char *niveau);
int remise_fidelite(int points);
int ajouter_points(char *filename, char *cin, float montant);
int n_chiffres(char *s, int n);
int valider_cin(char *cin);
int valider_telephone(char *tel);
int valider_email(char *email);
int valider_date(Date d);
void vider(GtkWidget *liste);
void afficher_passagers(GtkWidget *liste, char *fichier);

#endif
