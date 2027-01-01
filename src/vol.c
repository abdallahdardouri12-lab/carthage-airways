#include <stdio.h>
#include <string.h>
#include "vol.h"

/* Format d'une ligne du fichier des vols :
   numero depart destination aeroport_dep aeroport_arr date_dep heure_dep date_arr heure_arr duree passagers avion statut
   exemple : VL001 Tunis Paris TUN CDG 12/11/2026 08:30 12/11/2026 11:00 150 150 TS-IMA Programme */

/* moment (date + heure) en minutes depuis le 01/01/2000 : permet de comparer deux moments
   meme s'ils ne sont pas le meme jour */
long en_minutes(Date d, Heure h)
{
    long jours = d.jour;
    int i;

    for (i = 2000; i < d.annee; i++) {
        if (jours_du_mois(2, i) == 29)
            jours = jours + 366;
        else
            jours = jours + 365;
    }
    for (i = 1; i < d.mois; i++)
        jours = jours + jours_du_mois(i, d.annee);
    return jours * 1440 + h.heure * 60 + h.minute;
}

/* retourne la date du lendemain */
Date jour_suivant(Date d)
{
    d.jour++;
    if (d.jour > jours_du_mois(d.mois, d.annee)) {
        d.jour = 1;
        d.mois++;
    }
    if (d.mois > 12) {
        d.mois = 1;
        d.annee++;
    }
    return d;
}

/* lit un vol dans une ligne de texte : retourne 1 si la ligne est correcte, 0 sinon */
int lire_ligne(char *ligne, Vol *v)
{
    int r = sscanf(ligne, "%9s %29s %29s %4s %4s %d/%d/%d %d:%d %d/%d/%d %d:%d %d %d %14s %14s",
                   v->numero, v->depart, v->destination, v->aeroport_dep, v->aeroport_arr,
                   &v->date.jour, &v->date.mois, &v->date.annee,
                   &v->heure_dep.heure, &v->heure_dep.minute,
                   &v->date_arr.jour, &v->date_arr.mois, &v->date_arr.annee,
                   &v->heure_arr.heure, &v->heure_arr.minute,
                   &v->duree, &v->passagers, v->avion, v->statut);
    if (r == 19)
        return 1;

    /* ancien format, sans date d'arrivee : on la deduit des heures */
    r = sscanf(ligne, "%9s %29s %29s %4s %4s %d/%d/%d %d:%d %d:%d %d %d %14s %14s",
               v->numero, v->depart, v->destination, v->aeroport_dep, v->aeroport_arr,
               &v->date.jour, &v->date.mois, &v->date.annee,
               &v->heure_dep.heure, &v->heure_dep.minute,
               &v->heure_arr.heure, &v->heure_arr.minute,
               &v->duree, &v->passagers, v->avion, v->statut);
    if (r != 16)
        return 0;
    v->date_arr = v->date;
    if (en_minutes(v->date_arr, v->heure_arr) < en_minutes(v->date, v->heure_dep))
        v->date_arr = jour_suivant(v->date);
    return 1;
}

/* lit le vol suivant du fichier (les lignes mal ecrites sont ignorees) :
   retourne 1 si un vol a ete lu, 0 a la fin du fichier */
int lire_vol(FILE *f, Vol *v)
{
    char ligne[300];

    while (fgets(ligne, 300, f) != NULL) {
        if (lire_ligne(ligne, v))
            return 1;
    }
    return 0;
}

/* ecrit un vol dans le fichier */
void ecrire_vol(FILE *f, Vol v)
{
    fprintf(f, "%s %s %s %s %s %02d/%02d/%04d %02d:%02d %02d/%02d/%04d %02d:%02d %d %d %s %s\n",
            v.numero, v.depart, v.destination, v.aeroport_dep, v.aeroport_arr,
            v.date.jour, v.date.mois, v.date.annee,
            v.heure_dep.heure, v.heure_dep.minute,
            v.date_arr.jour, v.date_arr.mois, v.date_arr.annee,
            v.heure_arr.heure, v.heure_arr.minute,
            v.duree, v.passagers, v.avion, v.statut);
}

