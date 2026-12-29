/*
 * main.c : la premiere fenetre affichee est la fenetre de connexion.
 * (main.c genere par Glade puis modifie : on n'affiche que login_window)
 */
#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <gtk/gtk.h>
#include <locale.h>

#include "interface.h"
#include "support.h"

int
main (int argc, char *argv[])
{
  GtkWidget *login_window;

#ifdef ENABLE_NLS
  bindtextdomain (GETTEXT_PACKAGE, PACKAGE_LOCALE_DIR);
  bind_textdomain_codeset (GETTEXT_PACKAGE, "UTF-8");
  textdomain (GETTEXT_PACKAGE);
#endif

  gtk_set_locale ();
  gtk_init (&argc, &argv);
  setlocale (LC_NUMERIC, "C");   /* les fichiers utilisent le point decimal (2.50) */

  add_pixmap_directory (PACKAGE_DATA_DIR "/" PACKAGE "/pixmaps");

  login_window = create_login_window ();
  g_signal_connect (G_OBJECT (login_window), "destroy", G_CALLBACK (gtk_main_quit), NULL);
  gtk_widget_show (login_window);

  gtk_main ();
  return 0;
}
