#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <strings.h>
#include <gtk/gtk.h>

#include "callbacks.h"
#include "interface.h"
#include "support.h"
#include "outils.h"
#include "utilisateur.h"
#include "personnel.h"
#include "avion.h"
#include "reservation.h"
#include "vol.h"
#include "vol_interface.h"
#include "passager.h"
#include "passager_ui.h"

typedef struct {
    char numero[10], depart[30], destination[30], avion[15], statut[15];
    int jour, mois, annee, hd, md, ha, ma, duree, passagers;
} VolPersonnel;

static int lire_vol_personnel(FILE *f, VolPersonnel *v)
{
    Vol x;
    if (lire_vol(f, &x) == 0) return 0;
    strcpy(v->numero, x.numero);
    strcpy(v->depart, x.depart);
    strcpy(v->destination, x.destination);
    strcpy(v->avion, x.avion);
    strcpy(v->statut, x.statut);
    v->jour = x.date.jour; v->mois = x.date.mois; v->annee = x.date.annee;
    v->hd = x.heure_dep.heure; v->md = x.heure_dep.minute;
    v->ha = x.heure_arr.heure; v->ma = x.heure_arr.minute;
    v->duree = x.duree;
    v->passagers = x.passagers;
    return 1;
}

static char vol_choisi_pers[20] = "";

static int avc_afficher(GtkWidget *w, int critere, const char *texte);
static void avc_details(GtkWidget *w, Avion a);
static int avion_existe(int critere, const char *texte);

static int contient(const char *texte, const char *mot)
{
    char a[100], b[100];
    int i;
    if (strlen(mot) == 0) return 1;
    for (i = 0; texte[i] != '\0' && i < 99; i++) a[i] = tolower((unsigned char) texte[i]);
    a[i] = '\0';
    for (i = 0; mot[i] != '\0' && i < 99; i++) b[i] = tolower((unsigned char) mot[i]);
    b[i] = '\0';
    return strstr(a, b) != NULL;
}

static void message_couleur(GtkWidget *w, const char *nom, const char *couleur, const char *texte)
{
    char *m = g_markup_printf_escaped("<span foreground=\"%s\"><b>%s</b></span>", couleur, texte);
    ecrire_markup(w, nom, m);
    g_free(m);
}

static void message_ok(GtkWidget *w, const char *nom, const char *texte)
{
    message_couleur(w, nom, "#2E7D32", texte);
}

static void message_erreur(GtkWidget *w, const char *nom, const char *texte)
{
    message_couleur(w, nom, "#C62828", texte);
}

static void statut_admin(GtkWidget *admin, const char *texte)
{
    GtkWidget *sb = lookup_widget(admin, "padm_statusbar");
    if (sb != NULL) gtk_statusbar_push(GTK_STATUSBAR(sb), 0, texte);
}

static int chercher_vol_personnel(char *numero, VolPersonnel *v)
{
    FILE *f = fopen(FICHIER_VOLS_APP, "r");
    if (f == NULL) return 0;
    while (lire_vol_personnel(f, v))
        if (strcmp(v->numero, numero) == 0) { fclose(f); return 1; }
    fclose(f);
    return 0;
}

static void deconnexion(GtkWidget *objet_graphique)
{
    GtkWidget *fenetre = gtk_widget_get_toplevel(objet_graphique);
    GtkWidget *login_window = create_login_window();

    strcpy(utilisateur_connecte, "");
    strcpy(role_connecte, "");
    strcpy(vol_choisi_pers, "");
    g_signal_connect(G_OBJECT(login_window), "destroy", G_CALLBACK(gtk_main_quit), NULL);
    gtk_widget_show(login_window);

    g_signal_handlers_disconnect_by_func(G_OBJECT(fenetre), G_CALLBACK(gtk_main_quit), NULL);
    gtk_widget_destroy(fenetre);
}

static void ecrire_stat(GtkWidget *w, const char *nom, int n)
{
    char markup[100];
    sprintf(markup, "<span size=\"xx-large\" weight=\"bold\">%d</span>", n);
    ecrire_markup(w, nom, markup);
}

void actualiser_tableau_de_bord(GtkWidget *w)
{
    if (lookup_widget(w, "window_admin_stat_vols") == NULL) return;
    ecrire_stat(w, "window_admin_stat_vols", compter_lignes(FICHIER_VOLS_APP));
    ecrire_stat(w, "window_admin_stat_passagers", compter_lignes(FICHIER_PASSAGERS));
    ecrire_stat(w, "window_admin_stat_reservations", compter_lignes(FICHIER_RESERV_APP));
    ecrire_stat(w, "window_admin_stat_personnel_navigant", compter_lignes(FICHIER_PERSONNEL));
    ecrire_stat(w, "window_admin_stat_avions", compter_lignes(FICHIER_AVIONS));
}

static void passagers_afficher_admin(GtkWidget *w)
{
    GtkWidget *tv = lookup_widget(w, "WWtreeviewPassagers");
    GtkTreeModel *m;
    char t[40];
    if (tv == NULL) return;
    afficher_passagers(tv, FICHIER_PASSAGERS);
    m = gtk_tree_view_get_model(GTK_TREE_VIEW(tv));
    sprintf(t, "%d passager(s)", m ? gtk_tree_model_iter_n_children(m, NULL) : 0);
    ecrire_label(w, "WWlabelNbPassagers", t);
}

void remplir_espace_admin(GtkWidget *fenetre)
{
    char texte[80];
    sprintf(texte, "Administrateur connecté : %s", utilisateur_connecte);
    ecrire_label(fenetre, "window_admin_connecte", texte);
    actualiser_tableau_de_bord(fenetre);
    personnel_afficher_admin(fenetre);
    {
        int total;
        verifier_maintenances(FICHIER_AVIONS, date_du_jour(), &total);
    }
    avions_afficher_admin(fenetre);
    initialiser_admin(fenetre);
    vol_remplir_admin(fenetre);
    passagers_afficher_admin(fenetre);
}

void remplir_espace_passager(GtkWidget *fenetre)
{
    char texte[80];
    sprintf(texte, "Passager connecté : %s", utilisateur_connecte);
    ecrire_label(fenetre, "window_espace_passager_connecte", texte);
    initialiser_passager(fenetre, utilisateur_connecte);
    vol_remplir_passager(fenetre);
    passager_ui_espace(fenetre, utilisateur_connecte);
}

void remplir_espace_personnel(GtkWidget *fenetre)
{
    personnel_afficher_espace(fenetre);
}

#define FICHIER_PERS_FILTRE  "personnel_filtre.txt"
#define FICHIER_PLANNING     "planning.txt"

static const char *titres_pers[] = {"ID", "Login", "Nom", "Prénom", "Fonction", "Grade", "Base",
                                    "Téléphone", "Email", "Disponible", "Heures de vol"};

static DatePersonnel aujourdhui(void)
{
    time_t t = time(NULL);
    struct tm *n = localtime(&t);
    DatePersonnel d;
    d.pers_jour = n->tm_mday; d.pers_mois = n->tm_mon + 1; d.pers_annee = n->tm_year + 1900;
    return d;
}

static int lire_pers(FILE *f, Personnel *p)
{
    return fscanf(f, " %19[^;];%29[^;];%29[^;];%29[^;];%8[^;];%d;%d;%d;%19[^;];%39[^;];%39[^;];%d;%d;%d;%8[^;];%49[^;];%d;%f",
        p->id, p->login, p->nom, p->prenom, p->cin,
        &p->date_naissance.pers_jour, &p->date_naissance.pers_mois, &p->date_naissance.pers_annee,
        p->fonction, p->grade, p->base,
        &p->date_embauche.pers_jour, &p->date_embauche.pers_mois, &p->date_embauche.pers_annee,
        p->telephone, p->mail, &p->check_disponible, &p->heures_vol) == 18;
}

static int afficher_personnel(GtkWidget *tv, char *fichier, const char *texte)
{
    FILE *f = fopen(fichier, "r");
    Personnel p;
    char h[12];
    const char *l[11];
    int n = 0;

    preparer_tableau(tv, titres_pers, 11);
    if (f == NULL) return 0;
    while (lire_pers(f, &p)) {
        if (texte != NULL && strlen(texte) > 0 && strstr(p.id, texte) == NULL && strstr(p.nom, texte) == NULL
            && strstr(p.prenom, texte) == NULL && strstr(p.login, texte) == NULL)
            continue;
        sprintf(h, "%.1f", p.heures_vol);
        l[0] = p.id; l[1] = p.login; l[2] = p.nom; l[3] = p.prenom; l[4] = p.fonction; l[5] = p.grade;
        l[6] = p.base; l[7] = p.telephone; l[8] = p.mail; l[9] = p.check_disponible ? "Oui" : "Non"; l[10] = h;
        ajouter_ligne(tv, l, 11);
        n++;
    }
    fclose(f);
    return n;
}

static void statistiques_admin(GtkWidget *w)
{
    int total, pil, copil, cab, dispo;
    char t[60];
    GtkWidget *pb = lookup_widget(w, "padm_progress_dispo");
    statistiques_personnel(FICHIER_PERSONNEL, &total, &pil, &copil, &cab, &dispo);
    sprintf(t, "<b>%d</b>", total);  ecrire_markup(w, "padm_stat_total", t);
    sprintf(t, "<b>%d</b>", pil);    ecrire_markup(w, "padm_stat_pilotes", t);
    sprintf(t, "<b>%d</b>", copil);  ecrire_markup(w, "padm_stat_copilotes", t);
    sprintf(t, "<b>%d</b>", cab);    ecrire_markup(w, "padm_stat_cabine", t);
    if (pb != NULL) {
        gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(pb), total ? (double) dispo / total : 0);
        sprintf(t, "%d / %d disponibles", dispo, total);
        gtk_progress_bar_set_text(GTK_PROGRESS_BAR(pb), t);
    }
}

void personnel_afficher_admin(GtkWidget *w)
{
    GtkWidget *tv = lookup_widget(w, "treeview_personnel");
    if (tv == NULL) return;
    afficher_personnel(tv, FICHIER_PERSONNEL, "");
    statistiques_admin(w);
}

static int membre_connecte(Personnel *p)
{
    return chercher_personnel_par_login(FICHIER_PERSONNEL, utilisateur_connecte, p);
}

static void afficher_planning(GtkWidget *w, Personnel p)
{
    static const char *titres[] = {"Vol", "Date", "Durée (h)", "Statut"};
    static const char *statuts[] = {"Non confirmé", "Confirmé", "Retardé", "Annulé"};
    GtkWidget *tv = lookup_widget(w, "treeview_pers_planning");
    GtkWidget *hist = lookup_widget(w, "treeview_pers_historique");
    GtkWidget *pb = lookup_widget(w, "progress_pers_charge");
    FILE *f;
    char vol[20], date[12], duree[12], t[40];
    const char *l[4];
    int j, m, a, st, nb[4] = {0, 0, 0, 0}, passes = 0, futurs = 0;
    float d, tv_vol, tv_restant;
    DatePersonnel auj = aujourdhui();
    long cle_auj = auj.pers_annee * 10000L + auj.pers_mois * 100 + auj.pers_jour;

    preparer_tableau(tv, titres, 4);
    preparer_tableau(hist, titres, 4);
    planning_personnel(FICHIER_AFFECTATIONS, p.id, FICHIER_PLANNING);
    f = fopen(FICHIER_PLANNING, "r");
    if (f != NULL) {
        while (fscanf(f, " %*[^;];%19[^;];%d;%d;%d;%f;%d", vol, &j, &m, &a, &d, &st) == 6) {
            if (st < 0 || st > 3) st = 0;
            sprintf(date, "%02d/%02d/%04d", j, m, a);
            sprintf(duree, "%.1f", d);
            l[0] = vol; l[1] = date; l[2] = duree; l[3] = statuts[st];
            if (a * 10000L + m * 100 + j < cle_auj) { ajouter_ligne(hist, l, 4); if (st == 1) passes++; }
            else { ajouter_ligne(tv, l, 4); if (st != 3) futurs++; }
            nb[st]++;
        }
        fclose(f);
    }
    sprintf(t, "%d", nb[1]); ecrire_label(w, "label_pers_nb_confirmes", t);
    sprintf(t, "%d", nb[0]); ecrire_label(w, "label_pers_nb_non_confirmes", t);
    sprintf(t, "%d", nb[2]); ecrire_label(w, "label_pers_nb_retardes", t);
    sprintf(t, "%d", nb[3]); ecrire_label(w, "label_pers_nb_annules", t);
    sprintf(t, "%d", passes); ecrire_label(w, "label_pers_voyages_effectues", t);
    sprintf(t, "%d", futurs); ecrire_label(w, "label_pers_voyages_planifies", t);
    ecrire_label(w, "label_pers_nb_planifies", t);
    temps_de_vol_personnel(FICHIER_AFFECTATIONS, p.id, auj, &tv_vol, &tv_restant);
    sprintf(t, "%.1f h", tv_vol);     ecrire_label(w, "label_pers_temps_vol", t);
    sprintf(t, "%.1f h", tv_restant); ecrire_label(w, "label_pers_temps_restant", t);
    if (pb != NULL) gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(pb), tv_restant >= 90 ? 1.0 : tv_restant / 90.0);
}

