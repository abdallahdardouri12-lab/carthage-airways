/* vol_interface.c : partie graphique du module "Gestion des vols"
   utilise vol.c (fichiers texte) et outils.c (lecture / ecriture des widgets) */
#include <stdio.h>
#include <string.h>
#include <gtk/gtk.h>

#include "interface.h"
#include "support.h"
#include "outils.h"
#include "vol.h"
#include "vol_interface.h"

#define FICHIER_VOLS_ADMIN    "vols_filtre.txt"
#define FICHIER_VOLS_PASSAGER "vols_passager.txt"
#define MAX_VOLS   200
#define MAX_AVIONS 50

#define COL_TITRE  "#123B5D"
#define COL_ACCENT "#0F8B8D"
#define COL_ERREUR "#B91C1C"

static char num_selectionne[10] = "";      /* vol choisi dans le tableau admin */

/* ---------- outils du module ---------- */

/* petit message : ok = 1 en turquoise, ok = 0 en rouge */
static void message_vol(GtkWidget *w, const char *label, const char *texte, int ok)
{
    char *markup = g_markup_printf_escaped("<span size=\"small\" weight=\"bold\" foreground=\"%s\">%s</span>",
                                           ok ? COL_ACCENT : COL_ERREUR, texte);
    ecrire_markup(w, label, markup);
    g_free(markup);
}

static void grand_texte(GtkWidget *w, const char *label, const char *taille, const char *couleur, const char *texte)
{
    char *markup = g_markup_printf_escaped("<span size=\"%s\" weight=\"bold\" foreground=\"%s\">%s</span>",
                                           taille, couleur, texte);
    ecrire_markup(w, label, markup);
    g_free(markup);
}

static void icone(GtkWidget *w, const char *nom, const char *stock)
{
    gtk_image_set_from_stock(GTK_IMAGE(lookup_widget(w, nom)), stock, GTK_ICON_SIZE_BUTTON);
}

/* "Tunis (TUN)" -> ville "Tunis" et code "TUN" */
static void lire_ville(GtkWidget *w, const char *combo, char *ville, char *code)
{
    char texte[60];
    strcpy(ville, "");
    strcpy(code, "");
    lire_combo(w, combo, texte, sizeof(texte));
    sscanf(texte, "%29s (%4[^)])", ville, code);
}

/* admin = 1 : 11 colonnes ; admin = 0 : 8 colonnes (vue passager) */
static void afficher_vols(GtkWidget *w, const char *tableau, Vol t[], int n, int admin)
{
    const char *titres[] = {"Numéro", "Départ", "Destination", "Date dép.", "Heure dép.",
                            "Date arr.", "Heure arr.", "Durée",
                            "Passagers", "Avion", "Statut"};
    GtkWidget *tv = lookup_widget(w, tableau);
    int nb_colonnes = admin ? 11 : 8;
    const char *l[11];
    char dep[50], arr[50], date_dep[40], date_arr[40], hd[30], ha[30], duree[40], passagers[15];
    int i;

    preparer_tableau(tv, titres, nb_colonnes);
    for (i = 0; i < n; i++) {
        sprintf(dep, "%s (%s)", t[i].depart, t[i].aeroport_dep);
        sprintf(arr, "%s (%s)", t[i].destination, t[i].aeroport_arr);
        sprintf(date_dep, "%02d/%02d/%04d", t[i].date.jour, t[i].date.mois, t[i].date.annee);
        sprintf(date_arr, "%02d/%02d/%04d", t[i].date_arr.jour, t[i].date_arr.mois, t[i].date_arr.annee);
        sprintf(hd, "%02d:%02d", t[i].heure_dep.heure, t[i].heure_dep.minute);
        sprintf(ha, "%02d:%02d", t[i].heure_arr.heure, t[i].heure_arr.minute);
        sprintf(duree, "%d h %02d min", t[i].duree / 60, t[i].duree % 60);
        sprintf(passagers, "%d", t[i].passagers);
        l[0] = t[i].numero; l[1] = dep; l[2] = arr; l[3] = date_dep; l[4] = hd; l[5] = date_arr; l[6] = ha;
        l[7] = duree; l[8] = passagers; l[9] = t[i].avion; l[10] = t[i].statut;
        ajouter_ligne(tv, l, nb_colonnes);
    }
}