/* ------------------------------------------------------------------ */
/* La durée du vol doit être calculée automatiquement à partir de la date et de l'heure
   de départ et de la date et de l'heure d'arrivée.
   Exemple : depart le 20/01 a 23:00, arrivee le 21/01 a 01:00 -> 120 minutes.
   retourne la duree en minutes, -1 si l'arrivee n'est pas apres le depart */
int calculer_duree(Vol v)
{
    long duree = en_minutes(v.date_arr, v.heure_arr) - en_minutes(v.date, v.heure_dep);

    if (duree <= 0)
        return -1;
    return duree;
}

int jours_du_mois(int mois, int annee)
{
    if (mois == 2) {
        if ((annee % 4 == 0 && annee % 100 != 0) || annee % 400 == 0)
            return 29;
        return 28;
    }
    if (mois == 4 || mois == 6 || mois == 9 || mois == 11)
        return 30;
    return 31;
}

/* ------------------------------------------------------------------ */
/* retourne 1 si la date existe, 0 sinon (exemple : 31/02) */
int verifier_date(Date d)
{
    if (d.mois < 1 || d.mois > 12 || d.annee < 2000 || d.annee > 2100)
        return 0;
    if (d.jour < 1 || d.jour > jours_du_mois(d.mois, d.annee))
        return 0;
    return 1;
}

/* ... ainsi que la réalisation des contrôles de saisie nécessaires.
   retourne 1 si la saisie est correcte, 0 sinon */
int verifier_saisie(Vol v)
{
    if (strlen(v.numero) == 0 || strlen(v.depart) == 0 || strlen(v.destination) == 0)
        return 0;
    if (strlen(v.aeroport_dep) == 0 || strlen(v.aeroport_arr) == 0)
        return 0;
    if (strchr(v.numero, ' ') || strchr(v.depart, ' ') || strchr(v.destination, ' '))
        return 0;
    if (strchr(v.aeroport_dep, ' ') || strchr(v.aeroport_arr, ' '))
        return 0;
    if (v.passagers <= 0)
        return 0;
    if (verifier_date(v.date) == 0 || verifier_date(v.date_arr) == 0)
        return 0;
    if (v.heure_dep.heure < 0 || v.heure_dep.heure > 23 || v.heure_dep.minute < 0 || v.heure_dep.minute > 59)
        return 0;
    if (v.heure_arr.heure < 0 || v.heure_arr.heure > 23 || v.heure_arr.minute < 0 || v.heure_arr.minute > 59)
        return 0;
    return 1;
}

/* fichier des aeroports : code ville ouvert (1 ou 0), exemple : TUN Tunis 1
   retourne 1 si l'aeroport existe et est ouvert, 0 sinon */
int aeroport_ouvert(char *fichier_aeroports, char *code)
{
    FILE *f = fopen(fichier_aeroports, "r");
    char c[10], ville[30];
    int ouvert, resultat = 0;

    if (f == NULL)
        return 0;
    while (fscanf(f, "%s %s %d", c, ville, &ouvert) == 3) {
        if (strcmp(c, code) == 0)
            resultat = ouvert;
    }
    fclose(f);
    return resultat;
}

/* ------------------------------------------------------------------ */
/* Option 1 – Contrôles de cohérence : lors de la création ou de la modification d'un vol,
   vérifier automatiquement la cohérence des informations saisies : la ville de départ doit
   être différente de la destination, l'heure d'arrivée doit être postérieure à l'heure de
   départ, les aéroports sélectionnés doivent être ouverts, et la durée du vol doit être
   calculée automatiquement à partir des horaires saisis.
   retourne 1 : coherent, -3 : ville de depart = destination,
   -4 : arrivee (date et heure) pas apres le depart, -5 : aeroport ferme ou inconnu */
int verifier_coherence(Vol v, char *fichier_aeroports)
{
    if (strcmp(v.depart, v.destination) == 0)
        return -3;
    if (calculer_duree(v) == -1)
        return -4;
    if (aeroport_ouvert(fichier_aeroports, v.aeroport_dep) == 0 || aeroport_ouvert(fichier_aeroports, v.aeroport_arr) == 0)
        return -5;
    return 1;
}

