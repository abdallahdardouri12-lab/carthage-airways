#include <gtk/gtk.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include "support.h"
#include "passager.h"
#include "passager_ui.h"

#define FICHIER "passager.txt"

static char cin_selection[20] = "";
static char cin_espace[20] = "";

static void message(GtkWidget *w, char *nom, char *texte)
{
    GtkWidget *l = lookup_widget(w, nom);
    if (l) gtk_label_set_text(GTK_LABEL(l), texte);
}

static void maj_compteur(GtkWidget *w)
{
    GtkTreeModel *m = gtk_tree_view_get_model(GTK_TREE_VIEW(lookup_widget(w, "WWtreeviewPassagers")));
    char txt[40];
    sprintf(txt, "%d passager(s)", m ? gtk_tree_model_iter_n_children(m, NULL) : 0);
    message(w, "WWlabelNbPassagers", txt);
}

static void rafraichir(GtkWidget *w, char *fichier)
{
    afficher_passagers(lookup_widget(w, "WWtreeviewPassagers"), fichier);
    maj_compteur(w);
}

static void choisir_combo(GtkWidget *combo, char *valeur)
{
    int i;
    gchar *t;
    for (i = 0; i < 100; i++)
    {
        gtk_combo_box_set_active(GTK_COMBO_BOX(combo), i);
        t = gtk_combo_box_get_active_text(GTK_COMBO_BOX(combo));
        if (t == NULL) { gtk_combo_box_set_active(GTK_COMBO_BOX(combo), -1); return; }
        if (strcmp(t, valeur) == 0) { g_free(t); return; }
        g_free(t);
    }
}

static int lire_formulaire(GtkWidget *w, passager *p)
{
    gchar *ville;

    g_strlcpy(p->cin, gtk_entry_get_text(GTK_ENTRY(lookup_widget(w, "WWtextCIN"))), sizeof(p->cin));
    g_strlcpy(p->nom, gtk_entry_get_text(GTK_ENTRY(lookup_widget(w, "WWtextNom"))), sizeof(p->nom));
    g_strlcpy(p->prenom, gtk_entry_get_text(GTK_ENTRY(lookup_widget(w, "WWtextPrenom"))), sizeof(p->prenom));
    g_strlcpy(p->email, gtk_entry_get_text(GTK_ENTRY(lookup_widget(w, "WWtextEmail"))), sizeof(p->email));
    g_strlcpy(p->telephone, gtk_entry_get_text(GTK_ENTRY(lookup_widget(w, "WWtextTelephone"))), sizeof(p->telephone));
    p->date_naissance.jour = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(lookup_widget(w, "WWspinJourNaissance")));
    p->date_naissance.mois = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(lookup_widget(w, "WWspinMoisNaissance")));
    p->date_naissance.annee = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(lookup_widget(w, "WWspinAnneeNaissance")));
    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "WWradioMasculin"))))
        strcpy(p->sexe, "Masculin");
    else
        strcpy(p->sexe, "Feminin");
    ville = gtk_combo_box_get_active_text(GTK_COMBO_BOX(lookup_widget(w, "WWcomboVille")));
    g_strlcpy(p->ville, ville ? ville : "Tunis", sizeof(p->ville));
    g_free(ville);
    p->pmr = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "WWcheckPMR"))) ? 1 : 0;
    p->newsletter = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "WWcheckNewsletter"))) ? 1 : 0;
    p->points = 0;

    if (strlen(p->nom) == 0 || strlen(p->prenom) == 0) { message(w, "WWlabelMessage", "Nom et prenom obligatoires"); return 0; }
    if (strchr(p->nom, ' ') || strchr(p->prenom, ' ') || strchr(p->email, ' ') || strchr(p->ville, ' '))
        { message(w, "WWlabelMessage", "Pas d'espaces (utilisez _)"); return 0; }
    if (!valider_cin(p->cin))             { message(w, "WWlabelMessage", "CIN invalide (8 chiffres)"); return 0; }
    if (!valider_telephone(p->telephone)) { message(w, "WWlabelMessage", "Telephone invalide (8 chiffres)"); return 0; }
    if (!valider_email(p->email))         { message(w, "WWlabelMessage", "Email invalide"); return 0; }
    if (!valider_date(p->date_naissance)) { message(w, "WWlabelMessage", "Date invalide"); return 0; }
    return 1;
}

void passager_ui_ajouter(GtkWidget *w)
{
    passager p;
    int r;
    if (!lire_formulaire(w, &p)) return;
    r = ajouter(FICHIER, p);
    if (r == 1)        { message(w, "WWlabelMessage", "Passager ajoute avec succes"); rafraichir(w, FICHIER); }
    else if (r == -1)    message(w, "WWlabelMessage", "Ce CIN existe deja");
    else                 message(w, "WWlabelMessage", "Erreur fichier");
}