static void afficher_tous(GtkWidget *w)
{
    static Vol tab[MAX_VOLS];
    int n = charger_vols(FICHIER_VOLS_APP, tab, MAX_VOLS);
    afficher_vols(w, "treeviewVVols", tab, n, 1);
    actualiser_tableau_de_bord(w);
}

/* ---------- fiche du vol ---------- */

static Vol lire_fiche(GtkWidget *w)
{
    Vol v;
    lire_entry(w, "entryVNumVol", v.numero, sizeof(v.numero));
    lire_ville(w, "comboVDepart", v.depart, v.aeroport_dep);
    lire_ville(w, "comboVDestination", v.destination, v.aeroport_arr);
    v.date.jour = lire_spin(w, "spinJourV");
    v.date.mois = lire_spin(w, "spinMoisV");
    v.date.annee = lire_spin(w, "spinAnneeV");
    v.date_arr.jour = lire_spin(w, "spinJourVArr");
    v.date_arr.mois = lire_spin(w, "spinMoisVArr");
    v.date_arr.annee = lire_spin(w, "spinAnneeVArr");
    v.heure_dep.heure = lire_spin(w, "spinHeureVDep");
    v.heure_dep.minute = lire_spin(w, "spinMinuteVDep");
    v.heure_arr.heure = lire_spin(w, "spinHeureVArr");
    v.heure_arr.minute = lire_spin(w, "spinMinuteVArr");
    v.passagers = lire_spin(w, "spinVPassagers");
    v.duree = 0;
    strcpy(v.avion, "-");
    strcpy(v.statut, "Programme");
    return v;
}

static void remplir_fiche(GtkWidget *w, Vol v)
{
    ecrire_entry(w, "entryVNumVol", v.numero);
    choisir_combo(w, "comboVDepart", v.depart);
    choisir_combo(w, "comboVDestination", v.destination);
    ecrire_spin(w, "spinJourV", v.date.jour);
    ecrire_spin(w, "spinMoisV", v.date.mois);
    ecrire_spin(w, "spinAnneeV", v.date.annee);
    ecrire_spin(w, "spinJourVArr", v.date_arr.jour);         /* apres la date de depart (voir vol_date_depart_changee) */
    ecrire_spin(w, "spinMoisVArr", v.date_arr.mois);
    ecrire_spin(w, "spinAnneeVArr", v.date_arr.annee);
    ecrire_spin(w, "spinHeureVDep", v.heure_dep.heure);
    ecrire_spin(w, "spinMinuteVDep", v.heure_dep.minute);
    ecrire_spin(w, "spinHeureVArr", v.heure_arr.heure);
    ecrire_spin(w, "spinMinuteVArr", v.heure_arr.minute);
    ecrire_spin(w, "spinVPassagers", v.passagers);
}

/* message pour chaque code de retour de ajouter_vol et modifier_vol */
static const char *texte_code(int code)
{
    if (code == -1) return "Ce numéro de vol existe déjà.";
    if (code == -2) return "Saisie invalide (numéro, villes, passagers ou dates).";
    if (code == -3) return "La ville de départ doit être différente de la destination.";
    if (code == -4) return "L'arrivée doit être après le départ (vérifiez la date).";
    if (code == -5) return "Un des aéroports est fermé ou inconnu.";
    if (code == -6) return "Un vol annulé ne peut plus être modifié.";
    if (code == -7) return "L'avion affecté n'a pas assez de places.";
    return "Vol introuvable ou erreur de fichier.";
}

/* option 1 : indicateurs de coherence, mis a jour pendant la saisie */
void vol_maj_coherence(GtkWidget *w)
{
    Vol v = lire_fiche(w);
    int villes_choisies = strlen(v.depart) > 0 && strlen(v.destination) > 0;
    int duree = calculer_duree(v);
    char texte[40];

    if (villes_choisies) {
        icone(w, "imageVCohVilles", strcmp(v.depart, v.destination) != 0 ? "gtk-apply" : "gtk-cancel");
        icone(w, "imageVCohAeroports", aeroport_ouvert(FICHIER_AEROPORTS, v.aeroport_dep)
              && aeroport_ouvert(FICHIER_AEROPORTS, v.aeroport_arr) ? "gtk-apply" : "gtk-cancel");
    } else {
        icone(w, "imageVCohVilles", "gtk-dialog-question");
        icone(w, "imageVCohAeroports", "gtk-dialog-question");
    }
    icone(w, "imageVCohHoraires", duree != -1 ? "gtk-apply" : "gtk-cancel");
    icone(w, "imageVCohDuree", duree != -1 ? "gtk-apply" : "gtk-cancel");

    if (duree != -1) sprintf(texte, "%d h %02d min", duree / 60, duree % 60);
    else strcpy(texte, "-- h --");
    grand_texte(w, "labelVDuree", "large", COL_ACCENT, texte);

    if (verifier_saisie(v) == 1 && verifier_coherence(v, FICHIER_AEROPORTS) == 1)
        message_vol(w, "labelVCohResultat", "Fiche cohérente : enregistrement possible", 1);
    else
        message_vol(w, "labelVCohResultat", "Fiche incohérente ou incomplète", 0);
}