/* ------------------------------------------------------------------ */
/* Ajouter un vol. L'application doit garantir l'unicité des vols saisis ainsi que la
   réalisation des contrôles de saisie nécessaires (+ option 1 : contrôles de cohérence).
   retourne 1 : ajoute, 0 : erreur de fichier, -1 : numero deja utilise (unicite),
   -2 : saisie invalide, -3 / -4 / -5 : incoherence (voir verifier_coherence) */
int ajouter_vol(char *fichier, char *fichier_aeroports, Vol v)
{
    FILE *f;
    Vol t;
    int c;

    if (verifier_saisie(v) == 0)
        return -2;
    c = verifier_coherence(v, fichier_aeroports);
    if (c != 1)
        return c;
    v.duree = calculer_duree(v);

    f = fopen(fichier, "r");
    if (f != NULL) {
        while (lire_vol(f, &t)) {
            if (strcmp(t.numero, v.numero) == 0) {
                fclose(f);
                return -1;
            }
        }
        fclose(f);
    }

    strcpy(v.avion, "-");
    strcpy(v.statut, "Programme");
    f = fopen(fichier, "a");
    if (f == NULL)
        return 0;
    ecrire_vol(f, v);
    fclose(f);
    return 1;
}

/* Modifier un vol (le vol est retrouve grace a son numero ; son avion et son statut ne changent pas).
   retourne 1 : modifie, 0 : vol introuvable ou erreur de fichier,
   -2 : saisie invalide, -3 / -4 / -5 : incoherence (voir verifier_coherence),
   -6 : vol annule (un vol annule ne peut plus etre modifie),
   -7 : l'avion deja affecte n'a pas assez de places */
int modifier_vol(char *fichier, char *fichier_aeroports, char *fichier_avions, Vol v)
{
    FILE *f, *f2;
    Vol t;
    char ligne[300];
    int tr = 0, c;

    if (verifier_saisie(v) == 0)
        return -2;
    c = verifier_coherence(v, fichier_aeroports);
    if (c != 1)
        return c;
    v.duree = calculer_duree(v);

    f = fopen(fichier, "r");
    f2 = fopen("nouv.txt", "w");
    if (f == NULL || f2 == NULL) {
        if (f) fclose(f);
        if (f2) fclose(f2);
        return 0;
    }
    while (fgets(ligne, 300, f) != NULL) {
        if (lire_ligne(ligne, &t) == 0) {
            fputs(ligne, f2);            /* ligne mal ecrite : on la garde telle quelle */
            continue;
        }
        if (strcmp(t.numero, v.numero) == 0) {
            if (strcmp(t.statut, "Annule") == 0) {
                ecrire_vol(f2, t);
                tr = -6;
            } else if (strcmp(t.avion, "-") != 0 && capacite_avion(fichier_avions, t.avion) < v.passagers) {
                ecrire_vol(f2, t);
                tr = -7;
            } else {
                strcpy(v.avion, t.avion);
                strcpy(v.statut, t.statut);
                ecrire_vol(f2, v);
                tr = 1;
            }
        } else {
            ecrire_vol(f2, t);
        }
    }
    fclose(f);
    fclose(f2);
    remove(fichier);
    rename("nouv.txt", fichier);
    return tr;
}

/* Supprimer un vol. retourne 1 : supprime, 0 : vol introuvable ou erreur de fichier */
int supprimer_vol(char *fichier, char *numero)
{
    FILE *f, *f2;
    Vol t;
    char ligne[300];
    int tr = 0;

    f = fopen(fichier, "r");
    f2 = fopen("nouv.txt", "w");
    if (f == NULL || f2 == NULL) {
        if (f) fclose(f);
        if (f2) fclose(f2);
        return 0;
    }
    while (fgets(ligne, 300, f) != NULL) {
        if (lire_ligne(ligne, &t) == 0) {
            fputs(ligne, f2);            /* ligne mal ecrite : on la garde telle quelle */
            continue;
        }
        if (strcmp(t.numero, numero) == 0)
            tr = 1;
        else
            ecrire_vol(f2, t);
    }
    fclose(f);
    fclose(f2);
    remove(fichier);
    rename("nouv.txt", fichier);
    return tr;
}

