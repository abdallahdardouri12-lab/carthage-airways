#include <gtk/gtk.h>

void
on_window_admin_deconnexion_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_buttonVFermer_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_entryVRecherche_activate (GtkWidget *objet_graphique, gpointer user_data);

void
on_buttonVRechercher_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_buttonVToutAfficher_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_checkVFiltreDepart_toggled (GtkWidget *objet_graphique, gpointer user_data);

void
on_checkVFiltreDestination_toggled (GtkWidget *objet_graphique, gpointer user_data);

void
on_checkVFiltreDate_toggled (GtkWidget *objet_graphique, gpointer user_data);

void
on_buttonVFiltrer_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_treeviewVVols_cursor_changed (GtkWidget *objet_graphique, gpointer user_data);

void
on_spinVPassagers_value_changed (GtkWidget *objet_graphique, gpointer user_data);

void
on_comboVVilles_changed (GtkWidget *objet_graphique, gpointer user_data);

void
on_spinHoraireV_value_changed (GtkWidget *objet_graphique, gpointer user_data);

void
on_spinDateV_value_changed (GtkWidget *objet_graphique, gpointer user_data);

void
on_spinDateVArr_value_changed (GtkWidget *objet_graphique, gpointer user_data);

void
on_buttonVAjouter_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_buttonVModifier_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_buttonVSupprimer_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_buttonVAnnulerVol_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_comboVAvion_changed (GtkWidget *objet_graphique, gpointer user_data);

void
on_buttonVAffecter_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_WWboutonRechercher_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_WWboutonTrier_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_WWtreeviewPassagers_row_activated (GtkWidget *objet_graphique, GtkTreePath *path, GtkTreeViewColumn *column, gpointer user_data);

void
on_WWboutonAjouter_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_WWboutonModifier_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_WWboutonSupprimer_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_WWboutonQuitter_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_button_deconnexion_admin_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_button_chercher_id_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_button_charger_vol_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_button_calculer_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_button_rechercher_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_button_afficher_tout_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_treeview_reservations_row_activated (GtkWidget *objet_graphique, GtkTreePath *path, GtkTreeViewColumn *column, gpointer user_data);

void
on_button_ajouter_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_button_modifier_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_button_supprimer_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_button_vider_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_btn_ajouter_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_btn_rechercher_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_btn_retour_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_btn_modifier_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_btn_supprimer_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_padm_btn_licences_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_padm_mi_stats_activate (GtkWidget *objet_graphique, gpointer user_data);

void
on_padm_mi_apropos_activate (GtkWidget *objet_graphique, gpointer user_data);

void
on_padm_tb_disponibles_toggled (GtkWidget *objet_graphique, gpointer user_data);

void
on_av_places_changed (GtkWidget *objet_graphique, gpointer user_data);

void
on_av_but1_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_av_but5_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_av_but6_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_av_tv1_row_activated (GtkWidget *objet_graphique, GtkTreePath *path, GtkTreeViewColumn *column, gpointer user_data);

void
on_av_tv1_cursor_changed (GtkWidget *objet_graphique, gpointer user_data);

void
on_av_but2_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_av_but3_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_av_but4_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_av_dbut_chercher_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_av_dbut1_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_av_mbut1_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_window_espace_passager_deconnexion_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_checkVPassDepart_toggled (GtkWidget *objet_graphique, gpointer user_data);

void
on_checkVPassDestination_toggled (GtkWidget *objet_graphique, gpointer user_data);

void
on_checkVPassDate_toggled (GtkWidget *objet_graphique, gpointer user_data);

void
on_buttonVPassRechercher_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_buttonVPassToutAfficher_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_treeviewVPassVols_cursor_changed (GtkWidget *objet_graphique, gpointer user_data);

void
on_button_deconnexion_passager_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_combobox_vols_changed (GtkWidget *objet_graphique, gpointer user_data);

void
on_button_p_calculer_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_button_confirmer_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_treeview_mes_reservations_row_activated (GtkWidget *objet_graphique, GtkTreePath *path, GtkTreeViewColumn *column, gpointer user_data);

void
on_treeview_mes_reservations_cursor_changed (GtkWidget *objet_graphique, gpointer user_data);

void
on_button_p_modifier_siege_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_button_p_annuler_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_WWboutonMettreAJour_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_WWboutonRetour_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_btn_login_quitter_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_btn_login_connexion_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_avmod_btn_charger_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_avmod_btn_annuler_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_avmod_btn_valider_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_pform_calendar_embauche_day_selected (GtkWidget *objet_graphique, gpointer user_data);

void
on_btn_form_annuler_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_btn_form_enregistrer_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_btn_pers_deconnexion_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_btn_pers_quitter_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_btn_pers_rechercher_vol_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_btn_pers_affectation_vol_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_pers_mi_apropos_activate (GtkWidget *objet_graphique, gpointer user_data);

void
on_btn_pers_confirmer_profil_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_toggle_pers_edition_toggled (GtkWidget *objet_graphique, gpointer user_data);

void
on_btn_pers_modifier_infos_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_btn_pers_confirmer_planning_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_calendar_pers_planning_day_selected (GtkWidget *objet_graphique, gpointer user_data);

void
on_btn_pers_demande_affectation_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_btn_pers_demande_modification_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_btn_pers_confirmer_vol_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_btn_pers_tous_vols_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_avc_btn_rechercher_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_avc_btn_tout_afficher_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_avc_treeview_avions_row_activated (GtkWidget *objet_graphique, GtkTreePath *path, GtkTreeViewColumn *column, gpointer user_data);

void
on_avc_treeview_avions_cursor_changed (GtkWidget *objet_graphique, gpointer user_data);

void
on_pmod_btn_charger_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_pmod_btn_annuler_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_pmod_btn_valider_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_psup_btn_chercher_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_psup_btn_annuler_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_psup_btn_supprimer_clicked (GtkWidget *objet_graphique, gpointer user_data);

gboolean
on_windowAnnulationVol_delete_event (GtkWidget *objet_graphique, GdkEvent *event, gpointer user_data);

void
on_buttonVConfirmerAnnulation_clicked (GtkWidget *objet_graphique, gpointer user_data);

void
on_buttonVRetourAnnulation_clicked (GtkWidget *objet_graphique, gpointer user_data);
