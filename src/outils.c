/* outils.c : fonctions communes utilisees par tous les callbacks */
#include <stdio.h>
#include <string.h>
#include <gtk/gtk.h>
#include "support.h"
#include "outils.h"

char utilisateur_connecte[30] = "";
char role_connecte[20] = "";

static GtkWidget *trouver(GtkWidget *w, const char *nom)
{
    GtkWidget *x = lookup_widget(w, nom);
    if (x == NULL)
        g_warning("widget introuvable : %s", nom);
    return x;
}

void lire_entry(GtkWidget *w, const char *nom, char *dest, int taille)
{
    GtkWidget *x = trouver(w, nom);
    dest[0] = '\0';
    if (x != NULL) {
        strncpy(dest, gtk_entry_get_text(GTK_ENTRY(x)), taille - 1);
        dest[taille - 1] = '\0';
    }
}

void ecrire_entry(GtkWidget *w, const char *nom, const char *texte)
{
    GtkWidget *x = trouver(w, nom);
    if (x != NULL) gtk_entry_set_text(GTK_ENTRY(x), texte);
}

void ecrire_label(GtkWidget *w, const char *nom, const char *texte)
{
    GtkWidget *x = trouver(w, nom);
    if (x != NULL) gtk_label_set_text(GTK_LABEL(x), texte);
}

void ecrire_markup(GtkWidget *w, const char *nom, const char *markup)
{
    GtkWidget *x = trouver(w, nom);
    if (x != NULL) gtk_label_set_markup(GTK_LABEL(x), markup);
}

int lire_spin(GtkWidget *w, const char *nom)
{
    GtkWidget *x = trouver(w, nom);
    return x ? gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(x)) : 0;
}

float lire_spin_f(GtkWidget *w, const char *nom)
{
    GtkWidget *x = trouver(w, nom);
    return x ? (float) gtk_spin_button_get_value(GTK_SPIN_BUTTON(x)) : 0;
}

void ecrire_spin(GtkWidget *w, const char *nom, double valeur)
{
    GtkWidget *x = trouver(w, nom);
    if (x != NULL) gtk_spin_button_set_value(GTK_SPIN_BUTTON(x), valeur);
}

int lire_toggle(GtkWidget *w, const char *nom)
{
    GtkWidget *x = trouver(w, nom);
    return x ? gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(x)) : 0;
}

void ecrire_toggle(GtkWidget *w, const char *nom, int actif)
{
    GtkWidget *x = trouver(w, nom);
    if (x != NULL) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(x), actif);
}

/* combo "texte" : glade-2 les cree avec gtk_combo_box_new_text() */
static void combo_texte(GtkWidget *x)
{
    if (gtk_combo_box_get_model(GTK_COMBO_BOX(x)) == NULL) {
        GtkListStore *s = gtk_list_store_new(1, G_TYPE_STRING);
        GtkCellRenderer *r = gtk_cell_renderer_text_new();
        gtk_combo_box_set_model(GTK_COMBO_BOX(x), GTK_TREE_MODEL(s));
        gtk_cell_layout_pack_start(GTK_CELL_LAYOUT(x), r, TRUE);
        gtk_cell_layout_set_attributes(GTK_CELL_LAYOUT(x), r, "text", 0, NULL);
        g_object_unref(s);
    }
}

void lire_combo(GtkWidget *w, const char *nom, char *dest, int taille)
{
    GtkWidget *x = trouver(w, nom);
    dest[0] = '\0';
    if (x == NULL) return;
    if (GTK_IS_COMBO_BOX_ENTRY(x)) {
        strncpy(dest, gtk_entry_get_text(GTK_ENTRY(GTK_BIN(x)->child)), taille - 1);
    } else if (gtk_combo_box_get_active(GTK_COMBO_BOX(x)) != -1) {
        gchar *t = gtk_combo_box_get_active_text(GTK_COMBO_BOX(x));
        if (t != NULL) { strncpy(dest, t, taille - 1); g_free(t); }
    }
    dest[taille - 1] = '\0';
}

void choisir_combo(GtkWidget *w, const char *nom, const char *texte)
{
    GtkWidget *x = trouver(w, nom);
    GtkTreeModel *m;
    GtkTreeIter it;
    int i = 0;
    if (x == NULL) return;
    if (GTK_IS_COMBO_BOX_ENTRY(x)) {
        gtk_entry_set_text(GTK_ENTRY(GTK_BIN(x)->child), texte);
        return;
    }
    m = gtk_combo_box_get_model(GTK_COMBO_BOX(x));
    if (m == NULL) return;
    if (gtk_tree_model_get_iter_first(m, &it)) {
        do {
            gchar *t;
            gtk_tree_model_get(m, &it, 0, &t, -1);
            /* "Tunis" choisit "Tunis (TUN)" */
            if (t && (strcmp(t, texte) == 0 ||
                      (strncmp(t, texte, strlen(texte)) == 0 && t[strlen(texte)] == ' '))) {
                gtk_combo_box_set_active(GTK_COMBO_BOX(x), i);
                g_free(t);
                return;
            }
            g_free(t);
            i++;
        } while (gtk_tree_model_iter_next(m, &it));
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(x), -1);
}