/* la date d'arrivee suit la date de depart (cas le plus courant : meme jour) ;
   l'administrateur la change ensuite si le vol arrive un autre jour */
void vol_date_depart_changee(GtkWidget *w)
{
    ecrire_spin(w, "spinJourVArr", lire_spin(w, "spinJourV"));
    ecrire_spin(w, "spinMoisVArr", lire_spin(w, "spinMoisV"));
    ecrire_spin(w, "spinAnneeVArr", lire_spin(w, "spinAnneeV"));
    vol_maj_coherence(w);
}

/* ---------- affectation d'un avion ---------- */

void vol_maj_affectation(GtkWidget *w)
{
    char choix[80], id[15], texte[30];
    int capacite = -1, prevus = lire_spin(w, "spinVPassagers");

    lire_combo(w, "comboVAvion", choix, sizeof(choix));
    premier_mot(choix, id, sizeof(id));
    if (strlen(id) > 0)
        capacite = capacite_avion(FICHIER_AVIONS, id);

    if (capacite == -1) strcpy(texte, "-- places");
    else sprintf(texte, "%d places", capacite);
    grand_texte(w, "labelVCapacite", "large", COL_TITRE, texte);
    sprintf(texte, "%d", prevus);
    grand_texte(w, "labelVPrevus", "large", COL_TITRE, texte);

    if (capacite == -1)          message_vol(w, "labelVVerifCapacite", "Vérification : choisissez un avion", 0);
    else if (capacite >= prevus) message_vol(w, "labelVVerifCapacite", "Capacité suffisante", 1);
    else                         message_vol(w, "labelVVerifCapacite", "Capacité insuffisante", 0);
}

/* la liste contient seulement les avions disponibles pour le vol selectionne */
static void remplir_avions(GtkWidget *w)
{
    char ids[MAX_AVIONS][15], modeles[MAX_AVIONS][30], texte[90];
    int capacites[MAX_AVIONS], i, n;
    Vol v;

    vider_combo(w, "comboVAvion");
    v = rechercher_vol(FICHIER_VOLS_APP, num_selectionne);
    if (strlen(v.numero) > 0 && strcmp(v.statut, "Annule") != 0) {
        n = lister_avions(FICHIER_AVIONS, ids, modeles, capacites, MAX_AVIONS);
        for (i = 0; i < n; i++) {
            if (avion_disponible(FICHIER_VOLS_APP, FICHIER_AVIONS, ids[i], v) == 1) {
                sprintf(texte, "%s - %s (%d places)", ids[i], modeles[i], capacites[i]);
                ajouter_combo(w, "comboVAvion", texte);
            }
        }
        choisir_combo(w, "comboVAvion", v.avion);
    }
    vol_maj_affectation(w);
}

void vol_affecter_avion(GtkWidget *w)
{
    char choix[80], id[15];
    int x;

    lire_combo(w, "comboVAvion", choix, sizeof(choix));
    premier_mot(choix, id, sizeof(id));
    if (strlen(num_selectionne) == 0) {
        message_vol(w, "labelVVerifCapacite", "Sélectionnez d'abord un vol", 0);
        return;
    }
    if (strlen(id) == 0) {
        message_vol(w, "labelVVerifCapacite", "Choisissez un avion", 0);
        return;
    }
    x = affecter_avion(FICHIER_VOLS_APP, num_selectionne, FICHIER_AVIONS, id);
    if (x == 1) {
        afficher_tous(w);
        remplir_avions(w);
        message_vol(w, "labelVVerifCapacite", "Avion affecté au vol", 1);
    }
    else if (x == -1) message_vol(w, "labelVVerifCapacite", "Avion introuvable", 0);
    else if (x == -2) message_vol(w, "labelVVerifCapacite", "Capacité insuffisante : refusé", 0);
    else if (x == -3) message_vol(w, "labelVVerifCapacite", "Avion non disponible", 0);
    else if (x == -4) message_vol(w, "labelVVerifCapacite", "Vol annulé : refusé", 0);
    else              message_vol(w, "labelVVerifCapacite", "Vol introuvable", 0);
}

