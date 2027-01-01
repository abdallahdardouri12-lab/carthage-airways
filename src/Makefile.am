## Process this file with automake to produce Makefile.in

INCLUDES = \
	-DPACKAGE_DATA_DIR=\""$(datadir)"\" \
	-DPACKAGE_LOCALE_DIR=\""$(prefix)/$(DATADIRNAME)/locale"\" \
	@PACKAGE_CFLAGS@

bin_PROGRAMS = carthage

carthage_SOURCES = \
	main.c \
	support.c support.h \
	interface.c interface.h \
	callbacks.c callbacks.h \
	outils.c outils.h personnel.c personnel.h utilisateur.c utilisateur.h avion.c avion.h reservation.c reservation.h vol.c vol.h vol_interface.c vol_interface.h passager.c passager.h passager_ui.c passager_ui.h

carthage_LDADD = @PACKAGE_LIBS@ $(INTLLIBS)