static int avion_trouve(const char *texte, Avion *resultat)
{
    Avion a;
    FILE *f;
    if (chercher_avion(FICHIER_AVIONS, (char *) texte, resultat)) return 1;
    f = fopen(FICHIER_AVIONS, "r");
    if (f == NULL) return 0;
    while (lire_avion(f, &a)) {
        if (contient(a.modele, texte) || contient(a.immat, texte) || contient(a.id, texte)) {
            *resultat = a;
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

static int vol_disponible_pour(Personnel p, VolPersonnel v)
{
    if (strcmp(v.statut, "Annule") == 0) return 0;
    if (deja_affecte_vol(FICHIER_AFFECTATIONS, p.id, v.numero)) return 0;
    if (nombre_affectes_vol(FICHIER_AFFECTATIONS, FICHIER_PERSONNEL, v.numero, p.fonction)
        >= places_poste_vol(p.fonction)) return 0;
    return 1;
}

static int afficher_vols_dispo(GtkWidget *w, int critere, const char *valeur)
{
    static const char *titres[] = {"Vol", "Départ", "Destination", "Date", "Heure", "Durée (min)", "Avion"};
    GtkWidget *tv = lookup_widget(w, "treeview_pers_vols");
    GtkWidget *sc = lookup_widget(w, "scale_pers_duree");
    FILE *f;
    VolPersonnel v;
    Personnel p;
    char date[12], heure[6], duree[8], base[40] = "", champ[40], t[200];
    const char *l[7];
    int n = 0;
    double duree_max = 0;

    preparer_tableau(tv, titres, 7);
    if (!membre_connecte(&p)) return 0;
    if (lire_toggle(w, "radio_pers_ma_base")) {
        premier_mot(p.base, base, sizeof(base));
        if (strchr(base, '-') != NULL) *strchr(base, '-') = '\0';
    }
    if (sc != NULL) duree_max = gtk_range_get_value(GTK_RANGE(sc));
    f = fopen(FICHIER_VOLS_APP, "r");
    if (f == NULL) return 0;
    while (lire_vol_personnel(f, &v)) {
        if (!vol_disponible_pour(p, v)) continue;
        if (strlen(base) > 0 && !contient(v.depart, base)) continue;
        if (duree_max > 0 && v.duree > duree_max * 60) continue;
        sprintf(date, "%02d/%02d/%04d", v.jour, v.mois, v.annee);
        if (critere == 0) strcpy(champ, v.numero);
        else if (critere == 1) strcpy(champ, v.depart);
        else if (critere == 2) strcpy(champ, v.destination);
        else if (critere == 3) strcpy(champ, date);
        else if (critere == 4) strcpy(champ, v.avion);
        if (critere == 4 && strcasecmp(champ, valeur) != 0) continue;
        if (critere >= 0 && critere <= 3 && !contient(champ, valeur)) continue;
        sprintf(heure, "%02d:%02d", v.hd, v.md);
        sprintf(duree, "%d", v.duree);
        l[0] = v.numero; l[1] = v.depart; l[2] = v.destination; l[3] = date;
        l[4] = heure; l[5] = duree; l[6] = v.avion;
        ajouter_ligne(tv, l, 7);
        n++;
    }
    fclose(f);
    sprintf(t, "%d vol(s) disponible(s) pour vous (%s) : les vols déjà choisis ou déjà complets pour votre fonction ne sont pas affichés", n, p.fonction);
    ecrire_label(w, "label_pers_vol_info", t);
    return n;
}

static int rafraichir_vols(GtkWidget *w, char *valeur_affichee)
{
    GtkWidget *cb = lookup_widget(w, "combo_pers_critere");
    int critere = (cb != NULL) ? gtk_combo_box_get_active(GTK_COMBO_BOX(cb)) : -1;
    char valeur[40];
    Avion a;

    lire_entry(w, "entry_pers_valeur_vol", valeur, sizeof(valeur));
    if (valeur_affichee != NULL) strcpy(valeur_affichee, valeur);
    if (strlen(valeur) == 0 || critere < 0) return afficher_vols_dispo(w, -1, "");
    if (critere == 4) {
        if (!avion_trouve(valeur, &a)) {
            afficher_vols_dispo(w, 4, "?");
            return -1;
        }
        return afficher_vols_dispo(w, 4, a.immat);
    }
    return afficher_vols_dispo(w, critere, valeur);
}

void personnel_afficher_espace(GtkWidget *w)
{
    Personnel p;
    char t[120];
    int ans;
    if (lookup_widget(w, "entry_pers_nom") == NULL) return;
    if (!membre_connecte(&p)) {
        sprintf(t, "Connecté : %s (fiche personnel introuvable)", utilisateur_connecte);
        ecrire_label(w, "label_pers_connecte_profil", t);
        return;
    }
    sprintf(t, "Connecté : %s %s, %s", p.prenom, p.nom, p.fonction);
    ecrire_label(w, "label_pers_connecte_profil", t);
    ecrire_label(w, "label_pers_connecte_planning", t);
    ecrire_label(w, "label_pers_connecte_vol", t);
    ecrire_entry(w, "entry_pers_nom", p.nom);
    ecrire_entry(w, "entry_pers_prenom", p.prenom);
    ecrire_entry(w, "entry_pers_cin", p.cin);
    ecrire_entry(w, "entry_pers_mail", p.mail);
    ecrire_entry(w, "entry_pers_telephone", p.telephone);
    ecrire_spin(w, "spin_pers_jour", p.date_naissance.pers_jour);
    ecrire_spin(w, "spin_pers_mois", p.date_naissance.pers_mois);
    ecrire_spin(w, "spin_pers_annee", p.date_naissance.pers_annee);
    ecrire_label(w, "label_pers_grade", p.grade);
    ans = duree_experience_personnel(p.date_embauche, aujourdhui());
    sprintf(t, "%d an(s)", ans);
    ecrire_label(w, "label_pers_experience", t);
    on_toggle_pers_edition_toggled(lookup_widget(w, "toggle_pers_edition"), NULL);
    afficher_planning(w, p);
    afficher_vols_dispo(w, -1, "");
    avc_afficher(w, -1, "");
}

static void choisir_vol(GtkWidget *w)
{
    Personnel p;
    VolPersonnel v;
    char numero[20], t[200];
    char *m;
    AffectationPersonnel a;

    if (!membre_connecte(&p)) return;
    if (!ligne_choisie(lookup_widget(w, "treeview_pers_vols"), 0, numero, sizeof(numero))) {
        message_erreur(w, "label_pers_message_vol", "Sélectionnez d'abord un vol dans la liste des vols disponibles.");
        return;
    }
    if (!chercher_vol_personnel(numero, &v)) return;
    if (!vol_disponible_pour(p, v)) {
        message_erreur(w, "label_pers_message_vol", "Ce vol n'est plus disponible pour votre fonction.");
        rafraichir_vols(w, NULL);
        return;
    }
    strcpy(a.id_personnel, p.id);
    strcpy(a.numero_vol, v.numero);
    a.date_vol.pers_jour = v.jour; a.date_vol.pers_mois = v.mois; a.date_vol.pers_annee = v.annee;
    a.duree = v.duree / 60.0f;
    a.statut = 0;
    if (!ajouter_affectation_personnel(FICHIER_AFFECTATIONS, a)) {
        message_erreur(w, "label_pers_message_vol", "Erreur : impossible d'enregistrer ce choix.");
        return;
    }
    strcpy(vol_choisi_pers, v.numero);
    m = g_markup_printf_escaped("Vol choisi : <b>%s</b>   %s → %s, le %02d/%02d/%04d à %02d:%02d   "
                                "<span foreground=\"#C55A11\">(cliquez sur « Confirmer » pour valider votre affectation)</span>",
                                v.numero, v.depart, v.destination, v.jour, v.mois, v.annee, v.hd, v.md);
    ecrire_markup(w, "label_pers_vol_choisi", m);
    g_free(m);
    sprintf(t, "Le vol %s a été retiré de la liste des vols disponibles.", v.numero);
    message_ok(w, "label_pers_message_vol", t);
    rafraichir_vols(w, NULL);
    afficher_planning(w, p);
}

static const char *etats_avion[] = {ETAT_OPERATIONNEL, ETAT_MAINTENANCE, ETAT_INDISPONIBLE};
static const char *etats_affiches[] = {"Opérationnel", "En maintenance", "Indisponible"};

static const char *etat_affiche(const char *etat)
{
    int i;
    for (i = 0; i < 3; i++)
        if (strcmp(etat, etats_avion[i]) == 0) return etats_affiches[i];
    return etat;
}

static const char *etat_fichier(const char *etat)
{
    int i;
    for (i = 0; i < 3; i++)
        if (strcmp(etat, etats_affiches[i]) == 0) return etats_avion[i];
    return etat;
}

static void modele_affiche(char *dest, const char *modele)
{
    int i;
    for (i = 0; modele[i] != '\0' && i < 29; i++) dest[i] = (modele[i] == '_') ? ' ' : modele[i];
    dest[i] = '\0';
}

static int avion_correspond(Avion a, int critere, const char *texte)
{
    if (strlen(texte) == 0) return 1;
    if (critere == 0) return contient(a.id, texte);
    if (critere == 1) return contient(a.immat, texte);
    if (critere == 2) return contient(a.modele, texte);
    return contient(a.id, texte) || contient(a.immat, texte) || contient(a.modele, texte);
}

static int avion_existe(int critere, const char *texte)
{
    Avion a;
    int trouve = 0;
    FILE *f = fopen(FICHIER_AVIONS, "r");
    if (f == NULL) return 0;
    while (!trouve && lire_avion(f, &a))
        if (avion_correspond(a, critere, texte)) trouve = 1;
    fclose(f);
    return trouve;
}

static int avc_afficher(GtkWidget *w, int critere, const char *texte)
{
    static const char *titres[] = {"ID", "Immatriculation", "Modèle", "Capacité", "Disponibles", "État"};
    GtkWidget *tv = lookup_widget(w, "avc_treeview_avions");
    FILE *f;
    Avion a;
    char cap[8], dispo[8], t[100], mod[30];
    const char *l[6];
    int n = 0;

    if (tv == NULL) return 0;
    preparer_tableau(tv, titres, 6);
    f = fopen(FICHIER_AVIONS, "r");
    if (f != NULL) {
        while (lire_avion(f, &a)) {
            if (!avion_correspond(a, critere, texte)) continue;
            if (lire_toggle(w, "avc_radio_operationnel") && strcmp(a.etat, etats_avion[0]) != 0) continue;
            if (lire_toggle(w, "avc_radio_maintenance") && strcmp(a.etat, etats_avion[1]) != 0) continue;
            if (lire_toggle(w, "avc_check_places") && a.capacite - a.places_reservees <= 0) continue;
            sprintf(cap, "%d", a.capacite);
            sprintf(dispo, "%d", a.capacite - a.places_reservees);
            modele_affiche(mod, a.modele);
            l[0] = a.id; l[1] = a.immat; l[2] = mod; l[3] = cap; l[4] = dispo; l[5] = etat_affiche(a.etat);
            ajouter_ligne(tv, l, 6);
            n++;
        }
        fclose(f);
    }
    sprintf(t, "<span foreground=\"#666666\">%d avion(s) trouvé(s)</span>", n);
    ecrire_markup(w, "avc_label_nb", t);
    return n;
}

static void avc_valeur(GtkWidget *w, const char *nom, const char *texte)
{
    char *m = g_markup_printf_escaped("<b>%s</b>", texte);
    ecrire_markup(w, nom, m);
    g_free(m);
}

static void avc_details(GtkWidget *w, Avion a)
{
    char t[60], mod[30];
    char *m;
    GtkWidget *pb = lookup_widget(w, "avc_progress_remplissage");
    double taux = (a.capacite > 0) ? (double) a.places_reservees / a.capacite : 0;

    m = g_markup_printf_escaped("<span size=\"xx-large\" weight=\"bold\" foreground=\"#1F4E79\">%s</span>", a.immat);
    ecrire_markup(w, "avc_val_immat", m);
    g_free(m);
    modele_affiche(mod, a.modele);
    m = g_markup_printf_escaped("<span foreground=\"#666666\">%s • %s</span>", mod, etat_affiche(a.etat));
    ecrire_markup(w, "avc_val_resume", m);
    g_free(m);
    avc_valeur(w, "avc_val_id", a.id);
    avc_valeur(w, "avc_val_modele", mod);
    sprintf(t, "%d", a.capacite); avc_valeur(w, "avc_val_capacite", t);
    sprintf(t, "%d", a.places_reservees); avc_valeur(w, "avc_val_reservees", t);
    sprintf(t, "%d", a.capacite - a.places_reservees); avc_valeur(w, "avc_val_disponibles", t);
    avc_valeur(w, "avc_val_etat", etat_affiche(a.etat));
    sprintf(t, "%02d/%02d/%04d", a.revision.jour, a.revision.mois, a.revision.annee); avc_valeur(w, "avc_val_revision", t);
    sprintf(t, "%02d/%02d/%04d", a.echeance.jour, a.echeance.mois, a.echeance.annee); avc_valeur(w, "avc_val_echeance", t);
    if (pb != NULL) {
        sprintf(t, "%.0f %%", taux * 100);
        gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(pb), taux > 1 ? 1 : taux);
        gtk_progress_bar_set_text(GTK_PROGRESS_BAR(pb), t);
    }
}

static int avions_admin_liste(GtkWidget *w, const char *texte, const char *modele, int cap_min, const char *etat)
{
    static const char *titres[] = {"ID", "Immatriculation", "Modèle", "Capacité", "Réservées", "Disponibles",
                                   "État", "Heures de vol", "Dernière révision", "Prochaine échéance"};
    GtkWidget *tv = lookup_widget(w, "av_tv1");
    FILE *f;
    Avion a;
    char cap[8], res[8], dispo[8], heures[12], rev[12], ech[12], mod[30];
    const char *l[10];
    int n = 0;

    if (tv == NULL) return 0;
    preparer_tableau(tv, titres, 10);
    f = fopen(FICHIER_AVIONS, "r");
    if (f == NULL) return 0;
    while (lire_avion(f, &a)) {
        if (!avion_correspond(a, -1, texte)) continue;
        if (!contient(a.modele, modele)) continue;
        if (a.capacite < cap_min) continue;
        if (strlen(etat) > 0 && strcmp(etat, "Tous") != 0 && strcmp(etat_fichier(etat), a.etat) != 0) continue;
        sprintf(cap, "%d", a.capacite);
        sprintf(res, "%d", a.places_reservees);
        sprintf(dispo, "%d", a.capacite - a.places_reservees);
        sprintf(heures, "%ld", a.heures_vol);
        modele_affiche(mod, a.modele);
        sprintf(rev, "%02d/%02d/%04d", a.revision.jour, a.revision.mois, a.revision.annee);
        sprintf(ech, "%02d/%02d/%04d", a.echeance.jour, a.echeance.mois, a.echeance.annee);
        l[0] = a.id; l[1] = a.immat; l[2] = mod; l[3] = cap; l[4] = res;
        l[5] = dispo; l[6] = etat_affiche(a.etat); l[7] = heures; l[8] = rev; l[9] = ech;
        ajouter_ligne(tv, l, 10);
        n++;
    }
    fclose(f);
    {
        char t[60];
        sprintf(t, "%d avion(s) trouvé(s)", n);
        ecrire_label(w, "av_lab_nb", t);
    }
    return n;
}

static long jour_absolu(int j, int m, int a)
{
    struct tm t;
    memset(&t, 0, sizeof(t));
    t.tm_mday = j; t.tm_mon = m - 1; t.tm_year = a - 1900; t.tm_hour = 12;
    return (long) (mktime(&t) / 86400);
}

static long minute_absolue(int j, int m, int a, int h, int mi)
{
    struct tm t;
    memset(&t, 0, sizeof(t));
    t.tm_mday = j; t.tm_mon = m - 1; t.tm_year = a - 1900; t.tm_hour = h; t.tm_min = mi; t.tm_isdst = -1;
    return (long) (mktime(&t) / 60);
}

static long aujourdhui_absolu(void)
{
    time_t maintenant = time(NULL);
    struct tm *t = localtime(&maintenant);
    return jour_absolu(t->tm_mday, t->tm_mon + 1, t->tm_year + 1900);
}

static void avion_details_admin(GtkWidget *w, Avion a)
{
    char t[60], mod[30];
    char *m;
    const char *stock = "gtk-yes";
    GtkWidget *img = lookup_widget(w, "av_image_etat");
    GtkWidget *pb = lookup_widget(w, "av_progress");
    double taux = (a.capacite > 0) ? (double) a.places_reservees / a.capacite : 0;

    if (strcmp(a.etat, etats_avion[1]) == 0) stock = "gtk-dialog-warning";
    else if (strcmp(a.etat, etats_avion[2]) == 0) stock = "gtk-no";
    if (img != NULL) gtk_image_set_from_stock(GTK_IMAGE(img), stock, GTK_ICON_SIZE_DIALOG);
    m = g_markup_printf_escaped("<span size=\"x-large\" weight=\"bold\" foreground=\"#1F4E79\">%s</span>", a.immat);
    ecrire_markup(w, "av_val_titre", m);
    g_free(m);
    modele_affiche(mod, a.modele);
    m = g_markup_printf_escaped("<span foreground=\"#666666\">%s • %s</span>", mod, etat_affiche(a.etat));
    ecrire_markup(w, "av_val_resume", m);
    g_free(m);
    avc_valeur(w, "av_val_id", a.id);
    avc_valeur(w, "av_val_immat", a.immat);
    avc_valeur(w, "av_val_modele", mod);
    sprintf(t, "%d", a.capacite); avc_valeur(w, "av_val_capacite", t);
    sprintf(t, "%d", a.places_reservees); avc_valeur(w, "av_val_reservees", t);
    sprintf(t, "%d", a.capacite - a.places_reservees); avc_valeur(w, "av_val_disponibles", t);
    avc_valeur(w, "av_val_etat", etat_affiche(a.etat));
    sprintf(t, "%ld h", a.heures_vol); avc_valeur(w, "av_val_heures", t);
    sprintf(t, "%02d/%02d/%04d", a.revision.jour, a.revision.mois, a.revision.annee); avc_valeur(w, "av_val_revision", t);
    sprintf(t, "%02d/%02d/%04d", a.echeance.jour, a.echeance.mois, a.echeance.annee); avc_valeur(w, "av_val_echeance", t);
    if (pb != NULL) {
        sprintf(t, "%.0f %%", taux * 100);
        gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(pb), taux > 1 ? 1 : taux);
        gtk_progress_bar_set_text(GTK_PROGRESS_BAR(pb), t);
    }
}

static int avions_maintenance(GtkWidget *w)
{
    static const char *titres[] = {"ID", "Immatriculation", "Modèle", "État", "Prochaine échéance", "Statut"};
    GtkWidget *tv = lookup_widget(w, "av_mtv1");
    FILE *f;
    Avion a;
    char ech[12], statut[60], t[60], mod[30];
    const char *l[6];
    long auj = aujourdhui_absolu(), reste;
    int n = 0;

    if (tv == NULL) return 0;
    preparer_tableau(tv, titres, 6);
    f = fopen(FICHIER_AVIONS, "r");
    if (f != NULL) {
        while (lire_avion(f, &a)) {
            reste = jour_absolu(a.echeance.jour, a.echeance.mois, a.echeance.annee) - auj;
            if (reste < 0) sprintf(statut, "Révision dépassée depuis %ld jour(s)", -reste);
            else if (reste <= 30) sprintf(statut, "Révision dans %ld jour(s)", reste);
            else if (strcmp(a.etat, etats_avion[1]) == 0) strcpy(statut, "En maintenance");
            else continue;
            sprintf(ech, "%02d/%02d/%04d", a.echeance.jour, a.echeance.mois, a.echeance.annee);
            modele_affiche(mod, a.modele);
            l[0] = a.id; l[1] = a.immat; l[2] = mod; l[3] = etat_affiche(a.etat); l[4] = ech; l[5] = statut;
            ajouter_ligne(tv, l, 6);
            n++;
        }
        fclose(f);
    }
    sprintf(t, "%d avion(s) en maintenance ou à réviser", n);
    ecrire_label(w, "av_mlab1", t);
    return n;
}

void avions_afficher_admin(GtkWidget *w)
{
    avions_admin_liste(w, "", "", 0, "");
    avions_maintenance(w);
}

static void ouvrir_modification_avion(GtkWidget *w)
{
    GtkWidget *fen = create_av_win_modifier();
    char id[10];
    g_object_set_data(G_OBJECT(fen), "fenetre_admin", gtk_widget_get_toplevel(w));
    if (ligne_choisie(lookup_widget(w, "av_tv1"), 0, id, sizeof(id))) {
        ecrire_entry(fen, "avmod_entry_id", id);
        on_avmod_btn_charger_clicked(lookup_widget(fen, "avmod_btn_charger"), NULL);
    } else
        ecrire_label(fen, "avmod_label_message", "Tapez l'ID de l'avion puis cliquez sur « Charger ses informations ».");
    gtk_widget_show(fen);
}

char id_passager_connecte[20] = "";
char id_selection[20] = "";

#define FICHIER_MES_RESERVATIONS "mes_reservations.txt"

enum { COL_ID, COL_PASSAGER, COL_VOL, COL_DATE, COL_DEPART,
       COL_CLASSE, COL_SIEGE, COL_PRIX, COL_STATUT, NB_COL };

void afficher_message(GtkWidget *w, char *nom_label, char *texte)
{
    GtkWidget *label = lookup_widget(w, nom_label);
    if (label != NULL) gtk_label_set_text(GTK_LABEL(label), texte);
}

void afficher_treeview(GtkWidget *liste, char *fichier)
{
    GtkListStore *store;
    GtkTreeIter iter;
    GtkCellRenderer *renderer;
    GtkTreeViewColumn *colonne;
    FILE *f;
    Reservation r;
    char date[20], depart[10], prix[20];
    char *titres[NB_COL] = {"ID", "Passager", "Vol", "Date", "Départ",
                            "Classe", "Siège", "Prix (DT)", "Statut"};
    int i;

    if (liste == NULL) return;
    if (gtk_tree_view_get_column(GTK_TREE_VIEW(liste), 0) == NULL)
    {
        for (i = 0; i < NB_COL; i++)
        {
            renderer = gtk_cell_renderer_text_new();
            colonne  = gtk_tree_view_column_new_with_attributes(titres[i], renderer, "text", i, NULL);
            gtk_tree_view_append_column(GTK_TREE_VIEW(liste), colonne);
        }
    }
    store = gtk_list_store_new(NB_COL, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                               G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                               G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);
    f = fopen(fichier, "r");
    if (f != NULL)
    {
        while (fscanf(f, "%19s %19s %19s %d %d %d %d %d %d %d %19s %5s %d %d %d %f %f %19s",
                      r.id, r.id_passager, r.id_vol,
                      &r.date_vol.jour, &r.date_vol.mois, &r.date_vol.annee,
                      &r.heure_depart.heure, &r.heure_depart.minute,
                      &r.heure_arrivee.heure, &r.heure_arrivee.minute,
                      r.classe, r.siege, &r.repas, &r.pmr, &r.nb_bagages,
                      &r.prix_base, &r.prix_total, r.statut) == 18)
        {
            sprintf(date, "%02d/%02d/%d", r.date_vol.jour, r.date_vol.mois, r.date_vol.annee);
            sprintf(depart, "%02d:%02d", r.heure_depart.heure, r.heure_depart.minute);
            sprintf(prix, "%.2f", r.prix_total);
            gtk_list_store_append(store, &iter);
            gtk_list_store_set(store, &iter,
                               COL_ID, r.id, COL_PASSAGER, r.id_passager, COL_VOL, r.id_vol,
                               COL_DATE, date, COL_DEPART, depart, COL_CLASSE, r.classe,
                               COL_SIEGE, r.siege, COL_PRIX, prix, COL_STATUT, r.statut, -1);
        }
        fclose(f);
    }
    gtk_tree_view_set_model(GTK_TREE_VIEW(liste), GTK_TREE_MODEL(store));
    g_object_unref(store);
}

int id_ligne_selectionnee(GtkTreeView *treeview, char *id)
{
    GtkTreeSelection *selection;
    GtkTreeModel *model;
    GtkTreeIter iter;
    gchar *valeur;

    selection = gtk_tree_view_get_selection(treeview);
    if (!gtk_tree_selection_get_selected(selection, &model, &iter))
        return 0;
    gtk_tree_model_get(model, &iter, COL_ID, &valeur, -1);
    strcpy(id, valeur);
    g_free(valeur);
    return 1;
}

void lire_formulaire(GtkWidget *w, Reservation *r)
{
    guint jour, mois, annee;
    gchar *statut;

    strcpy(r->id,          gtk_entry_get_text(GTK_ENTRY(lookup_widget(w, "entry_id"))));
    strcpy(r->id_passager, gtk_entry_get_text(GTK_ENTRY(lookup_widget(w, "entry_passager"))));
    strcpy(r->id_vol,      gtk_entry_get_text(GTK_ENTRY(lookup_widget(w, "entry_vol"))));
    strncpy(r->siege,      gtk_entry_get_text(GTK_ENTRY(lookup_widget(w, "entry_siege"))), 5);
    r->siege[5] = '\0';

    gtk_calendar_get_date(GTK_CALENDAR(lookup_widget(w, "calendar_date_vol")), &annee, &mois, &jour);
    r->date_vol.jour  = jour;
    r->date_vol.mois  = mois + 1;
    r->date_vol.annee = annee;

    r->heure_depart.heure   = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(lookup_widget(w, "spin_hdep")));
    r->heure_depart.minute  = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(lookup_widget(w, "spin_mdep")));
    r->heure_arrivee.heure  = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(lookup_widget(w, "spin_harr")));
    r->heure_arrivee.minute = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(lookup_widget(w, "spin_marr")));
    r->prix_base  = gtk_spin_button_get_value(GTK_SPIN_BUTTON(lookup_widget(w, "spin_prix_base")));
    r->nb_bagages = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(lookup_widget(w, "spin_bagages")));

    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "radio_eco"))))
        strcpy(r->classe, "Economique");
    else if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "radio_affaires"))))
        strcpy(r->classe, "Affaires");
    else
        strcpy(r->classe, "Premiere");

    r->repas = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "check_repas")));
    r->pmr   = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "check_pmr")));

    statut = gtk_combo_box_get_active_text(GTK_COMBO_BOX(lookup_widget(w, "combobox_statut")));
    if (statut != NULL)
    {
        strcpy(r->statut, statut);
        g_free(statut);
    }
    else
        strcpy(r->statut, "");

    r->prix_total = calculer_prix(r->prix_base, r->classe, r->repas, r->pmr, r->nb_bagages);
}