/* ---------- ajouter, modifier, supprimer ---------- */

void vol_ajouter(GtkWidget *w)
{
    int x = ajouter_vol(FICHIER_VOLS_APP, FICHIER_AEROPORTS, lire_fiche(w));
    if (x == 1) {
        afficher_tous(w);
        message_vol(w, "labelVMessage", "Vol ajouté avec succès.", 1);
    } else
        message_vol(w, "labelVMessage", texte_code(x), 0);
}

void vol_modifier(GtkWidget *w)
{
    Vol v = lire_fiche(w), ancien;
    int x;

    if (strlen(num_selectionne) == 0) {
        message_vol(w, "labelVMessage", "Sélectionnez d'abord un vol dans le tableau.", 0);
        return;
    }
    if (strcmp(v.numero, num_selectionne) != 0) {
        message_vol(w, "labelVMessage", "Le numéro d'un vol ne se modifie pas.", 0);
        return;
    }
    /* l'avion deja affecte doit rester libre sur le nouvel horaire */
    ancien = rechercher_vol(FICHIER_VOLS_APP, num_selectionne);
    if (strlen(ancien.numero) > 0 && strcmp(ancien.avion, "-") != 0
        && avion_disponible(FICHIER_VOLS_APP, FICHIER_AVIONS, ancien.avion, v) == 0) {
        message_vol(w, "labelVMessage", "L'avion affecté n'est pas disponible sur ce créneau.", 0);
        return;
    }
    x = modifier_vol(FICHIER_VOLS_APP, FICHIER_AEROPORTS, FICHIER_AVIONS, v);
    if (x == 1) {
        afficher_tous(w);
        remplir_avions(w);
        message_vol(w, "labelVMessage", "Vol modifié avec succès.", 1);
    } else
        message_vol(w, "labelVMessage", texte_code(x), 0);
}

void vol_supprimer(GtkWidget *w)
{
    GtkWidget *dialogue;
    int reponse;

    if (strlen(num_selectionne) == 0) {
        message_vol(w, "labelVMessage", "Sélectionnez d'abord un vol dans le tableau.", 0);
        return;
    }
    dialogue = gtk_message_dialog_new(GTK_WINDOW(gtk_widget_get_toplevel(w)), GTK_DIALOG_MODAL,
                                      GTK_MESSAGE_QUESTION, GTK_BUTTONS_YES_NO,
                                      "Supprimer définitivement le vol %s ?", num_selectionne);
    reponse = gtk_dialog_run(GTK_DIALOG(dialogue));
    gtk_widget_destroy(dialogue);
    if (reponse != GTK_RESPONSE_YES)
        return;
    if (supprimer_vol(FICHIER_VOLS_APP, num_selectionne) == 1) {
        strcpy(num_selectionne, "");
        afficher_tous(w);
        remplir_avions(w);
        message_vol(w, "labelVMessage", "Vol supprimé.", 1);
    } else
        message_vol(w, "labelVMessage", "Vol introuvable ou erreur de fichier.", 0);
}

void vol_selectionner(GtkWidget *w)
{
    char numero[10];
    Vol v;

    if (!ligne_choisie(lookup_widget(w, "treeviewVVols"), 0, numero, sizeof(numero)))
        return;
    v = rechercher_vol(FICHIER_VOLS_APP, numero);
    if (strlen(v.numero) == 0)
        return;
    strcpy(num_selectionne, numero);
    remplir_fiche(w, v);
    remplir_avions(w);
    message_vol(w, "labelVMessage", "Vol chargé dans la fiche.", 1);
}

/* ---------- recherche et filtres ---------- */

void vol_rechercher(GtkWidget *w)
{
    char numero[20];
    Vol v;

    lire_entry(w, "entryVRecherche", numero, sizeof(numero));
    if (strlen(numero) == 0) {
        afficher_tous(w);
        return;
    }
    v = rechercher_vol(FICHIER_VOLS_APP, numero);
    if (strlen(v.numero) == 0) {
        afficher_vols(w, "treeviewVVols", &v, 0, 1);
        message_vol(w, "labelVMessage", "Aucun vol avec ce numéro.", 0);
    } else {
        afficher_vols(w, "treeviewVVols", &v, 1, 1);
        message_vol(w, "labelVMessage", "Vol trouvé.", 1);
    }
}