/* Rechercher un vol (par son numero). Retourne le vol avec tous ses details
   (horaires de depart et d'arrivee, duree...) ; si le vol n'existe pas, son numero est vide */
Vol rechercher_vol(char *fichier, char *numero)
{
    FILE *f = fopen(fichier, "r");
    Vol v, vide;

    strcpy(vide.numero, "");
    if (f == NULL)
        return vide;
    while (lire_vol(f, &v)) {
        if (strcmp(v.numero, numero) == 0) {
            fclose(f);
            return v;
        }
    }
    fclose(f);
    return vide;
}

/* Lire tous les vols d'un fichier dans un tableau (utilise par l'interface pour remplir
   les tableaux, apres ajouter_vol, filtrer_vols...). retourne le nombre de vols lus */
int charger_vols(char *fichier, Vol tab[], int max)
{
    FILE *f = fopen(fichier, "r");
    int nb = 0;

    if (f == NULL)
        return 0;
    while (nb < max && lire_vol(f, &tab[nb]))
        nb++;
    fclose(f);
    return nb;
}

/* Rechercher ou filtrage des vols selon un ou plusieurs critères (ville de départ,
   destination, date de depart). Les vols trouves sont ecrits dans le fichier "resultat".
   Un critere est ignore si depart ou destination vaut "" ou si date.jour vaut 0.
   Passager : exclure_annules = 1 (les vols annules ne sont pas proposes).
   retourne le nombre de vols trouves, -1 si erreur de fichier */
int filtrer_vols(char *fichier, char *resultat, char *depart, char *destination, Date date, int exclure_annules)
{
    FILE *f = fopen(fichier, "r");
    FILE *r = fopen(resultat, "w");
    Vol v;
    int nb = 0;

    if (r == NULL) {
        if (f) fclose(f);
        return -1;
    }
    if (f == NULL) {
        fclose(r);
        return 0;
    }
    while (lire_vol(f, &v)) {
        if (strlen(depart) > 0 && strcmp(v.depart, depart) != 0)
            continue;
        if (strlen(destination) > 0 && strcmp(v.destination, destination) != 0)
            continue;
        if (date.jour != 0 && (v.date.jour != date.jour || v.date.mois != date.mois || v.date.annee != date.annee))
            continue;
        if (exclure_annules == 1 && strcmp(v.statut, "Annule") == 0)
            continue;
        ecrire_vol(r, v);
        nb++;
    }
    fclose(f);
    fclose(r);
    return nb;
}

/* ------------------------------------------------------------------ */
/* avions.txt peut contenir d'autres champs apres l'etat (module avions) : on lit ligne par ligne */
static int lire_avion_vol(FILE *f, char *id, char *modele, int *capacite, char *etat)
{
    char ligne[300];
    while (fgets(ligne, 300, f) != NULL)
        if (sscanf(ligne, "%14s %29s %d %19s", id, modele, capacite, etat) == 4)
            return 1;
    return 0;
}

/* fichier des avions : immatriculation modele capacite etat, exemple : TS-IMA Airbus_A320 180 Operationnel
   Liste des avions operationnels (remplit les tableaux ids, modeles, capacites) :
   retourne le nombre d'avions operationnels */
int lister_avions(char *fichier_avions, char ids[][15], char modeles[][30], int capacites[], int max)
{
    FILE *f = fopen(fichier_avions, "r");
    char id[15], modele[30], etat[20];
    int capacite, nb = 0;

    if (f == NULL)
        return 0;
    while (nb < max && lire_avion_vol(f, id, modele, &capacite, etat)) {
        if (strcmp(etat, "Operationnel") == 0) {
            strcpy(ids[nb], id);
            strcpy(modeles[nb], modele);
            capacites[nb] = capacite;
            nb++;
        }
    }
    fclose(f);
    return nb;
}