void remplir_formulaire(GtkWidget *w, Reservation r)
{
    GtkWidget *calendar = lookup_widget(w, "calendar_date_vol");
    char texte[30];

    gtk_entry_set_text(GTK_ENTRY(lookup_widget(w, "entry_id")), r.id);
    gtk_entry_set_text(GTK_ENTRY(lookup_widget(w, "entry_passager")), r.id_passager);
    gtk_entry_set_text(GTK_ENTRY(lookup_widget(w, "entry_vol")), r.id_vol);
    gtk_entry_set_text(GTK_ENTRY(lookup_widget(w, "entry_siege")), r.siege);

    gtk_calendar_select_month(GTK_CALENDAR(calendar), r.date_vol.mois - 1, r.date_vol.annee);
    gtk_calendar_select_day(GTK_CALENDAR(calendar), r.date_vol.jour);

    gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(w, "spin_hdep")), r.heure_depart.heure);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(w, "spin_mdep")), r.heure_depart.minute);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(w, "spin_harr")), r.heure_arrivee.heure);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(w, "spin_marr")), r.heure_arrivee.minute);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(w, "spin_prix_base")), r.prix_base);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(w, "spin_bagages")), r.nb_bagages);

    if (strcmp(r.classe, "Economique") == 0)
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "radio_eco")), TRUE);
    else if (strcmp(r.classe, "Affaires") == 0)
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "radio_affaires")), TRUE);
    else
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "radio_premiere")), TRUE);

    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "check_repas")), r.repas);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "check_pmr")), r.pmr);

    if (strcmp(r.statut, "Confirmee") == 0)
        gtk_combo_box_set_active(GTK_COMBO_BOX(lookup_widget(w, "combobox_statut")), 0);
    else if (strcmp(r.statut, "En_attente") == 0)
        gtk_combo_box_set_active(GTK_COMBO_BOX(lookup_widget(w, "combobox_statut")), 1);
    else
        gtk_combo_box_set_active(GTK_COMBO_BOX(lookup_widget(w, "combobox_statut")), 2);

    sprintf(texte, "%.2f DT", r.prix_total);
    afficher_message(w, "label_prix_total", texte);
}

