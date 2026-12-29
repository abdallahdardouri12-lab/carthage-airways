/* callbacks.c : Carthage Airways
 *  - interface de connexion generale (login / deconnexion)
 *  - module 4 : gestion du personnel navigant (Abdallah Dardouri)
 *  Les autres handlers sont laisses vides (generes par Glade) : chaque membre
 *  de l'equipe complete ceux de son module.
 */
#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <gtk/gtk.h>

#include "callbacks.h"
#include "interface.h"
#include "support.h"
#include "outils.h"
#include "utilisateur.h"
#include "personnel.h"

/* vol lu dans vols.txt (fichier du module "Gestion des vols") pour les affectations :
   numero depart destination jj/mm/aaaa hh:mm hh:mm duree passagers avion statut */
typedef struct {
    char numero[10], depart[30], destination[30], avion[15], statut[15];
    int jour, mois, annee, hd, md, ha, ma, duree, passagers;
} VolPersonnel;

static int lire_vol_personnel(FILE *f, VolPersonnel *v)
{
    return fscanf(f, "%9s %29s %29s %d/%d/%d %d:%d %d:%d %d %d %14s %14s",
                  v->numero, v->depart, v->destination, &v->jour, &v->mois, &v->annee,
                  &v->hd, &v->md, &v->ha, &v->ma, &v->duree, &v->passagers, v->avion, v->statut) == 14;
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


/* ================= CONNEXION ================= */





/* ferme l'espace et revient a la fenetre de connexion */
static void deconnexion(GtkWidget *objet_graphique)
{
    GtkWidget *fenetre = gtk_widget_get_toplevel(objet_graphique);
    GtkWidget *login_window = create_login_window();

    strcpy(utilisateur_connecte, "");
    strcpy(role_connecte, "");
    g_signal_connect(G_OBJECT(login_window), "destroy", G_CALLBACK(gtk_main_quit), NULL);
    gtk_widget_show(login_window);
    /* on enleve le "quitter" avant de detruire, sinon tout le programme s'arrete */
    g_signal_handlers_disconnect_by_func(G_OBJECT(fenetre), G_CALLBACK(gtk_main_quit), NULL);
    gtk_widget_destroy(fenetre);
}













/* ================= TABLEAU DE BORD (espace administrateur) ================= */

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

/* ================= REMPLISSAGE DES ESPACES A L'OUVERTURE ================= */

void remplir_espace_admin(GtkWidget *fenetre)
{
    char texte[80];
    sprintf(texte, "Administrateur connecté : %s", utilisateur_connecte);
    ecrire_label(fenetre, "window_admin_connecte", texte);
    actualiser_tableau_de_bord(fenetre);
    personnel_afficher_admin(fenetre);
}

void remplir_espace_passager(GtkWidget *fenetre)
{
    char texte[80];
    sprintf(texte, "Passager connecté : %s", utilisateur_connecte);
    ecrire_label(fenetre, "window_espace_passager_connecte", texte);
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

/* lecture d'une ligne du fichier personnel (meme format que personnel.c) */
static int lire_pers(FILE *f, Personnel *p)
{
    return fscanf(f, " %19[^;];%29[^;];%29[^;];%29[^;];%8[^;];%d;%d;%d;%19[^;];%39[^;];%39[^;];%d;%d;%d;%8[^;];%49[^;];%d;%f",
        p->id, p->login, p->nom, p->prenom, p->cin,
        &p->date_naissance.pers_jour, &p->date_naissance.pers_mois, &p->date_naissance.pers_annee,
        p->fonction, p->grade, p->base,
        &p->date_embauche.pers_jour, &p->date_embauche.pers_mois, &p->date_embauche.pers_annee,
        p->telephone, p->mail, &p->check_disponible, &p->heures_vol) == 18;
}

/* affiche le fichier dans le tableau ; texte = filtre sur id/nom/prenom/login ("" = tous) */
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

/* ---------------- administrateur : liste et filtres ---------------- */





















/* ---------------- formulaire d'ajout (TAF 2) ---------------- */







/* ---------------- fenetre modifier ---------------- */







/* ---------------- fenetre supprimer ---------------- */







/* ================= ESPACE PERSONNEL NAVIGANT ================= */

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

static void afficher_vols_dispo(GtkWidget *w, const char *depart, const char *arrivee, const char *numero)
{
    static const char *titres[] = {"Vol", "Départ", "Destination", "Date", "Heure", "Durée (min)"};
    GtkWidget *tv = lookup_widget(w, "treeview_pers_vols");
    FILE *f = fopen(FICHIER_VOLS_APP, "r");
    VolPersonnel v;
    char date[12], heure[6], duree[8];
    const char *l[6];

    preparer_tableau(tv, titres, 6);
    if (f == NULL) return;
    while (lire_vol_personnel(f, &v)) {
        if (strcmp(v.statut, "Annule") == 0) continue;
        if (strlen(depart) > 0 && strstr(v.depart, depart) == NULL) continue;
        if (strlen(arrivee) > 0 && strstr(v.destination, arrivee) == NULL) continue;
        if (strlen(numero) > 0 && strcmp(v.numero, numero) != 0) continue;
        sprintf(date, "%02d/%02d/%04d", v.jour, v.mois, v.annee);
        sprintf(heure, "%02d:%02d", v.hd, v.md);
        sprintf(duree, "%d", v.duree);
        l[0] = v.numero; l[1] = v.depart; l[2] = v.destination; l[3] = date; l[4] = heure; l[5] = duree;
        ajouter_ligne(tv, l, 6);
    }
    fclose(f);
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
    afficher_vols_dispo(w, "", "", "");
}











/* demande d'affectation : le membre choisit un vol de la liste (statut "non confirme") */
static void demander_affectation(GtkWidget *w)
{
    Personnel p;
    VolPersonnel v;
    char numero[20], t[120];
    AffectationPersonnel a;

    if (!membre_connecte(&p)) return;
    if (!ligne_choisie(lookup_widget(w, "treeview_pers_vols"), 0, numero, sizeof(numero))) {
        message_info(w, "Ouvrez l'onglet Vol, sélectionnez un vol puis cliquez sur la demande d'affectation.");
        return;
    }
    if (!chercher_vol_personnel(numero, &v)) return;
    strcpy(a.id_personnel, p.id);
    strcpy(a.numero_vol, v.numero);
    a.date_vol.pers_jour = v.jour; a.date_vol.pers_mois = v.mois; a.date_vol.pers_annee = v.annee;
    a.duree = v.duree / 60.0f;
    a.statut = 0;
    if (ajouter_affectation_personnel(FICHIER_AFFECTATIONS, a))
        sprintf(t, "Demande d'affectation au vol %s envoyée.", v.numero);
    else
        sprintf(t, "Vous êtes déjà affecté au vol %s.", v.numero);
    message_info(w, t);
    afficher_planning(w, p);
}












void
on_window_admin_deconnexion_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    deconnexion(objet_graphique);
}

void
on_buttonVFermer_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_entryVRecherche_activate (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_buttonVRechercher_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_buttonVToutAfficher_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_checkVFiltreDepart_toggled (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_checkVFiltreDestination_toggled (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_checkVFiltreDate_toggled (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_buttonVFiltrer_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_treeviewVVols_cursor_changed (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_spinVPassagers_value_changed (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_comboVVilles_changed (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_spinHoraireV_value_changed (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_spinDateV_value_changed (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_buttonVAjouter_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_buttonVModifier_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_buttonVSupprimer_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_buttonVAnnulerVol_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_comboVAvion_changed (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_buttonVAffecter_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_WWboutonRechercher_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_WWboutonTrier_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_WWtreeviewPassagers_row_activated (GtkWidget *objet_graphique, GtkTreePath *path, GtkTreeViewColumn *column, gpointer user_data)
{

}

void
on_WWboutonAjouter_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_WWboutonModifier_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_WWboutonSupprimer_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_WWboutonQuitter_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_button_deconnexion_admin_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_button_chercher_id_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_button_charger_vol_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_button_calculer_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_button_rechercher_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_button_afficher_tout_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_treeview_reservations_row_activated (GtkWidget *objet_graphique, GtkTreePath *path, GtkTreeViewColumn *column, gpointer user_data)
{

}

void
on_button_ajouter_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_button_modifier_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_button_supprimer_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_button_vider_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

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

}

void
on_checkVPassDestination_toggled (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_checkVPassDate_toggled (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_buttonVPassRechercher_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_treeviewVPassVols_cursor_changed (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_button_deconnexion_passager_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_combobox_vols_changed (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_button_p_calculer_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_button_confirmer_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_treeview_mes_reservations_row_activated (GtkWidget *objet_graphique, GtkTreePath *path, GtkTreeViewColumn *column, gpointer user_data)
{

}

void
on_treeview_mes_reservations_cursor_changed (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_button_p_modifier_siege_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_button_p_annuler_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_WWboutonMettreAJour_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_WWboutonRetour_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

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
    /* la fenetre de connexion est fermee sans arreter le programme */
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
        ecrire_label(objet_graphique, "label_from_message", "Membre ajouté avec succès");
        if (admin != NULL && GTK_IS_WIDGET(admin)) {
            personnel_afficher_admin(admin);
            actualiser_tableau_de_bord(admin);
        }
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
    char numero[20], dep[30], arr[30];
    Personnel p;
    lire_entry(objet_graphique, "entry_pers_numero_vol", numero, sizeof(numero));
    lire_entry(objet_graphique, "entry_pers_aeroport_depart", dep, sizeof(dep));
    lire_entry(objet_graphique, "entry_pers_aeroport_arrivee", arr, sizeof(arr));
    if (lire_toggle(objet_graphique, "radio_pers_ma_base") && membre_connecte(&p))
        premier_mot(p.base, dep, sizeof(dep));       /* "Tunis-Carthage (TUN)" -> "Tunis-Carthage" */
    if (strchr(dep, '-') != NULL) *strchr(dep, '-') = '\0';   /* -> "Tunis" */
    afficher_vols_dispo(objet_graphique, dep, arr, numero);
}

void
on_btn_pers_affectation_vol_clicked (GtkWidget *objet_graphique, gpointer user_data)
{
    demander_affectation(objet_graphique);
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
    demander_affectation(objet_graphique);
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
    demander_affectation(objet_graphique);
}

void
on_avc_btn_rechercher_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_avc_btn_tout_afficher_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}

void
on_avc_treeview_avions_row_activated (GtkWidget *objet_graphique, GtkTreePath *path, GtkTreeViewColumn *column, gpointer user_data)
{

}

void
on_avc_treeview_avions_cursor_changed (GtkWidget *objet_graphique, gpointer user_data)
{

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
        ecrire_label(objet_graphique, "pmod_label_message", "Modifications enregistrées.");
        if (admin != NULL && GTK_IS_WIDGET(admin)) personnel_afficher_admin(admin);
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
        ecrire_label(objet_graphique, "psup_label_message", "Membre supprimé.");
        if (admin != NULL && GTK_IS_WIDGET(admin)) {
            personnel_afficher_admin(admin);
            actualiser_tableau_de_bord(admin);
        }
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

}

void
on_buttonVRetourAnnulation_clicked (GtkWidget *objet_graphique, gpointer user_data)
{

}
