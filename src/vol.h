#ifndef VOL_H
#define VOL_H

#include <stdio.h>

typedef struct {
    int jour;
    int mois;
    int annee;
} Date;

typedef struct {
    int heure;
    int minute;
} Heure;

typedef struct {
    char numero[10];        /* numero du vol (unique)                    */
    char depart[30];        /* ville de depart, ex : Tunis               */
    char destination[30];   /* ville de destination, ex : Paris          */
    char aeroport_dep[5];   /* code de l'aeroport de depart, ex : TUN    */
    char aeroport_arr[5];   /* code de l'aeroport d'arrivee, ex : CDG    */
    Date date;              /* date de depart                            */
    Date date_arr;          /* date d'arrivee : le meme jour ou apres     */
    Heure heure_dep;        /* heure de depart                           */
    Heure heure_arr;        /* heure d'arrivee                           */
    int duree;              /* en minutes, calculee automatiquement      */
    int passagers;          /* nombre de passagers prevus                */
    char avion[15];         /* immatriculation de l'avion, "-" si aucun  */
    char statut[15];        /* Programme ou Annule                       */
} Vol;

/* ===== En tant qu'administrateur ===== */
/* Ajouter, modifier, supprimer et rechercher un vol */
int ajouter_vol(char *fichier, char *fichier_aeroports, Vol v);
int modifier_vol(char *fichier, char *fichier_aeroports, char *fichier_avions, Vol v);
int supprimer_vol(char *fichier, char *numero);
Vol rechercher_vol(char *fichier, char *numero);
/* Lire le vol suivant d'un fichier ouvert : retourne 1 si un vol a ete lu, 0 a la fin */
int lire_vol(FILE *f, Vol *v);
/* Lire tous les vols d'un fichier dans un tableau (pour remplir les tableaux de l'interface) :
   retourne le nombre de vols lus */
int charger_vols(char *fichier, Vol tab[], int max);
/* Rechercher ou filtrage des vols selon un ou plusieurs criteres */
int filtrer_vols(char *fichier, char *resultat, char *depart, char *destination, Date date, int exclure_annules);

/* ===== Controles et calcul ===== */
int verifier_saisie(Vol v);
int verifier_date(Date d);
long en_minutes(Date d, Heure h);
int calculer_duree(Vol v);
int jours_du_mois(int mois, int annee);

/* ===== Fonction specifique : affectation d'un avion ===== */
/* liste des avions operationnels (pour la liste deroulante de l'interface) : retourne leur nombre */
int lister_avions(char *fichier_avions, char ids[][15], char modeles[][30], int capacites[], int max);
int capacite_avion(char *fichier_avions, char *id_avion);
int avion_disponible(char *fichier_vols, char *fichier_avions, char *id_avion, Vol v);
int affecter_avion(char *fichier_vols, char *numero, char *fichier_avions, char *id_avion);

/* ===== Option 1 : controles de coherence ===== */
int aeroport_ouvert(char *fichier_aeroports, char *code);
int verifier_coherence(Vol v, char *fichier_aeroports);

/* ===== Option 2 : annulation en cascade ===== */
int annuler_vol(char *fichier_vols, char *numero, char *fichier_reservations, char *fichier_affectations);

#endif