void vider_formulaire(GtkWidget *w)
{
    gtk_entry_set_text(GTK_ENTRY(lookup_widget(w, "entry_id")), "");
    gtk_entry_set_text(GTK_ENTRY(lookup_widget(w, "entry_passager")), "");
    gtk_entry_set_text(GTK_ENTRY(lookup_widget(w, "entry_vol")), "");
    gtk_entry_set_text(GTK_ENTRY(lookup_widget(w, "entry_siege")), "");
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(w, "spin_hdep")), 0);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(w, "spin_mdep")), 0);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(w, "spin_harr")), 0);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(w, "spin_marr")), 0);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(w, "spin_prix_base")), 0);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(w, "spin_bagages")), 0);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "radio_eco")), TRUE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "check_repas")), FALSE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "check_pmr")), FALSE);
    gtk_combo_box_set_active(GTK_COMBO_BOX(lookup_widget(w, "combobox_statut")), -1);
    afficher_message(w, "label_prix_total", "0.00 DT");
}

void initialiser_admin(GtkWidget *fenetre)
{
    if (lookup_widget(fenetre, "treeview_reservations") == NULL) return;
    afficher_treeview(lookup_widget(fenetre, "treeview_reservations"), FICHIER_RESERVATIONS);
}

int vol_choisi(GtkWidget *w, char *id_vol)
{
    gchar *texte;

    texte = gtk_combo_box_get_active_text(GTK_COMBO_BOX(lookup_widget(w, "combobox_vols")));
    if (texte == NULL)
        return 0;
    sscanf(texte, "%19s", id_vol);
    g_free(texte);
    return 1;
}

void lire_choix_passager(GtkWidget *w, Reservation *r)
{
    strcpy(r->id_passager, id_passager_connecte);
    strcpy(r->id_vol, "");
    vol_choisi(w, r->id_vol);

    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "radio_p_eco"))))
        strcpy(r->classe, "Economique");
    else if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "radio_p_affaires"))))
        strcpy(r->classe, "Affaires");
    else
        strcpy(r->classe, "Premiere");

    strncpy(r->siege, gtk_entry_get_text(GTK_ENTRY(lookup_widget(w, "entry_p_siege"))), 5);
    r->siege[5] = '\0';
    r->repas      = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "check_p_repas")));
    r->pmr        = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "check_p_pmr")));
    r->nb_bagages = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(lookup_widget(w, "spin_p_bagages")));
}

void afficher_mes_reservations(GtkWidget *w)
{
    mes_reservations(FICHIER_RESERVATIONS, FICHIER_MES_RESERVATIONS, id_passager_connecte);
    afficher_treeview(lookup_widget(w, "treeview_mes_reservations"), FICHIER_MES_RESERVATIONS);
}

void initialiser_passager(GtkWidget *fenetre, char *id_passager)
{
    GtkWidget *combo = lookup_widget(fenetre, "combobox_vols");
    FILE *f;
    VolReservation v;
    char ligne[100];

    if (combo == NULL) return;
    strcpy(id_passager_connecte, id_passager);
    sprintf(ligne, "Bienvenue, %s", id_passager);
    afficher_message(fenetre, "label_bienvenue", ligne);

    f = fopen(FICHIER_VOLS, "r");
    if (f != NULL)
    {
        while (lire_vol_reservation(f, &v))
        {
            sprintf(ligne, "%s  %s -> %s", v.id, v.ville_depart, v.destination);
            gtk_combo_box_append_text(GTK_COMBO_BOX(combo), ligne);
        }
        fclose(f);
    }
    afficher_mes_reservations(fenetre);
}

void
on_window_admin_deconnexion_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    deconnexion(objet_graphique);
}

void
on_buttonVFermer_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    aller_onglet(objet_graphique, 0);
}

void
on_entryVRecherche_activate (GtkWidget *objet_graphique, gpointer user_data)
{
    vol_rechercher(objet_graphique);
}

void
on_buttonVRechercher_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    vol_rechercher(objet_graphique);
}

void
on_buttonVToutAfficher_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    vol_tout_afficher(objet_graphique);
}

void
on_checkVFiltreDepart_toggled (GtkWidget *objet_graphique, gpointer user_data)
{
    vol_activer_ville(objet_graphique, "comboVFiltreDepart");
}

void
on_checkVFiltreDestination_toggled (GtkWidget *objet_graphique, gpointer user_data)
{
    vol_activer_ville(objet_graphique, "comboVFiltreDestination");
}

void
on_checkVFiltreDate_toggled (GtkWidget *objet_graphique, gpointer user_data)
{
    vol_activer_date(objet_graphique, "VFiltre");
}

void
on_buttonVFiltrer_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    vol_filtrer(objet_graphique);
}

void
on_treeviewVVols_cursor_changed (GtkWidget *objet_graphique, gpointer user_data)
{
    vol_selectionner(objet_graphique);
}

void
on_spinVPassagers_value_changed (GtkWidget *objet_graphique, gpointer user_data)
{
    vol_maj_coherence(objet_graphique);
    vol_maj_affectation(objet_graphique);
}

void
on_comboVVilles_changed (GtkWidget *objet_graphique, gpointer user_data)
{
    vol_maj_coherence(objet_graphique);
}

void
on_spinHoraireV_value_changed (GtkWidget *objet_graphique, gpointer user_data)
{
    vol_maj_coherence(objet_graphique);
}

void
on_spinDateV_value_changed (GtkWidget *objet_graphique, gpointer user_data)
{
    vol_date_depart_changee(objet_graphique);
}

void
on_buttonVAjouter_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    vol_ajouter(objet_graphique);
    actualiser_tableau_de_bord(objet_graphique);
}

void
on_buttonVModifier_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    vol_modifier(objet_graphique);
}

void
on_buttonVSupprimer_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    vol_supprimer(objet_graphique);
    actualiser_tableau_de_bord(objet_graphique);
}

void
on_buttonVAnnulerVol_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    vol_ouvrir_annulation(objet_graphique);
}

void
on_comboVAvion_changed (GtkWidget *objet_graphique, gpointer user_data)
{
    vol_maj_affectation(objet_graphique);
}

void
on_buttonVAffecter_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    vol_affecter_avion(objet_graphique);
}

void
on_WWboutonRechercher_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    passager_ui_rechercher(objet_graphique);
}

void
on_WWboutonTrier_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    passager_ui_trier(objet_graphique);
}

void
on_WWtreeviewPassagers_row_activated (GtkWidget *objet_graphique, GtkTreePath *path, GtkTreeViewColumn *column, gpointer user_data)
{
    passager_ui_ligne(GTK_TREE_VIEW(objet_graphique), path);
}

void
on_WWboutonAjouter_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    passager_ui_ajouter(objet_graphique);
    actualiser_tableau_de_bord(objet_graphique);
}

void
on_WWboutonModifier_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    passager_ui_modifier(objet_graphique);
}

void
on_WWboutonSupprimer_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    passager_ui_supprimer(objet_graphique);
    actualiser_tableau_de_bord(objet_graphique);
}

void
on_WWboutonQuitter_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    aller_onglet(objet_graphique, 0);
}

void
on_button_deconnexion_admin_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    deconnexion(objet_graphique);
}

void
on_button_chercher_id_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    Reservation r;
    char id[20];
    strcpy(id, gtk_entry_get_text(GTK_ENTRY(lookup_widget(objet_graphique, "entry_id"))));
    if (chercher_reservation(FICHIER_RESERVATIONS, id, &r) == 1)
    {
        remplir_formulaire(objet_graphique, r);
        afficher_message(objet_graphique, "label_message", "Reservation trouvee.");
    }
    else
        afficher_message(objet_graphique, "label_message", "Reservation introuvable.");
}

void
on_button_charger_vol_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    VolReservation v;
    char id_vol[20];
    GtkWidget *calendar = lookup_widget(objet_graphique, "calendar_date_vol");
    strcpy(id_vol, gtk_entry_get_text(GTK_ENTRY(lookup_widget(objet_graphique, "entry_vol"))));
    if (chercher_vol_reservation(FICHIER_VOLS, id_vol, &v) == 1)
    {
        gtk_calendar_select_month(GTK_CALENDAR(calendar), v.date.mois - 1, v.date.annee);
        gtk_calendar_select_day(GTK_CALENDAR(calendar), v.date.jour);
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(objet_graphique, "spin_hdep")), v.heure_depart.heure);
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(objet_graphique, "spin_mdep")), v.heure_depart.minute);
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(objet_graphique, "spin_harr")), v.heure_arrivee.heure);
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(objet_graphique, "spin_marr")), v.heure_arrivee.minute);
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(objet_graphique, "spin_prix_base")), v.prix);
        afficher_message(objet_graphique, "label_message", "Vol charge.");
    }
    else
        afficher_message(objet_graphique, "label_message", "Vol introuvable dans vols.txt.");
}

void
on_button_calculer_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    Reservation r;
    char texte[30];
    lire_formulaire(objet_graphique, &r);
    sprintf(texte, "%.2f DT", r.prix_total);
    afficher_message(objet_graphique, "label_prix_total", texte);
}

void
on_button_rechercher_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    char passager[20], vol[20], classe[20], statut[20], texte[50];
    gchar *choix;
    int n;
    strcpy(passager, gtk_entry_get_text(GTK_ENTRY(lookup_widget(objet_graphique, "entry_f_passager"))));
    strcpy(vol,      gtk_entry_get_text(GTK_ENTRY(lookup_widget(objet_graphique, "entry_f_vol"))));
    choix = gtk_combo_box_get_active_text(GTK_COMBO_BOX(lookup_widget(objet_graphique, "combobox_f_classe")));
    if (choix != NULL) { strcpy(classe, choix); g_free(choix); }
    else strcpy(classe, "");
    choix = gtk_combo_box_get_active_text(GTK_COMBO_BOX(lookup_widget(objet_graphique, "combobox_f_statut")));
    if (choix != NULL) { strcpy(statut, choix); g_free(choix); }
    else strcpy(statut, "");
    n = filtrer_reservations(FICHIER_RESERVATIONS, FICHIER_RESULTAT, passager, vol, classe, statut);
    afficher_treeview(lookup_widget(objet_graphique, "treeview_reservations"), FICHIER_RESULTAT);
    sprintf(texte, "%d reservation(s) trouvee(s).", n);
    afficher_message(objet_graphique, "label_message", texte);
}

void
on_button_afficher_tout_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    afficher_treeview(lookup_widget(objet_graphique, "treeview_reservations"), FICHIER_RESERVATIONS);
    afficher_message(objet_graphique, "label_message", "Toutes les reservations sont affichees.");
}

void
on_treeview_reservations_row_activated (GtkWidget *objet_graphique, GtkTreePath *path, GtkTreeViewColumn *column, gpointer user_data)
{
    Reservation r;
    char id[20];
    if (id_ligne_selectionnee(GTK_TREE_VIEW(objet_graphique), id) &&
        chercher_reservation(FICHIER_RESERVATIONS, id, &r) == 1)
    {
        remplir_formulaire(objet_graphique, r);
        afficher_message(objet_graphique, "label_message", "Reservation chargee dans le formulaire.");
    }
}

