#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "avion.h"

/* ---------------- lecture / ecriture ---------------- */

int lire_avion(FILE *f, Avion *a)
{
    return fscanf(f, "%14s %29s %d %19s %9s %d %d %d %d %d %d %d %ld",
                  a->immat, a->modele, &a->capacite, a->etat, a->id,
                  &a->places_reservees,
                  &a->revision.jour, &a->revision.mois, &a->revision.annee,
                  &a->echeance.jour, &a->echeance.mois, &a->echeance.annee,
                  &a->heures_vol) == 13;
}

void ecrire_avion(FILE *f, Avion a)
{
    fprintf(f, "%s %s %d %s %s %d %d %d %d %d %d %d %ld\n",
            a.immat, a.modele, a.capacite, a.etat, a.id, a.places_reservees,
            a.revision.jour, a.revision.mois, a.revision.annee,
            a.echeance.jour, a.echeance.mois, a.echeance.annee, a.heures_vol);
}

/* remplace les espaces par des _ (le fichier est lu mot par mot) */
static void sans_espace(char *s)
{
    int i;
    for (i = 0; s[i] != '\0'; i++)
        if (s[i] == ' ')
            s[i] = '_';
}

/* recherche sans tenir compte des majuscules */
static int contient(char *texte, char *motif)
{
    char a[60], b[60];
    int i;

    if (motif == NULL || strlen(motif) == 0)
        return 1;
    for (i = 0; texte[i] != '\0' && i < 59; i++) a[i] = tolower((unsigned char) texte[i]);
    a[i] = '\0';
    for (i = 0; motif[i] != '\0' && i < 59; i++) b[i] = tolower((unsigned char) motif[i]);
    b[i] = '\0';
    return strstr(a, b) != NULL;
}

/* ---------------- controles ---------------- */