void vol_tout_afficher(GtkWidget *w)
{
    ecrire_entry(w, "entryVRecherche", "");
    ecrire_toggle(w, "checkVFiltreDepart", 0);
    ecrire_toggle(w, "checkVFiltreDestination", 0);
    ecrire_toggle(w, "checkVFiltreDate", 0);
    afficher_tous(w);
}

void vol_activer_ville(GtkWidget *w, const char *combo)
{
    sensible(w, combo, gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(w)));
}

/* suffixe : "VFiltre" (administrateur) ou "VPass" (passager) */
void vol_activer_date(GtkWidget *w, const char *suffixe)
{
    int oui = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(w));
    char nom[30];
    sprintf(nom, "spinJour%s", suffixe);  sensible(w, nom, oui);
    sprintf(nom, "spinMois%s", suffixe);  sensible(w, nom, oui);
    sprintf(nom, "spinAnnee%s", suffixe); sensible(w, nom, oui);
}

void vol_filtrer(GtkWidget *w)
{
    static Vol tab[MAX_VOLS];
    char depart[30] = "", destination[30] = "", code[5];
    Date date = {0, 0, 0};
    int n;

    if (lire_toggle(w, "checkVFiltreDepart"))      lire_ville(w, "comboVFiltreDepart", depart, code);
    if (lire_toggle(w, "checkVFiltreDestination")) lire_ville(w, "comboVFiltreDestination", destination, code);
    if (lire_toggle(w, "checkVFiltreDate")) {
        date.jour = lire_spin(w, "spinJourVFiltre");
        date.mois = lire_spin(w, "spinMoisVFiltre");
        date.annee = lire_spin(w, "spinAnneeVFiltre");
    }
    filtrer_vols(FICHIER_VOLS_APP, FICHIER_VOLS_ADMIN, depart, destination, date, 0);
    n = charger_vols(FICHIER_VOLS_ADMIN, tab, MAX_VOLS);
    afficher_vols(w, "treeviewVVols", tab, n, 1);
    if (n > 0) message_vol(w, "labelVMessage", "Filtre appliqué.", 1);
    else       message_vol(w, "labelVMessage", "Aucun vol ne correspond aux filtres.", 0);
}

/* ---------- option 2 : annulation en cascade ---------- */

void vol_ouvrir_annulation(GtkWidget *w)
{
    GtkWidget *fenetre, *admin = gtk_widget_get_toplevel(w);
    char texte[100];
    Vol v;

    if (strlen(num_selectionne) == 0) {
        message_vol(w, "labelVMessage", "Sélectionnez d'abord le vol à annuler.", 0);
        return;
    }
    v = rechercher_vol(FICHIER_VOLS_APP, num_selectionne);
    if (strcmp(v.numero, num_selectionne) != 0) {
        message_vol(w, "labelVMessage", "Vol introuvable.", 0);
        return;
    }
    if (strcmp(v.statut, "Annule") == 0) {
        message_vol(w, "labelVMessage", "Ce vol est déjà annulé.", 0);
        return;
    }
    fenetre = create_windowAnnulationVol();
    g_object_set_data(G_OBJECT(fenetre), "fenetre_admin", admin);
    gtk_window_set_transient_for(GTK_WINDOW(fenetre), GTK_WINDOW(admin));
    sprintf(texte, "Vol : %s   %s  →  %s", v.numero, v.depart, v.destination);
    grand_texte(fenetre, "labelVAnnulVol", "medium", COL_ACCENT, texte);
    gtk_widget_show(fenetre);
}

void vol_confirmer_annulation(GtkWidget *w)
{
    GtkWidget *admin = g_object_get_data(G_OBJECT(gtk_widget_get_toplevel(w)), "fenetre_admin");
    int x = annuler_vol(FICHIER_VOLS_APP, num_selectionne, FICHIER_RESERV_APP, FICHIER_AFFECTATIONS);

    icone(w, "imageVEtapeReservations", x == 1 ? "gtk-apply" : "gtk-cancel");
    icone(w, "imageVEtapeAvion", x == 1 ? "gtk-apply" : "gtk-cancel");
    icone(w, "imageVEtapeEquipage", x == 1 ? "gtk-apply" : "gtk-cancel");
    sensible(w, "buttonVConfirmerAnnulation", 0);
    if (x == 1) {
        afficher_tous(admin);
        remplir_avions(admin);
        message_vol(admin, "labelVMessage", "Vol annulé : réservations, avion et équipage libérés.", 1);
    } else
        message_vol(admin, "labelVMessage", "Erreur lors de l'annulation.", 0);
}