void
on_button_ajouter_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    Reservation r;
    char message[100];
    int res;
    lire_formulaire(objet_graphique, &r);
    if (strlen(r.id) == 0)
    {
        generer_id(FICHIER_RESERVATIONS, r.id);
        gtk_entry_set_text(GTK_ENTRY(lookup_widget(objet_graphique, "entry_id")), r.id);
    }
    if (!controle_saisie(r, message))
    {
        message_erreur(objet_graphique, "label_message", message);
        return;
    }
    res = ajouter_reservation(FICHIER_RESERVATIONS, r);
    if (res == 1)
    {
        sprintf(message, "Reservation %s ajoutee.", r.id);
        message_ok(objet_graphique, "label_message", message);
        afficher_treeview(lookup_widget(objet_graphique, "treeview_reservations"), FICHIER_RESERVATIONS);
        actualiser_tableau_de_bord(objet_graphique);
    }
    else if (res == -1) message_erreur(objet_graphique, "label_message", "Cet identifiant de reservation existe deja.");
    else if (res == -2) message_erreur(objet_graphique, "label_message", "Ce passager a deja une reservation sur ce vol.");
    else if (res == -3) message_erreur(objet_graphique, "label_message", "Ce siege est deja pris sur ce vol.");
    else message_erreur(objet_graphique, "label_message", "Erreur d'ecriture du fichier.");
}

void
on_button_modifier_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    Reservation r;
    char message[100];
    lire_formulaire(objet_graphique, &r);
    if (!controle_saisie(r, message))
        afficher_message(objet_graphique, "label_message", message);
    else if (modifier_reservation(FICHIER_RESERVATIONS, r.id, r) == 1)
    {
        afficher_message(objet_graphique, "label_message", "Reservation modifiee.");
        afficher_treeview(lookup_widget(objet_graphique, "treeview_reservations"), FICHIER_RESERVATIONS);
    }
    else
        afficher_message(objet_graphique, "label_message",
                         "Modification impossible : ID introuvable, doublon ou siege pris.");
}

void
on_button_supprimer_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    char id[20];
    strcpy(id, gtk_entry_get_text(GTK_ENTRY(lookup_widget(objet_graphique, "entry_id"))));
    if (supprimer_reservation(FICHIER_RESERVATIONS, id) == 1)
    {
        vider_formulaire(objet_graphique);
        afficher_message(objet_graphique, "label_message", "Reservation supprimee.");
        afficher_treeview(lookup_widget(objet_graphique, "treeview_reservations"), FICHIER_RESERVATIONS);
        actualiser_tableau_de_bord(objet_graphique);
    }
    else
        afficher_message(objet_graphique, "label_message", "Suppression impossible : ID introuvable.");
}

void
on_button_vider_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    vider_formulaire(objet_graphique);
    afficher_message(objet_graphique, "label_message", "Nouveau formulaire.");
}

void
on_btn_ajouter_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    GtkWidget *fen = create_win_form_personnel();
    g_object_set_data(G_OBJECT(fen), "fenetre_admin", gtk_widget_get_toplevel(objet_graphique));
    gtk_widget_show(fen);
}

void
on_btn_rechercher_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    char fonction[20], base[40], texte[40];
    int dispo = -1;
    GtkWidget *tv = lookup_widget(objet_graphique, "treeview_personnel");

    lire_combo(objet_graphique, "combo_filtre_fonction", fonction, sizeof(fonction));
    lire_combo(objet_graphique, "padm_combo_filtre_base", base, sizeof(base));
    lire_entry(objet_graphique, "entry_recherche", texte, sizeof(texte));
    if (strcmp(fonction, "Toutes") == 0) strcpy(fonction, "");
    if (strcmp(base, "Toutes") == 0) strcpy(base, "");
    if (lire_toggle(objet_graphique, "padm_radio_disponibles")) dispo = 1;
    if (lire_toggle(objet_graphique, "padm_radio_indisponibles")) dispo = 0;
    filtrer_personnel(FICHIER_PERSONNEL, fonction, base, dispo, FICHIER_PERS_FILTRE);
    afficher_personnel(tv, FICHIER_PERS_FILTRE, texte);
    statistiques_admin(objet_graphique);
}

void
on_btn_retour_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    aller_onglet(objet_graphique, 0);
}

void
on_btn_modifier_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    GtkWidget *fen = create_win_pers_modifier();
    char id[20];
    g_object_set_data(G_OBJECT(fen), "fenetre_admin", gtk_widget_get_toplevel(objet_graphique));
    if (ligne_choisie(lookup_widget(objet_graphique, "treeview_personnel"), 0, id, sizeof(id))) {
        ecrire_entry(fen, "pmod_entry_id", id);
        on_pmod_btn_charger_clicked(lookup_widget(fen, "pmod_btn_charger"), NULL);
    }
    gtk_widget_show(fen);
}

void
on_btn_supprimer_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    GtkWidget *fen = create_win_pers_supprimer();
    char id[20];
    g_object_set_data(G_OBJECT(fen), "fenetre_admin", gtk_widget_get_toplevel(objet_graphique));
    if (ligne_choisie(lookup_widget(objet_graphique, "treeview_personnel"), 0, id, sizeof(id))) {
        ecrire_entry(fen, "psup_entry_id", id);
        on_psup_btn_chercher_clicked(lookup_widget(fen, "psup_btn_chercher"), NULL);
    }
    gtk_widget_show(fen);
}

void
on_padm_btn_licences_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    GtkWidget *dlg = create_dlg_pers_licences();
    GtkWidget *tv = lookup_widget(dlg, "dlg_lic_treeview");
    GtkWidget *pb = lookup_widget(dlg, "dlg_lic_progress");
    static const char *titres[] = {"ID", "Nom", "Fonction", "Heures de vol", "Licence"};
    const char *l[5];
    FILE *f = fopen(FICHIER_PERSONNEL, "r");
    Personnel p;
    char nom[64], h[12];
    int total = 0, valides = 0;

    preparer_tableau(tv, titres, 5);
    if (f != NULL) {
        while (lire_pers(f, &p)) {
            sprintf(nom, "%s %s", p.prenom, p.nom);
            sprintf(h, "%.1f", p.heures_vol);
            l[0] = p.id; l[1] = nom; l[2] = p.fonction; l[3] = h;
            l[4] = (p.heures_vol <= 900) ? "Valide" : "Limite annuelle dépassée";
            ajouter_ligne(tv, l, 5);
            total++;
            if (p.heures_vol <= 900) valides++;
        }
        fclose(f);
    }
    if (pb != NULL) gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(pb), total ? (double) valides / total : 0);
    gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
}

void
on_padm_mi_stats_activate (GtkWidget *objet_graphique, gpointer user_data)
{
    int total, pil, copil, cab, dispo;
    char t[200];
    statistiques_personnel(FICHIER_PERSONNEL, &total, &pil, &copil, &cab, &dispo);
    sprintf(t, "Total : %d\nPilotes : %d\nCopilotes : %d\nPersonnel de cabine : %d\nDisponibles : %d",
            total, pil, copil, cab, dispo);
    message_info(objet_graphique, t);
}

void
on_padm_mi_apropos_activate (GtkWidget *objet_graphique, gpointer user_data)
{
    message_info(objet_graphique, "Carthage Airways - Module 4 : gestion du personnel navigant\nProjet C - Esprit 3B3");
}

void
on_padm_tb_disponibles_toggled (GtkWidget *objet_graphique, gpointer user_data)
{
    GtkWidget *tv = lookup_widget(objet_graphique, "treeview_personnel");
    if (gtk_toggle_tool_button_get_active(GTK_TOGGLE_TOOL_BUTTON(objet_graphique))) {
        filtrer_personnel(FICHIER_PERSONNEL, "", "", 1, FICHIER_PERS_FILTRE);
        afficher_personnel(tv, FICHIER_PERS_FILTRE, "");
    } else
        afficher_personnel(tv, FICHIER_PERSONNEL, "");
}

void
on_window_espace_passager_deconnexion_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    deconnexion(objet_graphique);
}

void
on_checkVPassDepart_toggled (GtkWidget *objet_graphique, gpointer user_data)
{
    vol_activer_ville(objet_graphique, "comboVPassDepart");
}

void
on_checkVPassDestination_toggled (GtkWidget *objet_graphique, gpointer user_data)
{
    vol_activer_ville(objet_graphique, "comboVPassDestination");
}

void
on_checkVPassDate_toggled (GtkWidget *objet_graphique, gpointer user_data)
{
    vol_activer_date(objet_graphique, "VPass");
}

void
on_buttonVPassRechercher_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    vol_rechercher_passager(objet_graphique);
}

void
on_treeviewVPassVols_cursor_changed (GtkWidget *objet_graphique, gpointer user_data)
{
    vol_detail_passager(objet_graphique);
}

void
on_button_deconnexion_passager_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    deconnexion(objet_graphique);
}

void
on_combobox_vols_changed (GtkWidget *objet_graphique, gpointer user_data)
{
    VolReservation v;
    char id_vol[20], texte[200];
    if (vol_choisi(objet_graphique, id_vol) && chercher_vol_reservation(FICHIER_VOLS, id_vol, &v) == 1)
    {
        sprintf(texte, "%s -> %s, le %02d/%02d/%d\nDepart %02d:%02d, arrivee %02d:%02d\nPrix de base : %.2f DT",
                v.ville_depart, v.destination, v.date.jour, v.date.mois, v.date.annee,
                v.heure_depart.heure, v.heure_depart.minute,
                v.heure_arrivee.heure, v.heure_arrivee.minute, v.prix);
        afficher_message(objet_graphique, "label_p_infos_vol", texte);
    }
}

void
on_button_p_calculer_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    Reservation r;
    VolReservation v;
    char texte[50];
    lire_choix_passager(objet_graphique, &r);
    if (chercher_vol_reservation(FICHIER_VOLS, r.id_vol, &v) == 1)
    {
        r.prix_total = calculer_prix(v.prix, r.classe, r.repas, r.pmr, r.nb_bagages);
        sprintf(texte, "%.2f DT", r.prix_total);
        afficher_message(objet_graphique, "label_p_prix", texte);
    }
    else
        afficher_message(objet_graphique, "label_p_prix", "Choisissez un vol");
}

void
on_button_confirmer_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    Reservation r;
    char message[150];
    char texte[30];
    lire_choix_passager(objet_graphique, &r);
    if (reserver_vol(FICHIER_RESERVATIONS, FICHIER_VOLS, &r, message) == 1)
    {
        sprintf(texte, "%.2f DT", r.prix_total);
        afficher_message(objet_graphique, "label_p_prix", texte);
        afficher_mes_reservations(objet_graphique);
    }
    afficher_message(objet_graphique, "label_p_note_conflit", message);
}

void
on_treeview_mes_reservations_row_activated (GtkWidget *objet_graphique, GtkTreePath *path, GtkTreeViewColumn *column, gpointer user_data)
{
    on_treeview_mes_reservations_cursor_changed(objet_graphique, user_data);
}

void
on_treeview_mes_reservations_cursor_changed (GtkWidget *objet_graphique, gpointer user_data)
{
    if (id_ligne_selectionnee(GTK_TREE_VIEW(objet_graphique), id_selection))
        afficher_message(objet_graphique, "label_p_selection", id_selection);
}

void
on_button_p_modifier_siege_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    char nouveau[6];
    strncpy(nouveau, gtk_entry_get_text(GTK_ENTRY(lookup_widget(objet_graphique, "entry_p_nouveau_siege"))), 5);
    nouveau[5] = '\0';
    if (strlen(id_selection) == 0)
        afficher_message(objet_graphique, "label_p_remboursement", "Choisissez d'abord une reservation.");
    else if (modifier_siege(FICHIER_RESERVATIONS, id_selection, id_passager_connecte, nouveau) == 1)
    {
        afficher_message(objet_graphique, "label_p_remboursement", "Siege modifie.");
        afficher_mes_reservations(objet_graphique);
    }
    else
        afficher_message(objet_graphique, "label_p_remboursement",
                         "Modification impossible : siege invalide ou deja pris, ou reservation annulee.");
}

void
on_button_p_annuler_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    float montant;
    char texte[100];
    if (strlen(id_selection) == 0)
    {
        afficher_message(objet_graphique, "label_p_remboursement", "Choisissez d'abord une reservation.");
        return;
    }
    montant = annuler_reservation(FICHIER_RESERVATIONS, id_selection, id_passager_connecte);
    if (montant >= 0)
    {
        sprintf(texte, "Reservation %s annulee. Remboursement : %.2f DT", id_selection, montant);
        afficher_message(objet_graphique, "label_p_remboursement", texte);
        afficher_mes_reservations(objet_graphique);
    }
    else
        afficher_message(objet_graphique, "label_p_remboursement",
                         "Annulation impossible : reservation introuvable ou deja annulee.");
}

void
on_WWboutonMettreAJour_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    passager_ui_maj_espace(objet_graphique);
}

void
on_WWboutonRetour_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    gtk_notebook_set_current_page(GTK_NOTEBOOK(lookup_widget(objet_graphique, "window_espace_passager_notebook")), 0);
}

void
on_btn_login_quitter_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    gtk_main_quit();
}