int date_avion_valide(DateAvion d)
{
    int jours[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (d.annee < 1950 || d.annee > 2100) return 0;
    if (d.mois < 1 || d.mois > 12)        return 0;
    if ((d.annee % 4 == 0 && d.annee % 100 != 0) || d.annee % 400 == 0)
        jours[1] = 29;
    return d.jour >= 1 && d.jour <= jours[d.mois - 1];
}

int comparer_dates_avion(DateAvion d1, DateAvion d2)
{
    if (d1.annee != d2.annee) return d1.annee - d2.annee;
    if (d1.mois != d2.mois)   return d1.mois - d2.mois;
    return d1.jour - d2.jour;
}

int controle_avion(Avion a, char *message)
{
    if (strlen(a.id) == 0)        { strcpy(message, "Identifiant obligatoire.");           return 0; }
    if (strlen(a.immat) == 0)     { strcpy(message, "Immatriculation obligatoire.");       return 0; }
    if (strlen(a.modele) == 0)    { strcpy(message, "Modele obligatoire.");                return 0; }
    if (a.capacite <= 0)          { strcpy(message, "La capacite doit etre superieure a 0."); return 0; }
    if (a.places_reservees < 0 || a.places_reservees > a.capacite)
                                  { strcpy(message, "Places reservees entre 0 et la capacite."); return 0; }
    if (!date_avion_valide(a.revision)) { strcpy(message, "Date de revision invalide.");   return 0; }
    if (!date_avion_valide(a.echeance)) { strcpy(message, "Date d'echeance invalide.");    return 0; }
    if (comparer_dates_avion(a.echeance, a.revision) <= 0)
                                  { strcpy(message, "L'echeance doit etre apres la revision."); return 0; }
    if (a.heures_vol < 0)         { strcpy(message, "Heures de vol invalides.");           return 0; }
    strcpy(message, "Saisie correcte.");
    return 1;
}

int places_disponibles(Avion a)
{
    return a.capacite - a.places_reservees;
}

/* ---------------- CRUD ---------------- */

/* 1 si l'ID ou l'immatriculation existe deja (sauf pour l'avion id_exclu) */
static int existe_deja(char *fichier, char *id, char *immat, char *id_exclu, int *cause)
{
    FILE *f = fopen(fichier, "r");
    Avion a;

    if (f == NULL)
        return 0;
    while (lire_avion(f, &a))
    {
        if (id_exclu != NULL && strcmp(a.id, id_exclu) == 0)
            continue;
        if (strcmp(a.id, id) == 0)       { *cause = -1; fclose(f); return 1; }
        if (strcmp(a.immat, immat) == 0) { *cause = -2; fclose(f); return 1; }
    }
    fclose(f);
    return 0;
}

int ajouter_avion(char *fichier, Avion a)
{
    FILE *f;
    int cause = 0;

    sans_espace(a.modele);
    if (existe_deja(fichier, a.id, a.immat, NULL, &cause))
        return cause;
    f = fopen(fichier, "a");
    if (f == NULL)
        return 0;
    ecrire_avion(f, a);
    fclose(f);
    return 1;
}

int modifier_avion(char *fichier, char *id, Avion nouv)
{
    FILE *f, *tmp;
    Avion a;
    int trouve = 0, cause = 0;

    sans_espace(nouv.modele);
    strcpy(nouv.id, id);                         /* l'identifiant ne change pas */
    if (existe_deja(fichier, nouv.id, nouv.immat, id, &cause))
        return cause;

    f = fopen(fichier, "r");
    if (f == NULL)
        return 0;
    tmp = fopen("temp_avions.txt", "w");
    if (tmp == NULL) { fclose(f); return 0; }

    while (lire_avion(f, &a))
    {
        if (strcmp(a.id, id) == 0) { ecrire_avion(tmp, nouv); trouve = 1; }
        else                         ecrire_avion(tmp, a);
    }
    fclose(f);
    fclose(tmp);
    remove(fichier);
    rename("temp_avions.txt", fichier);
    return trouve;
}

int supprimer_avion(char *fichier, char *id)
{
    FILE *f, *tmp;
    Avion a;
    int trouve = 0;

    f = fopen(fichier, "r");
    if (f == NULL)
        return 0;
    tmp = fopen("temp_avions.txt", "w");
    if (tmp == NULL) { fclose(f); return 0; }

    while (lire_avion(f, &a))
    {
        if (strcmp(a.id, id) == 0) trouve = 1;
        else                       ecrire_avion(tmp, a);
    }
    fclose(f);
    fclose(tmp);
    remove(fichier);
    rename("temp_avions.txt", fichier);
    return trouve;
}

int chercher_avion(char *fichier, char *texte, Avion *res)
{
    FILE *f = fopen(fichier, "r");
    Avion a;

    if (f == NULL)
        return 0;
    while (lire_avion(f, &a))
    {
        if (strcmp(a.id, texte) == 0 || strcmp(a.immat, texte) == 0)
        {
            *res = a;
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

/* ---------------- recherche et filtres ---------------- */

int filtrer_avions(char *src, char *dest, char *modele, int capacite_min, char *etat)
{
    FILE *f = fopen(src, "r"), *r;
    Avion a;
    int n = 0;

    r = fopen(dest, "w");
    if (r == NULL) { if (f) fclose(f); return 0; }
    if (f != NULL)
    {
        while (lire_avion(f, &a))
        {
            if (contient(a.modele, modele) && a.capacite >= capacite_min &&
                (etat == NULL || strlen(etat) == 0 || strcmp(etat, "Tous") == 0 ||
                 strcmp(a.etat, etat) == 0))
            {
                ecrire_avion(r, a);
                n++;
            }
        }
        fclose(f);
    }
    fclose(r);
    return n;
}

int rechercher_avions(char *src, char *dest, int critere, char *texte,
                      char *etat, int places_seulement)
{
    FILE *f = fopen(src, "r"), *r;
    Avion a;
    int n = 0, ok;

    r = fopen(dest, "w");
    if (r == NULL) { if (f) fclose(f); return 0; }
    if (f != NULL)
    {
        while (lire_avion(f, &a))
        {
            if (critere == 0)      ok = contient(a.immat, texte);
            else if (critere == 1) ok = contient(a.modele, texte);
            else                   ok = contient(a.id, texte);

            if (ok && etat != NULL && strlen(etat) > 0 && strcmp(a.etat, etat) != 0) ok = 0;
            if (ok && places_seulement && places_disponibles(a) <= 0)                ok = 0;
            if (ok) { ecrire_avion(r, a); n++; }
        }
        fclose(f);
    }
    fclose(r);
    return n;
}

/* ---------------- disponibilite sur un creneau ---------------- */

static long en_minutes(Instant t)
{
    struct tm d;
    memset(&d, 0, sizeof(d));
    d.tm_mday = t.jour;  d.tm_mon = t.mois - 1;  d.tm_year = t.annee - 1900;
    d.tm_hour = t.heure; d.tm_min = t.minute;    d.tm_isdst = -1;
    return (long) (mktime(&d) / 60);
}

int creneaux_se_chevauchent(Instant d1, Instant f1, Instant d2, Instant f2)
{
    return en_minutes(d1) < en_minutes(f2) && en_minutes(d2) < en_minutes(f1);
}

/* fichier des affectations : immat vol jd md ad hd nd jf mf af hf nf */
static int lire_affectation(FILE *f, char *immat, char *vol, Instant *d, Instant *fi)
{
    return fscanf(f, "%14s %19s %d %d %d %d %d %d %d %d %d %d", immat, vol,
                  &d->jour, &d->mois, &d->annee, &d->heure, &d->minute,
                  &fi->jour, &fi->mois, &fi->annee, &fi->heure, &fi->minute) == 12;
}

int avion_libre(char *fichier_aff, char *immat, Instant debut, Instant fin)
{
    FILE *f = fopen(fichier_aff, "r");
    char im[15], vol[20];
    Instant d, fi;

    if (f == NULL)
        return 1;
    while (lire_affectation(f, im, vol, &d, &fi))
    {
        if (strcmp(im, immat) == 0 && creneaux_se_chevauchent(debut, fin, d, fi))
        {
            fclose(f);
            return 0;
        }
    }
    fclose(f);
    return 1;
}

int avions_disponibles(char *fichier_avions, char *fichier_aff, char *dest,
                       int passagers, Instant debut, Instant fin)
{
    FILE *f = fopen(fichier_avions, "r"), *r;
    Avion a;
    int n = 0;

    r = fopen(dest, "w");
    if (r == NULL) { if (f) fclose(f); return 0; }
    if (f != NULL)
    {
        while (lire_avion(f, &a))
        {
            if (strcmp(a.etat, ETAT_OPERATIONNEL) == 0 &&
                a.capacite >= passagers &&
                avion_libre(fichier_aff, a.immat, debut, fin))
            {
                ecrire_avion(r, a);
                n++;
            }
        }
        fclose(f);
    }
    fclose(r);
    return n;
}

int reserver_creneau_avion(char *fichier_avions, char *fichier_aff, char *immat,
                           char *vol, Instant debut, Instant fin)
{
    Avion a;
    FILE *f;

    if (!chercher_avion(fichier_avions, immat, &a))
        return 0;
    if (strcmp(a.etat, ETAT_OPERATIONNEL) != 0 || !avion_libre(fichier_aff, a.immat, debut, fin))
        return -1;
    f = fopen(fichier_aff, "a");
    if (f == NULL)
        return 0;
    fprintf(f, "%s %s %d %d %d %d %d %d %d %d %d %d\n", a.immat,
            strlen(vol) > 0 ? vol : "-",
            debut.jour, debut.mois, debut.annee, debut.heure, debut.minute,
            fin.jour, fin.mois, fin.annee, fin.heure, fin.minute);
    fclose(f);
    return 1;
}

/* ---------------- maintenance ---------------- */

DateAvion date_du_jour(void)
{
    time_t t = time(NULL);
    struct tm *now = localtime(&t);
    DateAvion d;

    d.jour = now->tm_mday;
    d.mois = now->tm_mon + 1;
    d.annee = now->tm_year + 1900;
    return d;
}

int verifier_maintenances(char *fichier, DateAvion aujourdhui, int *total)
{
    FILE *f, *tmp;
    Avion a;
    int passes = 0;

    *total = 0;
    f = fopen(fichier, "r");
    if (f == NULL)
        return 0;
    tmp = fopen("temp_avions.txt", "w");
    if (tmp == NULL) { fclose(f); return 0; }

    while (lire_avion(f, &a))
    {
        if (strcmp(a.etat, ETAT_OPERATIONNEL) == 0 &&
            comparer_dates_avion(a.echeance, aujourdhui) <= 0)
        {
            strcpy(a.etat, ETAT_MAINTENANCE);    /* echeance atteinte */
            passes++;
        }
        if (strcmp(a.etat, ETAT_MAINTENANCE) == 0)
            (*total)++;
        ecrire_avion(tmp, a);
    }
    fclose(f);
    fclose(tmp);
    remove(fichier);
    rename("temp_avions.txt", fichier);
    return passes;
}