/* retourne la capacite de l'avion, -1 si l'avion n'existe pas */
int capacite_avion(char *fichier_avions, char *id_avion)
{
    FILE *f = fopen(fichier_avions, "r");
    char id[15], modele[30], etat[20];
    int capacite;

    if (f == NULL)
        return -1;
    while (lire_avion_vol(f, id, modele, &capacite, etat)) {
        if (strcmp(id, id_avion) == 0) {
            fclose(f);
            return capacite;
        }
    }
    fclose(f);
    return -1;
}

/* un avion est disponible s'il est "Operationnel" et s'il n'est pas deja affecte a un autre vol
   (non annule) qui se passe en meme temps, meme si un des vols passe minuit. retourne 1 ou 0 */
int avion_disponible(char *fichier_vols, char *fichier_avions, char *id_avion, Vol v)
{
    FILE *f;
    Vol t;
    char id[15], modele[30], etat[20];
    int capacite, operationnel = 0;
    long debut, fin, debut_t, fin_t;

    f = fopen(fichier_avions, "r");
    if (f == NULL)
        return 0;
    while (lire_avion_vol(f, id, modele, &capacite, etat)) {
        if (strcmp(id, id_avion) == 0 && strcmp(etat, "Operationnel") == 0)
            operationnel = 1;
    }
    fclose(f);
    if (operationnel == 0)
        return 0;

    debut = en_minutes(v.date, v.heure_dep);
    fin = en_minutes(v.date_arr, v.heure_arr);
    f = fopen(fichier_vols, "r");
    if (f == NULL)
        return 0;
    while (lire_vol(f, &t)) {
        debut_t = en_minutes(t.date, t.heure_dep);
        fin_t = en_minutes(t.date_arr, t.heure_arr);
        if (strcmp(t.numero, v.numero) != 0 && strcmp(t.avion, id_avion) == 0 && strcmp(t.statut, "Annule") != 0
            && debut_t < fin && debut < fin_t) {
            fclose(f);
            return 0;
        }
    }
    fclose(f);
    return 1;
}

/* Affectation d'un avion : permettre à l'administrateur d'affecter un avion disponible à un vol
   en enregistrant l'avion sélectionné et en vérifiant automatiquement que sa capacité est
   suffisante pour le nombre de passagers prévus.
   retourne 1 : avion affecte, 0 : vol introuvable, -1 : avion introuvable,
   -2 : capacite insuffisante, -3 : avion non disponible, -4 : vol annule */
int affecter_avion(char *fichier_vols, char *numero, char *fichier_avions, char *id_avion)
{
    FILE *f, *f2;
    Vol t;
    char ligne[300];
    int capacite;

    t = rechercher_vol(fichier_vols, numero);
    if (strlen(t.numero) == 0)
        return 0;
    if (strcmp(t.statut, "Annule") == 0)
        return -4;
    capacite = capacite_avion(fichier_avions, id_avion);
    if (capacite == -1)
        return -1;
    if (capacite < t.passagers)
        return -2;
    if (avion_disponible(fichier_vols, fichier_avions, id_avion, t) == 0)
        return -3;

    f = fopen(fichier_vols, "r");
    f2 = fopen("nouv.txt", "w");
    if (f == NULL || f2 == NULL) {
        if (f) fclose(f);
        if (f2) fclose(f2);
        return 0;
    }
    while (fgets(ligne, 300, f) != NULL) {
        if (lire_ligne(ligne, &t) == 0) {
            fputs(ligne, f2);            /* ligne mal ecrite : on la garde telle quelle */
            continue;
        }
        if (strcmp(t.numero, numero) == 0)
            strcpy(t.avion, id_avion);
        ecrire_vol(f2, t);
    }
    fclose(f);
    fclose(f2);
    remove(fichier_vols);
    rename("nouv.txt", fichier_vols);
    return 1;
}

/* ------------------------------------------------------------------ */
/* fichier des reservations (format du module reservations) :
   id id_passager id_vol jour mois annee hD mD hA mA classe siege repas pmr bagages prix_base prix_total statut
   exemple : R001 12345678 VL004 15 11 2026 18 30 22 10 Economique 12A 0 0 0 300.00 300.00 Confirmee
   les reservations du vol passent a "Annulee" (le statut est le dernier mot de la ligne) ;
   retourne 1 (ou 0 si erreur de fichier) */