void
on_btn_login_connexion_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    GtkWidget *login_window, *fenetre;
    char login[30], mdp[30], role[20];

    login_window = lookup_widget(objet_graphique, "login_window");
    lire_entry(objet_graphique, "entry_login_user", login, sizeof(login));
    lire_entry(objet_graphique, "entry_login_mdp", mdp, sizeof(mdp));

    if (strlen(login) == 0 || strlen(mdp) == 0) {
        ecrire_label(objet_graphique, "label_login_message", "Veuillez remplir le login et le mot de passe.");
        return;
    }
    if (!verifier_connexion(FICHIER_UTILISATEURS, login, mdp, role)) {
        ecrire_label(objet_graphique, "label_login_message", "Login ou mot de passe incorrect.");
        return;
    }

    strcpy(utilisateur_connecte, login);
    strcpy(role_connecte, role);

    if (strcmp(role, "admin") == 0) {
        fenetre = create_window_admin();
        remplir_espace_admin(fenetre);
    } else if (strcmp(role, "personnel") == 0) {
        fenetre = create_win_pers_espace();
        remplir_espace_personnel(fenetre);
    } else {
        fenetre = create_window_espace_passager();
        remplir_espace_passager(fenetre);
    }
    g_signal_connect(G_OBJECT(fenetre), "destroy", G_CALLBACK(gtk_main_quit), NULL);
    gtk_widget_show(fenetre);

    g_signal_handlers_disconnect_by_func(G_OBJECT(login_window), G_CALLBACK(gtk_main_quit), NULL);
    gtk_widget_destroy(login_window);
}

void
on_pform_calendar_embauche_day_selected (GtkWidget *objet_graphique, gpointer user_data)
{
    guint a, m, j;
    char t[60];
    gtk_calendar_get_date(GTK_CALENDAR(objet_graphique), &a, &m, &j);
    sprintf(t, "Date d'embauche : %02u/%02u/%04u", j, m + 1, a);
    ecrire_label(objet_graphique, "label_from_message", t);
}

void
on_btn_form_annuler_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    gtk_widget_destroy(gtk_widget_get_toplevel(objet_graphique));
}

void
on_btn_form_enregistrer_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    Personnel p;
    guint a, m, j;
    int code;
    GtkWidget *fen = gtk_widget_get_toplevel(objet_graphique);
    GtkWidget *admin = g_object_get_data(G_OBJECT(fen), "fenetre_admin");

    memset(&p, 0, sizeof(p));
    lire_entry(objet_graphique, "entry_id", p.id, sizeof(p.id));
    lire_entry(objet_graphique, "entry_login", p.login, sizeof(p.login));
    lire_entry(objet_graphique, "entry_nom", p.nom, sizeof(p.nom));
    lire_entry(objet_graphique, "entry_prenom", p.prenom, sizeof(p.prenom));
    lire_entry(objet_graphique, "pform_entry_cin", p.cin, sizeof(p.cin));
    lire_entry(objet_graphique, "entry_telephone", p.telephone, sizeof(p.telephone));
    lire_entry(objet_graphique, "entry_email", p.mail, sizeof(p.mail));
    p.date_naissance.pers_jour = lire_spin(objet_graphique, "pform_spin_jour");
    p.date_naissance.pers_mois = lire_spin(objet_graphique, "pform_spin_mois");
    p.date_naissance.pers_annee = lire_spin(objet_graphique, "pform_spin_annee");
    p.heures_vol = lire_spin_f(objet_graphique, "pform_spin_heures");
    lire_combo(objet_graphique, "combo_fonction", p.fonction, sizeof(p.fonction));
    lire_combo(objet_graphique, "pform_combo_grade", p.grade, sizeof(p.grade));
    if (strlen(p.grade) == 0) strcpy(p.grade, "-");
    lire_combo(objet_graphique, "combo_base", p.base, sizeof(p.base));
    p.check_disponible = lire_toggle(objet_graphique, "check_disponible");
    gtk_calendar_get_date(GTK_CALENDAR(lookup_widget(objet_graphique, "pform_calendar_embauche")), &a, &m, &j);
    p.date_embauche.pers_jour = j; p.date_embauche.pers_mois = m + 1; p.date_embauche.pers_annee = a;

    code = controle_saisie_personnel(FICHIER_PERSONNEL, p);
    if (code == 1)      ecrire_label(objet_graphique, "label_from_message", "Remplissez tous les champs obligatoires (*)");
    else if (code == 2) ecrire_label(objet_graphique, "label_from_message", "Le téléphone doit contenir 8 chiffres");
    else if (code == 3) ecrire_label(objet_graphique, "label_from_message", "Adresse email invalide");
    else if (code == 4) ecrire_label(objet_graphique, "label_from_message", "Le CIN doit contenir 8 chiffres");
    else if (code == 5) ecrire_label(objet_graphique, "label_from_message", "Date invalide");
    else if (code == 6) ecrire_label(objet_graphique, "label_from_message", "Cet ID existe déjà");
    else if (code == 7) ecrire_label(objet_graphique, "label_from_message", "Ce login existe déjà");
    else if (ajouter_personnel(FICHIER_PERSONNEL, p)) {
        if (admin != NULL && GTK_IS_WIDGET(admin)) {
            char t[80];
            personnel_afficher_admin(admin);
            actualiser_tableau_de_bord(admin);
            sprintf(t, "Membre %s ajouté avec succès.", p.id);
            statut_admin(admin, t);
        }
        gtk_widget_hide(fen);
    } else
        ecrire_label(objet_graphique, "label_from_message", "Erreur d'écriture du fichier");
}

void
on_btn_pers_deconnexion_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    deconnexion(objet_graphique);
}

void
on_btn_pers_quitter_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    deconnexion(objet_graphique);
}

void
on_btn_pers_rechercher_vol_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    char valeur[40], t[160];
    GtkWidget *cb = lookup_widget(objet_graphique, "combo_pers_critere");
    int n;
    lire_entry(objet_graphique, "entry_pers_valeur_vol", valeur, sizeof(valeur));
    if (strlen(valeur) > 0 && gtk_combo_box_get_active(GTK_COMBO_BOX(cb)) < 0) {
        message_erreur(objet_graphique, "label_pers_message_vol",
                       "Choisissez d'abord « Rechercher selon » : numéro de vol, aéroport de départ, aéroport d'arrivée, date ou avion.");
        return;
    }
    n = rafraichir_vols(objet_graphique, valeur);
    if (n < 0) {
        sprintf(t, "L'avion « %s » n'existe pas dans la liste des avions.", valeur);
        message_erreur(objet_graphique, "label_pers_message_vol", t);
    } else if (n == 0) {
        message_erreur(objet_graphique, "label_pers_message_vol", "Aucun vol disponible ne correspond à votre recherche.");
    } else {
        sprintf(t, "%d vol(s) disponible(s) trouvé(s).", n);
        message_ok(objet_graphique, "label_pers_message_vol", t);
    }
}

void
on_btn_pers_affectation_vol_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    choisir_vol(objet_graphique);
}

void
on_pers_mi_apropos_activate (GtkWidget *objet_graphique, gpointer user_data)
{
    on_padm_mi_apropos_activate(objet_graphique, user_data);
}

void
on_btn_pers_confirmer_profil_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    personnel_afficher_espace(objet_graphique);
}

void
on_toggle_pers_edition_toggled (GtkWidget *objet_graphique, gpointer user_data)
{
    int oui = lire_toggle(objet_graphique, "toggle_pers_edition");
    const char *champs[] = {"entry_pers_nom", "entry_pers_prenom", "entry_pers_cin", "entry_pers_mail",
                            "entry_pers_telephone"};
    int i;
    for (i = 0; i < 5; i++)
        gtk_editable_set_editable(GTK_EDITABLE(lookup_widget(objet_graphique, champs[i])), oui);
    sensible(objet_graphique, "spin_pers_jour", oui);
    sensible(objet_graphique, "spin_pers_mois", oui);
    sensible(objet_graphique, "spin_pers_annee", oui);
    sensible(objet_graphique, "btn_pers_modifier_infos", oui);
}

void
on_btn_pers_modifier_infos_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    Personnel p;
    char tel[20], mail[60];
    if (!membre_connecte(&p)) return;
    lire_entry(objet_graphique, "entry_pers_nom", p.nom, sizeof(p.nom));
    lire_entry(objet_graphique, "entry_pers_prenom", p.prenom, sizeof(p.prenom));
    lire_entry(objet_graphique, "entry_pers_cin", p.cin, sizeof(p.cin));
    lire_entry(objet_graphique, "entry_pers_mail", mail, sizeof(mail));
    lire_entry(objet_graphique, "entry_pers_telephone", tel, sizeof(tel));
    if (strlen(tel) != 8) { message_info(objet_graphique, "Le téléphone doit contenir 8 chiffres."); return; }
    if (strchr(mail, '@') == NULL) { message_info(objet_graphique, "Adresse email invalide."); return; }
    strcpy(p.telephone, tel);
    strcpy(p.mail, mail);
    p.date_naissance.pers_jour = lire_spin(objet_graphique, "spin_pers_jour");
    p.date_naissance.pers_mois = lire_spin(objet_graphique, "spin_pers_mois");
    p.date_naissance.pers_annee = lire_spin(objet_graphique, "spin_pers_annee");
    if (modifier_personnel(FICHIER_PERSONNEL, p.id, p)) {
        message_info(objet_graphique, "Vos informations ont été modifiées.");
        ecrire_toggle(objet_graphique, "toggle_pers_edition", 0);
        personnel_afficher_espace(objet_graphique);
    }
}

void
on_btn_pers_confirmer_planning_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    Personnel p;
    char vol[20];
    if (!membre_connecte(&p)) return;
    if (!ligne_choisie(lookup_widget(objet_graphique, "treeview_pers_planning"), 0, vol, sizeof(vol))) {
        message_info(objet_graphique, "Sélectionnez un vol du planning.");
        return;
    }
    modifier_statut_affectation_personnel(FICHIER_AFFECTATIONS, p.id, vol, 1);
    afficher_planning(objet_graphique, p);
}

void
on_calendar_pers_planning_day_selected (GtkWidget *objet_graphique, gpointer user_data)
{
    guint a, m, j;
    char t[80];
    gtk_calendar_get_date(GTK_CALENDAR(objet_graphique), &a, &m, &j);
    sprintf(t, "Votre planning de vols (date choisie : %02u/%02u/%04u)", j, m + 1, a);
    ecrire_label(objet_graphique, "label_pers_plan_info", t);
}

void
on_btn_pers_demande_affectation_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    GtkWidget *nb = lookup_widget(objet_graphique, "notebook_pers");
    if (nb != NULL) gtk_notebook_set_current_page(GTK_NOTEBOOK(nb), 2);
    message_ok(objet_graphique, "label_pers_message_vol",
               "Choisissez un vol dans la liste puis cliquez sur « Choisir ce vol ».");
}

void
on_btn_pers_demande_modification_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    Personnel p;
    char vol[20], t[120];
    if (!membre_connecte(&p)) return;
    if (!ligne_choisie(lookup_widget(objet_graphique, "treeview_pers_planning"), 0, vol, sizeof(vol))) {
        message_info(objet_graphique, "Sélectionnez un vol du planning.");
        return;
    }
    modifier_statut_affectation_personnel(FICHIER_AFFECTATIONS, p.id, vol, 2);
    sprintf(t, "Demande de modification envoyée pour le vol %s (statut : retardé).", vol);
    message_info(objet_graphique, t);
    afficher_planning(objet_graphique, p);
}

void
on_btn_pers_confirmer_vol_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    Personnel p;
    char t[160];
    char *m;
    if (!membre_connecte(&p)) return;
    if (strlen(vol_choisi_pers) == 0) {
        message_erreur(objet_graphique, "label_pers_message_vol",
                       "Choisissez d'abord un vol dans la liste puis cliquez sur « Choisir ce vol ».");
        return;
    }
    modifier_statut_affectation_personnel(FICHIER_AFFECTATIONS, p.id, vol_choisi_pers, 1);
    m = g_markup_printf_escaped("Affectation confirmée : <b>%s</b>", vol_choisi_pers);
    ecrire_markup(objet_graphique, "label_pers_vol_choisi", m);
    g_free(m);
    sprintf(t, "Votre affectation au vol %s est confirmée. Elle apparaît dans votre planning.", vol_choisi_pers);
    message_ok(objet_graphique, "label_pers_message_vol", t);
    strcpy(vol_choisi_pers, "");
    afficher_planning(objet_graphique, p);
}

void
on_avc_btn_rechercher_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    char texte[40], t[160];
    int critere = gtk_combo_box_get_active(GTK_COMBO_BOX(lookup_widget(objet_graphique, "avc_combo_critere")));
    int n;
    Avion a;
    lire_entry(objet_graphique, "avc_entry_recherche", texte, sizeof(texte));
    if (strlen(texte) == 0) {
        avc_afficher(objet_graphique, -1, "");
        message_erreur(objet_graphique, "avc_label_message", "Tapez l'ID, l'immatriculation ou le modèle de l'avion recherché.");
        return;
    }
    n = avc_afficher(objet_graphique, critere, texte);
    if (n == 0 && !avion_existe(critere, texte)) {
        sprintf(t, "L'avion « %s » n'existe pas dans la liste des avions.", texte);
        message_erreur(objet_graphique, "avc_label_message", t);
    } else if (n == 0) {
        message_erreur(objet_graphique, "avc_label_message",
                       "Cet avion existe mais ne correspond pas aux filtres choisis (état, places disponibles).");
    } else {
        sprintf(t, "%d avion(s) trouvé(s).", n);
        message_ok(objet_graphique, "avc_label_message", t);
        if (n == 1 && avion_trouve(texte, &a)) avc_details(objet_graphique, a);
    }
}