void vider_combo(GtkWidget *w, const char *nom)
{
    GtkWidget *x = trouver(w, nom);
    GtkTreeModel *m;
    if (x == NULL) return;
    combo_texte(x);
    m = gtk_combo_box_get_model(GTK_COMBO_BOX(x));
    gtk_list_store_clear(GTK_LIST_STORE(m));
}

void ajouter_combo(GtkWidget *w, const char *nom, const char *texte)
{
    GtkWidget *x = trouver(w, nom);
    if (x == NULL) return;
    combo_texte(x);
    gtk_combo_box_append_text(GTK_COMBO_BOX(x), texte);
}

void lire_textview(GtkWidget *w, const char *nom, char *dest, int taille)
{
    GtkWidget *x = trouver(w, nom);
    GtkTextIter d, f;
    GtkTextBuffer *b;
    gchar *t;
    dest[0] = '\0';
    if (x == NULL) return;
    b = gtk_text_view_get_buffer(GTK_TEXT_VIEW(x));
    gtk_text_buffer_get_bounds(b, &d, &f);
    t = gtk_text_buffer_get_text(b, &d, &f, FALSE);
    strncpy(dest, t, taille - 1);
    dest[taille - 1] = '\0';
    g_free(t);
}

void sensible(GtkWidget *w, const char *nom, int oui)
{
    GtkWidget *x = trouver(w, nom);
    if (x != NULL) gtk_widget_set_sensitive(x, oui);
}

/* ---------- tableaux ---------- */
void preparer_tableau(GtkWidget *tv, const char *titres[], int nb)
{
    GtkListStore *store;
    GType types[20];
    int i;
    if (tv == NULL) return;
    if (gtk_tree_view_get_column(GTK_TREE_VIEW(tv), 0) == NULL) {
        for (i = 0; i < nb; i++) {
            GtkCellRenderer *r = gtk_cell_renderer_text_new();
            GtkTreeViewColumn *c = gtk_tree_view_column_new_with_attributes(titres[i], r, "text", i, NULL);
            gtk_tree_view_column_set_resizable(c, TRUE);
            gtk_tree_view_append_column(GTK_TREE_VIEW(tv), c);
        }
    }
    for (i = 0; i < nb; i++) types[i] = G_TYPE_STRING;
    store = gtk_list_store_newv(nb, types);
    gtk_tree_view_set_model(GTK_TREE_VIEW(tv), GTK_TREE_MODEL(store));
    g_object_unref(store);
}

void ajouter_ligne(GtkWidget *tv, const char *valeurs[], int nb)
{
    GtkListStore *store;
    GtkTreeIter it;
    int i;
    if (tv == NULL) return;
    store = GTK_LIST_STORE(gtk_tree_view_get_model(GTK_TREE_VIEW(tv)));
    gtk_list_store_append(store, &it);
    for (i = 0; i < nb; i++)
        gtk_list_store_set(store, &it, i, valeurs[i], -1);
}

/* recopie la colonne "colonne" de la ligne selectionnee ; 0 si aucune ligne */
int ligne_choisie(GtkWidget *tv, int colonne, char *dest, int taille)
{
    GtkTreeSelection *sel;
    GtkTreeModel *m;
    GtkTreeIter it;
    gchar *t;
    dest[0] = '\0';
    if (tv == NULL) return 0;
    sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(tv));
    if (!gtk_tree_selection_get_selected(sel, &m, &it)) return 0;
    gtk_tree_model_get(m, &it, colonne, &t, -1);
    if (t == NULL) return 0;
    strncpy(dest, t, taille - 1);
    dest[taille - 1] = '\0';
    g_free(t);
    return 1;
}

void premier_mot(const char *texte, char *dest, int taille)
{
    int i = 0;
    while (texte[i] != '\0' && texte[i] != ' ' && i < taille - 1) {
        dest[i] = texte[i];
        i++;
    }
    dest[i] = '\0';
}

int compter_lignes(const char *fichier)
{
    FILE *f = fopen(fichier, "r");
    int n = 0, c, vide = 1;
    if (f == NULL) return 0;
    while ((c = fgetc(f)) != EOF) {
        if (c == '\n') { if (!vide) n++; vide = 1; }
        else if (c != ' ' && c != '\r') vide = 0;
    }
    if (!vide) n++;
    fclose(f);
    return n;
}

/* change d'onglet dans le menu de gauche de l'espace (0 = tableau de bord) */
void aller_onglet(GtkWidget *w, int page)
{
    GtkWidget *nb = lookup_widget(w, "window_admin_notebook");
    if (nb == NULL) nb = lookup_widget(w, "window_espace_passager_notebook");
    if (nb == NULL) nb = lookup_widget(w, "notebook_pers");
    if (nb != NULL) gtk_notebook_set_current_page(GTK_NOTEBOOK(nb), page);
}

void message_info(GtkWidget *parent, const char *texte)
{
    GtkWidget *d;
    if (g_getenv("CARTHAGE_TEST") != NULL) { g_print("[message] %s\n", texte); return; }
    d = gtk_message_dialog_new(GTK_WINDOW(gtk_widget_get_toplevel(parent)),
                                          GTK_DIALOG_MODAL, GTK_MESSAGE_INFO,
                                          GTK_BUTTONS_OK, "%s", texte);
    gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);
}