int annuler_reservations(char *fichier, char *numero)
{
    FILE *f = fopen(fichier, "r");
    FILE *f2;
    char ligne[300], id[30], passager[30], vol[30];
    char *statut;

    if (f == NULL)
        return 1;                    /* pas de fichier : aucune reservation a annuler */
    f2 = fopen("nouv.txt", "w");
    if (f2 == NULL) {
        fclose(f);
        return 0;
    }
    while (fgets(ligne, 300, f) != NULL) {
        if (sscanf(ligne, "%29s %29s %29s", id, passager, vol) == 3 && strcmp(vol, numero) == 0) {
            statut = strrchr(ligne, ' ');        /* dernier espace : juste avant le statut */
            if (statut != NULL)
                strcpy(statut, " Annulee\n");
        }
        fputs(ligne, f2);
    }
    fclose(f);
    fclose(f2);
    remove(fichier);
    rename("nouv.txt", fichier);
    return 1;
}

/* fichier des affectations du personnel (format du module personnel navigant) :
   id_personnel;numero_vol;jour;mois;annee;duree;statut        exemple : P001;VL001;20;1;2027;2.50;1
   les membres affectes au vol sont liberes : leur affectation passe au statut 3 (annule) ;
   retourne 1 (ou 0 si erreur de fichier) */
int liberer_equipage(char *fichier, char *numero)
{
    FILE *f = fopen(fichier, "r");
    FILE *f2;
    char ligne[300], id[30], vol[30];
    char *statut;

    if (f == NULL)
        return 1;                    /* pas de fichier : aucun membre a liberer */
    f2 = fopen("nouv.txt", "w");
    if (f2 == NULL) {
        fclose(f);
        return 0;
    }
    while (fgets(ligne, 300, f) != NULL) {
        if (sscanf(ligne, "%29[^;];%29[^;];", id, vol) == 2 && strcmp(vol, numero) == 0) {
            statut = strrchr(ligne, ';');        /* dernier point-virgule : juste avant le statut */
            strcpy(statut, ";3\n");
        }
        fputs(ligne, f2);
    }
    fclose(f);
    fclose(f2);
    remove(fichier);
    rename("nouv.txt", fichier);
    return 1;
}

/* Option 2 – Annulation en cascade : lors de l'annulation d'un vol, annuler automatiquement
   les réservations qui lui sont associées, puis libérer l'avion et les membres d'équipage
   affectés à ce vol.
   retourne 1 : vol annule, 0 : vol introuvable ou erreur de fichier, -1 : vol deja annule */
int annuler_vol(char *fichier_vols, char *numero, char *fichier_reservations, char *fichier_affectations)
{
    FILE *f, *f2;
    Vol t;
    char ligne[300];

    t = rechercher_vol(fichier_vols, numero);
    if (strlen(t.numero) == 0)
        return 0;
    if (strcmp(t.statut, "Annule") == 0)
        return -1;

    /* 1) les reservations associees au vol sont annulees */
    if (annuler_reservations(fichier_reservations, numero) == 0)
        return 0;

    /* 2) l'avion est libere et le vol passe a "Annule" */
    f = fopen(fichier_vols, "r");
    f2 = fopen("nouv.txt", "w");
    if (f == NULL || f2 == NULL) {
        if (f) fclose(f);
        if (f2) fclose(f2);
        return 0;
    }
    while (fgets(ligne, 300, f) != NULL) {
        if (lire_ligne(ligne, &t) == 0) {
            fputs(ligne, f2);            /* ligne mal ecrite : on la garde telle quelle */
            continue;
        }
        if (strcmp(t.numero, numero) == 0) {
            strcpy(t.statut, "Annule");
            strcpy(t.avion, "-");
        }
        ecrire_vol(f2, t);
    }
    fclose(f);
    fclose(f2);
    remove(fichier_vols);
    rename("nouv.txt", fichier_vols);

    /* 3) les membres d'equipage affectes au vol sont liberes */
    if (liberer_equipage(fichier_affectations, numero) == 0)
        return 0;
    return 1;
}