void passager_ui_modifier(GtkWidget *w)
{
    passager p, ancien;
    if (strlen(cin_selection) == 0) { message(w, "WWlabelMessage", "Selectionnez un passager (double-clic)"); return; }
    if (!lire_formulaire(w, &p)) return;
    ancien = chercher(FICHIER, cin_selection);
    p.points = ancien.points;
    if (modifier(FICHIER, cin_selection, p) == 1)
    {
        message(w, "WWlabelMessage", "Passager modifie");
        g_strlcpy(cin_selection, p.cin, sizeof(cin_selection));
    }
    else
        message(w, "WWlabelMessage", "Modification impossible");
    rafraichir(w, FICHIER);
}

void passager_ui_supprimer(GtkWidget *w)
{
    if (strlen(cin_selection) == 0) { message(w, "WWlabelMessage", "Selectionnez un passager (double-clic)"); return; }
    if (supprimer(FICHIER, cin_selection) == 1)
        message(w, "WWlabelMessage", "Passager supprime");
    else
        message(w, "WWlabelMessage", "Suppression impossible");
    cin_selection[0] = '\0';
    rafraichir(w, FICHIER);
}

static void filtrer_niveau(char *src, char *dst, char *niveau)
{
    FILE *f = fopen(src, "r");
    FILE *g = fopen(dst, "w");
    passager p;
    char nv[20];

    if (f != NULL && g != NULL)
    {
        while (fscanf(f, "%19s %29s %29s %d %d %d %9s %29s %49s %14s %d %d %d",
                      p.cin, p.nom, p.prenom, &p.date_naissance.jour, &p.date_naissance.mois,
                      &p.date_naissance.annee, p.sexe, p.ville, p.email, p.telephone,
                      &p.pmr, &p.newsletter, &p.points) == 13)
        {
            niveau_fidelite(p.points, nv);
            if (strcasecmp(nv, niveau) == 0)
                fprintf(g, "%s %s %s %d %d %d %s %s %s %s %d %d %d\n",
                        p.cin, p.nom, p.prenom, p.date_naissance.jour, p.date_naissance.mois,
                        p.date_naissance.annee, p.sexe, p.ville, p.email, p.telephone,
                        p.pmr, p.newsletter, p.points);
        }
    }
    if (f) fclose(f);
    if (g) fclose(g);
}

void passager_ui_rechercher(GtkWidget *w)
{
    char valeur[60];
    char *source = FICHIER;
    gchar *niv;

    g_strlcpy(valeur, gtk_entry_get_text(GTK_ENTRY(lookup_widget(w, "WWtextRecherche"))), sizeof(valeur));
    niv = gtk_combo_box_get_active_text(GTK_COMBO_BOX(lookup_widget(w, "WWcomboNiveau")));

    if (strlen(valeur) > 0)
    {
        if (rechercher(FICHIER, valeur, "resultat.txt") < 0)
        {
            message(w, "WWlabelMessage", "Fichier introuvable");
            g_free(niv);
            return;
        }
        source = "resultat.txt";
    }
    if (niv && (strcasecmp(niv, "Standard") == 0 || strcasecmp(niv, "Silver") == 0 ||
                strcasecmp(niv, "Gold") == 0 || strcasecmp(niv, "Platinum") == 0))
    {
        filtrer_niveau(source, "filtre.txt", niv);
        source = "filtre.txt";
    }
    g_free(niv);
    rafraichir(w, source);
    message(w, "WWlabelMessage", "Recherche terminee");
}

void passager_ui_trier(GtkWidget *w)
{
    int ordre = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "WWradioTriCroissant"))) ? 1 : 0;
    trier(FICHIER, ordre);
    rafraichir(w, FICHIER);
    message(w, "WWlabelMessage", "Liste triee par nom");
}

void passager_ui_ligne(GtkTreeView *tv, GtkTreePath *path)
{
    GtkWidget *w = GTK_WIDGET(tv);
    GtkTreeModel *model = gtk_tree_view_get_model(tv);
    GtkTreeIter iter;
    gchar *cin, *nom, *prenom, *date, *sexe, *ville, *email, *tel, *pmr, *news;
    int j = 1, m = 1, a = 2000;

    if (!gtk_tree_model_get_iter(model, &iter, path)) return;
    gtk_tree_model_get(model, &iter, 0, &cin, 1, &nom, 2, &prenom, 3, &date, 4, &sexe,
                       5, &ville, 6, &email, 7, &tel, 8, &pmr, 9, &news, -1);

    g_strlcpy(cin_selection, cin, sizeof(cin_selection));
    gtk_entry_set_text(GTK_ENTRY(lookup_widget(w, "WWtextCIN")), cin);
    gtk_entry_set_text(GTK_ENTRY(lookup_widget(w, "WWtextNom")), nom);
    gtk_entry_set_text(GTK_ENTRY(lookup_widget(w, "WWtextPrenom")), prenom);
    gtk_entry_set_text(GTK_ENTRY(lookup_widget(w, "WWtextEmail")), email);
    gtk_entry_set_text(GTK_ENTRY(lookup_widget(w, "WWtextTelephone")), tel);
    sscanf(date, "%d/%d/%d", &j, &m, &a);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(w, "WWspinJourNaissance")), j);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(w, "WWspinMoisNaissance")), m);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(w, "WWspinAnneeNaissance")), a);
    if (strcmp(sexe, "Masculin") == 0)
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "WWradioMasculin")), TRUE);
    else
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "WWradioFeminin")), TRUE);
    choisir_combo(lookup_widget(w, "WWcomboVille"), ville);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "WWcheckPMR")), strcmp(pmr, "Oui") == 0);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "WWcheckNewsletter")), strcmp(news, "Oui") == 0);

    g_free(cin); g_free(nom); g_free(prenom); g_free(date); g_free(sexe);
    g_free(ville); g_free(email); g_free(tel); g_free(pmr); g_free(news);
}