void
on_avc_btn_tout_afficher_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    ecrire_entry(objet_graphique, "avc_entry_recherche", "");
    ecrire_toggle(objet_graphique, "avc_radio_tous", 1);
    ecrire_toggle(objet_graphique, "avc_check_places", 0);
    avc_afficher(objet_graphique, -1, "");
    ecrire_label(objet_graphique, "avc_label_message", "");
}

void
on_avc_treeview_avions_row_activated (GtkWidget *objet_graphique, GtkTreePath *path, GtkTreeViewColumn *column, gpointer user_data)
{
    on_avc_treeview_avions_cursor_changed(objet_graphique, user_data);
}

void
on_avc_treeview_avions_cursor_changed (GtkWidget *objet_graphique, gpointer user_data)
{
    char id[10];
    Avion a;
    if (ligne_choisie(objet_graphique, 0, id, sizeof(id)) && chercher_avion(FICHIER_AVIONS, id, &a))
        avc_details(objet_graphique, a);
}

void
on_pmod_btn_charger_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    char id[20];
    Personnel p;
    lire_entry(objet_graphique, "pmod_entry_id", id, sizeof(id));
    if (!chercher_personnel(FICHIER_PERSONNEL, id, &p)) {
        ecrire_label(objet_graphique, "pmod_label_message", "Membre introuvable.");
        return;
    }
    ecrire_entry(objet_graphique, "pmod_entry_login", p.login);
    ecrire_entry(objet_graphique, "pmod_entry_cin", p.cin);
    ecrire_entry(objet_graphique, "pmod_entry_nom", p.nom);
    ecrire_entry(objet_graphique, "pmod_entry_prenom", p.prenom);
    ecrire_spin(objet_graphique, "pmod_spin_jour", p.date_naissance.pers_jour);
    ecrire_spin(objet_graphique, "pmod_spin_mois", p.date_naissance.pers_mois);
    ecrire_spin(objet_graphique, "pmod_spin_annee", p.date_naissance.pers_annee);
    ecrire_spin(objet_graphique, "pmod_spin_emb_jour", p.date_embauche.pers_jour);
    ecrire_spin(objet_graphique, "pmod_spin_emb_mois", p.date_embauche.pers_mois);
    ecrire_spin(objet_graphique, "pmod_spin_emb_annee", p.date_embauche.pers_annee);
    choisir_combo(objet_graphique, "pmod_combo_fonction", p.fonction);
    choisir_combo(objet_graphique, "pmod_combo_grade", p.grade);
    choisir_combo(objet_graphique, "pmod_combo_base", p.base);
    ecrire_spin(objet_graphique, "pmod_spin_heures", p.heures_vol);
    ecrire_entry(objet_graphique, "pmod_entry_telephone", p.telephone);
    ecrire_entry(objet_graphique, "pmod_entry_email", p.mail);
    ecrire_toggle(objet_graphique, "pmod_check_disponible", p.check_disponible);
    ecrire_label(objet_graphique, "pmod_label_message", "Informations chargées.");
}

void
on_pmod_btn_annuler_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    gtk_widget_destroy(gtk_widget_get_toplevel(objet_graphique));
}

void
on_pmod_btn_valider_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    char id[20];
    Personnel p;
    GtkWidget *admin = g_object_get_data(G_OBJECT(gtk_widget_get_toplevel(objet_graphique)), "fenetre_admin");

    lire_entry(objet_graphique, "pmod_entry_id", id, sizeof(id));
    if (!chercher_personnel(FICHIER_PERSONNEL, id, &p)) {
        ecrire_label(objet_graphique, "pmod_label_message", "Membre introuvable.");
        return;
    }
    lire_entry(objet_graphique, "pmod_entry_login", p.login, sizeof(p.login));
    lire_entry(objet_graphique, "pmod_entry_cin", p.cin, sizeof(p.cin));
    lire_entry(objet_graphique, "pmod_entry_nom", p.nom, sizeof(p.nom));
    lire_entry(objet_graphique, "pmod_entry_prenom", p.prenom, sizeof(p.prenom));
    p.date_naissance.pers_jour = lire_spin(objet_graphique, "pmod_spin_jour");
    p.date_naissance.pers_mois = lire_spin(objet_graphique, "pmod_spin_mois");
    p.date_naissance.pers_annee = lire_spin(objet_graphique, "pmod_spin_annee");
    p.date_embauche.pers_jour = lire_spin(objet_graphique, "pmod_spin_emb_jour");
    p.date_embauche.pers_mois = lire_spin(objet_graphique, "pmod_spin_emb_mois");
    p.date_embauche.pers_annee = lire_spin(objet_graphique, "pmod_spin_emb_annee");
    lire_combo(objet_graphique, "pmod_combo_fonction", p.fonction, sizeof(p.fonction));
    lire_combo(objet_graphique, "pmod_combo_grade", p.grade, sizeof(p.grade));
    if (strlen(p.grade) == 0) strcpy(p.grade, "-");
    lire_combo(objet_graphique, "pmod_combo_base", p.base, sizeof(p.base));
    p.heures_vol = lire_spin_f(objet_graphique, "pmod_spin_heures");
    lire_entry(objet_graphique, "pmod_entry_telephone", p.telephone, sizeof(p.telephone));
    lire_entry(objet_graphique, "pmod_entry_email", p.mail, sizeof(p.mail));
    p.check_disponible = lire_toggle(objet_graphique, "pmod_check_disponible");

    if (strlen(p.nom) == 0 || strlen(p.prenom) == 0 || strlen(p.fonction) == 0) {
        ecrire_label(objet_graphique, "pmod_label_message", "Nom, prénom et fonction obligatoires.");
        return;
    }
    if (modifier_personnel(FICHIER_PERSONNEL, id, p)) {
        if (admin != NULL && GTK_IS_WIDGET(admin)) {
            char t[80];
            personnel_afficher_admin(admin);
            sprintf(t, "Modifications enregistrées pour le membre %s.", id);
            statut_admin(admin, t);
        }
        gtk_widget_hide(gtk_widget_get_toplevel(objet_graphique));
    } else
        ecrire_label(objet_graphique, "pmod_label_message", "Erreur lors de la modification.");
}

void
on_psup_btn_chercher_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    char id[20], t[100];
    Personnel p;
    lire_entry(objet_graphique, "psup_entry_id", id, sizeof(id));
    if (!chercher_personnel(FICHIER_PERSONNEL, id, &p)) {
        ecrire_label(objet_graphique, "psup_label_message", "Membre introuvable.");
        return;
    }
    sprintf(t, "<b>%s %s</b>", p.prenom, p.nom); ecrire_markup(objet_graphique, "psup_label_nom", t);
    sprintf(t, "<b>%s</b>", p.fonction);         ecrire_markup(objet_graphique, "psup_label_fonction", t);
    sprintf(t, "<b>%s</b>", p.base);             ecrire_markup(objet_graphique, "psup_label_base", t);
    sprintf(t, "<b>%s</b>", p.login);            ecrire_markup(objet_graphique, "psup_label_login", t);
    ecrire_label(objet_graphique, "psup_label_message", "Cochez la case puis cliquez sur Supprimer.");
}

void
on_psup_btn_annuler_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    gtk_widget_destroy(gtk_widget_get_toplevel(objet_graphique));
}

void
on_psup_btn_supprimer_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    char id[20];
    GtkWidget *admin = g_object_get_data(G_OBJECT(gtk_widget_get_toplevel(objet_graphique)), "fenetre_admin");
    if (!lire_toggle(objet_graphique, "psup_check_confirmer")) {
        ecrire_label(objet_graphique, "psup_label_message", "Cochez d'abord la case de confirmation.");
        return;
    }
    lire_entry(objet_graphique, "psup_entry_id", id, sizeof(id));
    if (supprimer_personnel(FICHIER_PERSONNEL, id)) {
        if (admin != NULL && GTK_IS_WIDGET(admin)) {
            char t[80];
            personnel_afficher_admin(admin);
            actualiser_tableau_de_bord(admin);
            sprintf(t, "Membre %s supprimé.", id);
            statut_admin(admin, t);
        }
        gtk_widget_hide(gtk_widget_get_toplevel(objet_graphique));
    } else
        ecrire_label(objet_graphique, "psup_label_message", "Membre introuvable.");
}

gboolean
on_windowAnnulationVol_delete_event (GtkWidget *objet_graphique, GdkEvent *event, gpointer user_data)
{
  return FALSE;

}

void
on_buttonVConfirmerAnnulation_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    vol_confirmer_annulation(objet_graphique);
}

void
on_buttonVRetourAnnulation_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    gtk_widget_destroy(gtk_widget_get_toplevel(objet_graphique));
}

void
on_btn_pers_tous_vols_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    ecrire_entry(objet_graphique, "entry_pers_valeur_vol", "");
    gtk_combo_box_set_active(GTK_COMBO_BOX(lookup_widget(objet_graphique, "combo_pers_critere")), -1);
    ecrire_toggle(objet_graphique, "radio_pers_tous_vols", 1);
    afficher_vols_dispo(objet_graphique, -1, "");
    ecrire_label(objet_graphique, "label_pers_message_vol", "");
}

void
on_av_but1_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    Avion a;
    char t[120];
    int res;
    memset(&a, 0, sizeof(a));
    lire_entry(objet_graphique, "av_ent1", a.id, sizeof(a.id));
    lire_entry(objet_graphique, "av_ent3", a.immat, sizeof(a.immat));
    lire_entry(objet_graphique, "av_ent2", a.modele, sizeof(a.modele));
    a.capacite = lire_spin(objet_graphique, "av_sb_capacite");
    a.places_reservees = lire_spin(objet_graphique, "av_sb1");
    a.heures_vol = lire_spin(objet_graphique, "av_sb6");
    a.revision.jour = lire_spin(objet_graphique, "av_sb2");
    a.revision.mois = lire_spin(objet_graphique, "av_sb3");
    a.revision.annee = lire_spin(objet_graphique, "av_sb4");
    a.echeance.jour = lire_spin(objet_graphique, "av_sb7");
    a.echeance.mois = lire_spin(objet_graphique, "av_sb8");
    a.echeance.annee = lire_spin(objet_graphique, "av_sb9");
    if (lire_toggle(objet_graphique, "av_rb2")) strcpy(a.etat, ETAT_MAINTENANCE);
    else if (lire_toggle(objet_graphique, "av_rb3")) strcpy(a.etat, ETAT_INDISPONIBLE);
    else strcpy(a.etat, ETAT_OPERATIONNEL);

    if (!controle_avion(a, t)) {
        message_erreur(objet_graphique, "av_lab_message", t);
        return;
    }
    res = ajouter_avion(FICHIER_AVIONS, a);
    if (res == 1) {
        sprintf(t, "%d", places_disponibles(a));
        ecrire_label(objet_graphique, "av_lab_dispo", t);
        sprintf(t, "Avion %s (%s) ajouté.", a.id, a.immat);
        message_ok(objet_graphique, "av_lab_message", t);
        avions_afficher_admin(objet_graphique);
        actualiser_tableau_de_bord(objet_graphique);
    } else if (res == -1) {
        sprintf(t, "L'identifiant %s existe déjà.", a.id);
        message_erreur(objet_graphique, "av_lab_message", t);
    } else if (res == -2) {
        sprintf(t, "L'immatriculation %s existe déjà.", a.immat);
        message_erreur(objet_graphique, "av_lab_message", t);
    } else
        message_erreur(objet_graphique, "av_lab_message", "Erreur d'écriture du fichier avions.txt.");
}

void
on_av_but2_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    ouvrir_modification_avion(objet_graphique);
}

void
on_av_but3_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    char id[10], t[80];
    if (!ligne_choisie(lookup_widget(objet_graphique, "av_tv1"), 0, id, sizeof(id))) {
        message_erreur(objet_graphique, "av_lab_message", "Sélectionnez un avion dans la liste.");
        return;
    }
    if (supprimer_avion(FICHIER_AVIONS, id)) {
        sprintf(t, "Avion %s supprimé.", id);
        message_ok(objet_graphique, "av_lab_message", t);
        avions_afficher_admin(objet_graphique);
        actualiser_tableau_de_bord(objet_graphique);
    }
}

void
on_av_but4_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    ecrire_entry(objet_graphique, "av_ent1", "");
    ecrire_entry(objet_graphique, "av_ent2", "");
    ecrire_entry(objet_graphique, "av_ent3", "");
    ecrire_spin(objet_graphique, "av_sb_capacite", 180);
    ecrire_spin(objet_graphique, "av_sb1", 0);
    ecrire_label(objet_graphique, "av_lab_dispo", "—");
    ecrire_spin(objet_graphique, "av_sb2", 1);
    ecrire_spin(objet_graphique, "av_sb3", 1);
    ecrire_spin(objet_graphique, "av_sb4", 2026);
    ecrire_spin(objet_graphique, "av_sb7", 1);
    ecrire_spin(objet_graphique, "av_sb8", 1);
    ecrire_spin(objet_graphique, "av_sb9", 2027);
    ecrire_spin(objet_graphique, "av_sb6", 0);
    ecrire_toggle(objet_graphique, "av_rb1", 1);
    ecrire_label(objet_graphique, "av_lab_message", "");
}

