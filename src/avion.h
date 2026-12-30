#ifndef AVION_H_INCLUDED
#define AVION_H_INCLUDED

/* ===================================================================
   Module 5 : gestion des avions - Carthage Airways
   Fichier avions.txt, une ligne par avion :
   immat modele capacite etat id places_reservees jr mr ar je me ae heures
   ex : TS-IMA Airbus_A320 180 Operationnel AV001 120 10 6 2026 10 12 2026 15400
   (les 4 premiers champs sont ceux que lit le module Vols)
   =================================================================== */

#define FICHIER_AVIONS        "avions.txt"
#define FICHIER_AFFECTATIONS_AVIONS "affectations_avions.txt"
#define FICHIER_AVIONS_DISPO  "avions_disponibles.txt"
#define FICHIER_AVIONS_FILTRE "avions_filtre.txt"

#define ETAT_OPERATIONNEL "Operationnel"
#define ETAT_MAINTENANCE  "En_Maintenance"
#define ETAT_INDISPONIBLE "Indisponible"

typedef struct {
    int jour;
    int mois;
    int annee;
} DateAvion;

typedef struct {
    int jour, mois, annee;
    int heure, minute;
} Instant;                      /* debut ou fin d'un creneau de vol */

typedef struct {
    char immat[15];             /* immatriculation, unique : TS-IMA */
    char modele[30];            /* sans espace : Airbus_A320        */
    int  capacite;              /* nombre de places maximum         */
    char etat[20];              /* Operationnel, En_Maintenance, Indisponible */
    char id[10];                /* identifiant, unique : AV001      */
    int  places_reservees;
    DateAvion revision;         /* derniere revision                */
    DateAvion echeance;         /* prochaine echeance de maintenance */
    long heures_vol;            /* heures de vol cumulees           */
} Avion;

/* lecture / ecriture d'une ligne */
int  lire_avion(FILE *f, Avion *a);
void ecrire_avion(FILE *f, Avion a);

/* CRUD : 1 = ok ; 0 = introuvable ; -1 = ID deja utilise ; -2 = immatriculation deja utilisee */
int ajouter_avion(char *fichier, Avion a);
int modifier_avion(char *fichier, char *id, Avion nouv);
int supprimer_avion(char *fichier, char *id);
int chercher_avion(char *fichier, char *texte, Avion *a);       /* par ID ou immatriculation */

/* controles */
int date_avion_valide(DateAvion d);
int comparer_dates_avion(DateAvion d1, DateAvion d2);            /* <0, 0, >0 */
int controle_avion(Avion a, char *message);                       /* 1 = saisie correcte */
int places_disponibles(Avion a);                                  /* CapaciteMax - PlacesReservees */

/* recherche et filtres : renvoient le nombre d'avions ecrits dans dest */
int filtrer_avions(char *src, char *dest, char *modele, int capacite_min, char *etat);
int rechercher_avions(char *src, char *dest, int critere, char *texte,
                      char *etat, int places_seulement);           /* critere : 0 immat, 1 modele, 2 id */

/* disponibilite sur un creneau */
int creneaux_se_chevauchent(Instant d1, Instant f1, Instant d2, Instant f2);
int avion_libre(char *fichier_aff, char *immat, Instant debut, Instant fin);
int avions_disponibles(char *fichier_avions, char *fichier_aff, char *dest,
                       int passagers, Instant debut, Instant fin);
int reserver_creneau_avion(char *fichier_avions, char *fichier_aff, char *immat,
                           char *vol, Instant debut, Instant fin);  /* 1 ok, 0 introuvable, -1 pas libre */

/* maintenance : passe en En_Maintenance les avions dont l'echeance est atteinte.
   Renvoie le nombre d'avions qui viennent d'y passer ; *total recoit le nombre en maintenance */
int verifier_maintenances(char *fichier, DateAvion aujourdhui, int *total);
DateAvion date_du_jour(void);

#endif