void passager_ui_quitter(GtkWidget *w)
{
    gtk_widget_destroy(lookup_widget(w, "WWwindowAdminPassagers"));
}

/* ---------- Espace passager ---------- */

void passager_ui_espace(GtkWidget *fen, char *cin)
{
    passager p;
    char niveau[20], txt[60];
    double frac;
    GtkWidget *pb;

    g_strlcpy(cin_espace, cin, sizeof(cin_espace));
    p = chercher(FICHIER, cin_espace);
    if (strlen(p.cin) == 0) { message(fen, "WWlabelMessageEsp", "Passager introuvable"); return; }

    gtk_entry_set_text(GTK_ENTRY(lookup_widget(fen, "WWtextCINEsp")), p.cin);
    gtk_entry_set_text(GTK_ENTRY(lookup_widget(fen, "WWtextNomEsp")), p.nom);
    gtk_entry_set_text(GTK_ENTRY(lookup_widget(fen, "WWtextPrenomEsp")), p.prenom);
    gtk_entry_set_text(GTK_ENTRY(lookup_widget(fen, "WWtextEmailEsp")), p.email);
    gtk_entry_set_text(GTK_ENTRY(lookup_widget(fen, "WWtextTelephoneEsp")), p.telephone);
    choisir_combo(lookup_widget(fen, "WWcomboVilleEsp"), p.ville);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(fen, "WWcheckPMREsp")), p.pmr);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(fen, "WWcheckNewsletterEsp")), p.newsletter);

    niveau_fidelite(p.points, niveau);
    sprintf(txt, "%d", p.points);
    message(fen, "WWlabelPointsValeurEsp", txt);
    message(fen, "WWlabelNiveauValeurEsp", niveau);
    sprintf(txt, "Remise %d%%", remise_fidelite(p.points));
    message(fen, "WWlabelAvantageValeurEsp", txt);

    frac = p.points / 1000.0;
    if (frac > 1.0) frac = 1.0;
    pb = lookup_widget(fen, "WWprogressFidelite");
    if (pb) gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(pb), frac);
    sprintf(txt, "%d / 1000 points", p.points);
    message(fen, "WWlabelProgression", txt);
}

void passager_ui_maj_espace(GtkWidget *w)
{
    passager p = chercher(FICHIER, cin_espace);
    gchar *ville;

    if (strlen(p.cin) == 0) { message(w, "WWlabelMessageEsp", "Passager introuvable"); return; }
    g_strlcpy(p.nom, gtk_entry_get_text(GTK_ENTRY(lookup_widget(w, "WWtextNomEsp"))), sizeof(p.nom));
    g_strlcpy(p.prenom, gtk_entry_get_text(GTK_ENTRY(lookup_widget(w, "WWtextPrenomEsp"))), sizeof(p.prenom));
    g_strlcpy(p.email, gtk_entry_get_text(GTK_ENTRY(lookup_widget(w, "WWtextEmailEsp"))), sizeof(p.email));
    g_strlcpy(p.telephone, gtk_entry_get_text(GTK_ENTRY(lookup_widget(w, "WWtextTelephoneEsp"))), sizeof(p.telephone));
    ville = gtk_combo_box_get_active_text(GTK_COMBO_BOX(lookup_widget(w, "WWcomboVilleEsp")));
    if (ville) { g_strlcpy(p.ville, ville, sizeof(p.ville)); g_free(ville); }
    p.pmr = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "WWcheckPMREsp"))) ? 1 : 0;
    p.newsletter = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "WWcheckNewsletterEsp"))) ? 1 : 0;

    if (strlen(p.nom) == 0 || strlen(p.prenom) == 0 || strchr(p.nom, ' ') || strchr(p.prenom, ' ') || strchr(p.email, ' '))
        { message(w, "WWlabelMessageEsp", "Nom, prenom, email: sans espaces"); return; }
    if (!valider_email(p.email))         { message(w, "WWlabelMessageEsp", "Email invalide"); return; }
    if (!valider_telephone(p.telephone)) { message(w, "WWlabelMessageEsp", "Telephone invalide"); return; }

    if (modifier(FICHIER, cin_espace, p) == 1)
        message(w, "WWlabelMessageEsp", "Informations mises a jour");
    else
        message(w, "WWlabelMessageEsp", "Mise a jour impossible");
}

void passager_ui_retour(GtkWidget *w)
{
    gtk_widget_destroy(lookup_widget(w, "WWwindowEspacePassager"));
}