/* ---------- espace passager ---------- */

void vol_rechercher_passager(GtkWidget *w)
{
    static Vol tab[MAX_VOLS];
    char depart[30] = "", destination[30] = "", code[5], texte[40];
    Date date = {0, 0, 0};
    int n;

    if (lire_toggle(w, "checkVPassDepart"))      lire_ville(w, "comboVPassDepart", depart, code);
    if (lire_toggle(w, "checkVPassDestination")) lire_ville(w, "comboVPassDestination", destination, code);
    if (lire_toggle(w, "checkVPassDate")) {
        date.jour = lire_spin(w, "spinJourVPass");
        date.mois = lire_spin(w, "spinMoisVPass");
        date.annee = lire_spin(w, "spinAnneeVPass");
    }
    /* 1 : les vols annules ne sont pas proposes aux passagers */
    filtrer_vols(FICHIER_VOLS_APP, FICHIER_VOLS_PASSAGER, depart, destination, date, 1);
    n = charger_vols(FICHIER_VOLS_PASSAGER, tab, MAX_VOLS);
    afficher_vols(w, "treeviewVPassVols", tab, n, 0);
    sprintf(texte, "%d vol(s) trouvé(s).", n);
    message_vol(w, "labelVPassAide", texte, n > 0);
}

/* apres une recherche : enleve les criteres et reaffiche tous les vols */
void vol_tout_afficher_passager(GtkWidget *w)
{
    ecrire_toggle(w, "checkVPassDepart", 0);
    ecrire_toggle(w, "checkVPassDestination", 0);
    ecrire_toggle(w, "checkVPassDate", 0);
    vol_rechercher_passager(w);
}

void vol_detail_passager(GtkWidget *w)
{
    char numero[10], texte[60];
    Vol v;

    if (!ligne_choisie(lookup_widget(w, "treeviewVPassVols"), 0, numero, sizeof(numero)))
        return;
    v = rechercher_vol(FICHIER_VOLS_APP, numero);
    if (strlen(v.numero) == 0)
        return;
    sprintf(texte, "Vol %s", v.numero);
    grand_texte(w, "labelVDetNum", "large", COL_TITRE, texte);
    sprintf(texte, "%02d/%02d/%04d", v.date.jour, v.date.mois, v.date.annee);
    ecrire_label(w, "labelVDetDate", texte);
    sprintf(texte, "%02d/%02d/%04d", v.date_arr.jour, v.date_arr.mois, v.date_arr.annee);
    ecrire_label(w, "labelVDetDateArr", texte);
    sprintf(texte, "%s (%s)", v.depart, v.aeroport_dep);
    grand_texte(w, "labelVDetVilleDepart", "x-large", COL_TITRE, texte);
    sprintf(texte, "%s (%s)", v.destination, v.aeroport_arr);
    grand_texte(w, "labelVDetVilleArrivee", "x-large", COL_TITRE, texte);
    sprintf(texte, "%02d:%02d", v.heure_dep.heure, v.heure_dep.minute);
    grand_texte(w, "labelVDetHeureDepart", "large", COL_ACCENT, texte);
    sprintf(texte, "%02d:%02d", v.heure_arr.heure, v.heure_arr.minute);
    grand_texte(w, "labelVDetHeureArrivee", "large", COL_ACCENT, texte);
    sprintf(texte, "%d h %02d min", v.duree / 60, v.duree % 60);
    grand_texte(w, "labelVDetDuree", "large", COL_ACCENT, texte);
}

/* ---------- ouverture des espaces ---------- */

void vol_remplir_admin(GtkWidget *fenetre)
{
    strcpy(num_selectionne, "");
    gtk_entry_set_max_length(GTK_ENTRY(lookup_widget(fenetre, "entryVNumVol")), 9);   /* char numero[10] */
    afficher_tous(fenetre);
    remplir_avions(fenetre);
    vol_maj_coherence(fenetre);
}

void vol_remplir_passager(GtkWidget *fenetre)
{
    char texte[60];
    sprintf(texte, "Passager : %s", utilisateur_connecte);
    ecrire_label(fenetre, "labelVPassConnecte", texte);
    vol_rechercher_passager(fenetre);
}