void
on_av_but5_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    char texte[40], t[120];
    int n;
    lire_entry(objet_graphique, "av_ent4", texte, sizeof(texte));
    n = avions_admin_liste(objet_graphique, texte, "", 0, "");
    if (n == 0 && strlen(texte) == 0) {
        message_erreur(objet_graphique, "av_lab_message", "Aucun avion enregistré.");
    } else if (n == 0) {
        sprintf(t, "L'avion « %s » n'existe pas dans la liste des avions.", texte);
        message_erreur(objet_graphique, "av_lab_message", t);
    } else {
        sprintf(t, "%d avion(s) trouvé(s).", n);
        message_ok(objet_graphique, "av_lab_message", t);
    }
}

void
on_av_but6_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    char modele[30], etat[20], t[80];
    int n;
    lire_entry(objet_graphique, "av_ent5", modele, sizeof(modele));
    lire_combo(objet_graphique, "av_cb2", etat, sizeof(etat));
    n = avions_admin_liste(objet_graphique, "", modele, lire_spin(objet_graphique, "av_sb10"), etat);
    sprintf(t, "%d avion(s) correspondent au filtre.", n);
    if (n == 0) message_erreur(objet_graphique, "av_lab_message", t);
    else message_ok(objet_graphique, "av_lab_message", t);
}

void
on_av_tv1_row_activated (GtkWidget *objet_graphique, GtkTreePath *path, GtkTreeViewColumn *column, gpointer user_data)
{
    ouvrir_modification_avion(objet_graphique);
}

void
on_avmod_btn_charger_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    char id[15], t[120];
    Avion a;
    lire_entry(objet_graphique, "avmod_entry_id", id, sizeof(id));
    if (!chercher_avion(FICHIER_AVIONS, id, &a)) {
        sprintf(t, "L'avion « %s » n'existe pas dans la liste des avions.", id);
        message_erreur(objet_graphique, "avmod_label_message", t);
        return;
    }
    ecrire_entry(objet_graphique, "avmod_entry_id", a.id);
    ecrire_entry(objet_graphique, "avmod_entry_immat", a.immat);
    {
        char mod[30];
        modele_affiche(mod, a.modele);
        ecrire_entry(objet_graphique, "avmod_entry_modele", mod);
    }
    ecrire_spin(objet_graphique, "avmod_spin_capacite", a.capacite);
    ecrire_spin(objet_graphique, "avmod_spin_reservees", a.places_reservees);
    ecrire_spin(objet_graphique, "avmod_spin_heures", a.heures_vol);
    choisir_combo(objet_graphique, "avmod_combo_etat", etat_affiche(a.etat));
    ecrire_spin(objet_graphique, "avmod_rev_j", a.revision.jour);
    ecrire_spin(objet_graphique, "avmod_rev_m", a.revision.mois);
    ecrire_spin(objet_graphique, "avmod_rev_a", a.revision.annee);
    ecrire_spin(objet_graphique, "avmod_ech_j", a.echeance.jour);
    ecrire_spin(objet_graphique, "avmod_ech_m", a.echeance.mois);
    ecrire_spin(objet_graphique, "avmod_ech_a", a.echeance.annee);
    message_ok(objet_graphique, "avmod_label_message", "Informations chargées : modifiez-les puis cliquez sur « Enregistrer les modifications ».");
}

void
on_avmod_btn_annuler_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    gtk_widget_destroy(gtk_widget_get_toplevel(objet_graphique));
}

void
on_avmod_btn_valider_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    char id[15], t[120];
    Avion a;
    GtkWidget *fen = gtk_widget_get_toplevel(objet_graphique);
    GtkWidget *admin = g_object_get_data(G_OBJECT(fen), "fenetre_admin");

    lire_entry(objet_graphique, "avmod_entry_id", id, sizeof(id));
    if (!chercher_avion(FICHIER_AVIONS, id, &a)) {
        sprintf(t, "L'avion « %s » n'existe pas dans la liste des avions.", id);
        message_erreur(objet_graphique, "avmod_label_message", t);
        return;
    }
    {
        char etat[30];
        int res;
        lire_entry(objet_graphique, "avmod_entry_immat", a.immat, sizeof(a.immat));
        lire_entry(objet_graphique, "avmod_entry_modele", a.modele, sizeof(a.modele));
        lire_combo(objet_graphique, "avmod_combo_etat", etat, sizeof(etat));
        strcpy(a.etat, etat_fichier(etat));
        a.capacite = lire_spin(objet_graphique, "avmod_spin_capacite");
        a.places_reservees = lire_spin(objet_graphique, "avmod_spin_reservees");
        a.heures_vol = lire_spin(objet_graphique, "avmod_spin_heures");
        a.revision.jour = lire_spin(objet_graphique, "avmod_rev_j");
        a.revision.mois = lire_spin(objet_graphique, "avmod_rev_m");
        a.revision.annee = lire_spin(objet_graphique, "avmod_rev_a");
        a.echeance.jour = lire_spin(objet_graphique, "avmod_ech_j");
        a.echeance.mois = lire_spin(objet_graphique, "avmod_ech_m");
        a.echeance.annee = lire_spin(objet_graphique, "avmod_ech_a");
        if (!controle_avion(a, t)) {
            message_erreur(objet_graphique, "avmod_label_message", t);
            return;
        }
        res = modifier_avion(FICHIER_AVIONS, a.id, a);
        if (res == -2) {
            sprintf(t, "L'immatriculation %s est déjà utilisée par un autre avion.", a.immat);
            message_erreur(objet_graphique, "avmod_label_message", t);
            return;
        }
        if (res != 1) {
            message_erreur(objet_graphique, "avmod_label_message", "Erreur lors de la modification.");
            return;
        }
    }
    if (admin != NULL && GTK_IS_WIDGET(admin)) {
        avions_afficher_admin(admin);
        sprintf(t, "Avion %s (%s) modifié.", a.id, a.immat);
        message_ok(admin, "av_lab_message", t);
    }
    gtk_widget_hide(fen);
}

void
on_av_tv1_cursor_changed (GtkWidget *objet_graphique, gpointer user_data)
{
    char id[10];
    Avion a;
    if (ligne_choisie(objet_graphique, 0, id, sizeof(id)) && chercher_avion(FICHIER_AVIONS, id, &a))
        avion_details_admin(objet_graphique, a);
}

static int avion_occupe(const char *immat, long debut, long fin)
{
    FILE *f = fopen(FICHIER_VOLS_APP, "r");
    VolPersonnel v;
    long d, e;
    int occupe = 0;
    if (f == NULL) return 0;
    while (!occupe && lire_vol_personnel(f, &v)) {
        if (strcasecmp(v.avion, immat) != 0 || strcmp(v.statut, "Annule") == 0) continue;
        d = minute_absolue(v.jour, v.mois, v.annee, v.hd, v.md);
        e = minute_absolue(v.jour, v.mois, v.annee, v.ha, v.ma);
        if (e <= d) e += 24 * 60;
        if (d < fin && debut < e) occupe = 1;
    }
    fclose(f);
    return occupe;
}

static void lire_instants(GtkWidget *w, Instant *debut, Instant *fin)
{
    guint a, m, j;
    gtk_calendar_get_date(GTK_CALENDAR(lookup_widget(w, "av_cal1")), &a, &m, &j);
    debut->jour = j; debut->mois = m + 1; debut->annee = a;
    debut->heure = lire_spin(w, "av_dsb5");
    debut->minute = lire_spin(w, "av_dsb6");
    gtk_calendar_get_date(GTK_CALENDAR(lookup_widget(w, "av_dcal2")), &a, &m, &j);
    fin->jour = j; fin->mois = m + 1; fin->annee = a;
    fin->heure = lire_spin(w, "av_dsb10");
    fin->minute = lire_spin(w, "av_dsb11");
}

static int chercher_avions_disponibles(GtkWidget *w)
{
    static const char *titres[] = {"ID", "Immatriculation", "Modèle", "Capacité", "Places libres", "Prochaine échéance"};
    GtkWidget *tv = lookup_widget(w, "av_dtv1");
    FILE *f;
    Avion a;
    Instant debut, fin;
    int passagers, n = 0;
    long d, e;
    char cap[8], libres[8], ech[12], mod[30], t[80];
    const char *l[6];

    preparer_tableau(tv, titres, 6);
    lire_instants(w, &debut, &fin);
    passagers = lire_spin(w, "av_dsb1");
    if (!creneaux_se_chevauchent(debut, fin, debut, fin)) {
        ecrire_label(w, "av_dlab_nb", "0 avion(s) disponible(s)");
        return -1;
    }
    d = minute_absolue(debut.jour, debut.mois, debut.annee, debut.heure, debut.minute);
    e = minute_absolue(fin.jour, fin.mois, fin.annee, fin.heure, fin.minute);
    avions_disponibles(FICHIER_AVIONS, FICHIER_AFFECTATIONS_AVIONS, FICHIER_AVIONS_DISPO, passagers, debut, fin);
    f = fopen(FICHIER_AVIONS_DISPO, "r");
    if (f != NULL) {
        while (lire_avion(f, &a)) {
            if (avion_occupe(a.immat, d, e)) continue;
            sprintf(cap, "%d", a.capacite);
            sprintf(libres, "%d", a.capacite - passagers);
            sprintf(ech, "%02d/%02d/%04d", a.echeance.jour, a.echeance.mois, a.echeance.annee);
            modele_affiche(mod, a.modele);
            l[0] = a.id; l[1] = a.immat; l[2] = mod; l[3] = cap; l[4] = libres; l[5] = ech;
            ajouter_ligne(tv, l, 6);
            n++;
        }
        fclose(f);
    }
    sprintf(t, "%d avion(s) disponible(s)", n);
    ecrire_label(w, "av_dlab_nb", t);
    return n;
}

void
on_av_dbut_chercher_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    char t[120];
    int n = chercher_avions_disponibles(objet_graphique);
    if (n < 0)
        message_erreur(objet_graphique, "av_dlab_message", "La fin du créneau doit être après le début.");
    else if (n == 0)
        message_erreur(objet_graphique, "av_dlab_message", "Aucun avion opérationnel n'est libre pour ce créneau et ce nombre de passagers.");
    else {
        sprintf(t, "%d avion(s) libre(s) pour ce créneau.", n);
        message_ok(objet_graphique, "av_dlab_message", t);
    }
}

void
on_av_dbut1_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    char immat[15], vol[20], t[160];
    Instant debut, fin;
    int res;
    if (!ligne_choisie(lookup_widget(objet_graphique, "av_dtv1"), 1, immat, sizeof(immat))) {
        message_erreur(objet_graphique, "av_dlab_message", "Cherchez les avions disponibles puis sélectionnez-en un dans la liste.");
        return;
    }
    lire_entry(objet_graphique, "av_dent1", vol, sizeof(vol));
    if (strchr(vol, ' ') != NULL) *strchr(vol, ' ') = '\0';
    lire_instants(objet_graphique, &debut, &fin);
    res = reserver_creneau_avion(FICHIER_AVIONS, FICHIER_AFFECTATIONS_AVIONS, immat, vol, debut, fin);
    if (res == 1) {
        sprintf(t, "Avion %s réservé du %02d/%02d/%04d %02d:%02d au %02d/%02d/%04d %02d:%02d%s%s.",
                immat, debut.jour, debut.mois, debut.annee, debut.heure, debut.minute,
                fin.jour, fin.mois, fin.annee, fin.heure, fin.minute,
                strlen(vol) > 0 ? " pour le vol " : "", vol);
        message_ok(objet_graphique, "av_dlab_message", t);
        chercher_avions_disponibles(objet_graphique);
    } else
        message_erreur(objet_graphique, "av_dlab_message", "Cet avion n'est plus disponible sur ce créneau.");
}

void
on_av_mbut1_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    char t[160];
    int passes, total, n;
    DateAvion d = date_du_jour();
    passes = verifier_maintenances(FICHIER_AVIONS, d, &total);
    n = avions_maintenance(objet_graphique);
    avions_admin_liste(objet_graphique, "", "", 0, "");
    sprintf(t, "Vérification du %02d/%02d/%04d : %d avion(s) passé(s) en maintenance aujourd'hui, %d avion(s) à surveiller.",
            d.jour, d.mois, d.annee, passes, n);
    if (n == 0) message_ok(objet_graphique, "av_mlab_message", t);
    else message_erreur(objet_graphique, "av_mlab_message", t);
}

void
on_av_places_changed (GtkWidget *objet_graphique, gpointer user_data)
{
    char t[80];
    int dispo = lire_spin(objet_graphique, "av_sb_capacite") - lire_spin(objet_graphique, "av_sb1");
    if (dispo < 0) sprintf(t, "<span foreground=\"#C62828\"><b>%d</b></span>", dispo);
    else sprintf(t, "<b>%d</b>", dispo);
    ecrire_markup(objet_graphique, "av_lab_dispo", t);
}

void
on_spinDateVArr_value_changed (GtkWidget *objet_graphique, gpointer user_data)
{
    vol_maj_coherence(objet_graphique);
}

void
on_buttonVPassToutAfficher_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    vol_tout_afficher_passager(objet_graphique);
}
