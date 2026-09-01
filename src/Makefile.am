bin_PROGRAMS=xsane
xsane_SOURCES=gimpruler.c xsane-back-gtk.c xsane.c xsane-email-project.c xsane-front-gtk.c  xsane-icons.c xsane-preferences.c  xsane-rc-io.c  xsane-scan.c   xsane-viewer.c xsane-batch-scan.c  xsane-device-preferences.c  xsane-fax-project.c    xsane-gamma.c      xsane-multipage-project.c  xsane-preview.c      xsane-save.c   xsane-setup.c

xsane_CFLAGS=$(GTK3_CFLAGS) $(SANE_CFLAGS)  $(JPEG_CFLAGS) $(PNG_CFLAGS) $(LCMS2_CFLAGS) $(TIFF_CFLAGS) $(GIMP_CFLAGS)
xsane_LDADD=$(GTK3_LIBS) $(SANE_LIBS) ../lib/liblib.a $(JPEG_LIBS) $(PNG_LIBS) $(LCMS2_LIBS) $(TIFF_LIBS)  $(GIMP_LIBS)

# Install XSane runtime resources
#
# Use the configured installation prefix rather than a source-tree
# runtime directory.  For --prefix=/usr/local this gives:
#
#   /usr/local/bin/xsane
#   /usr/local/share/sane/xsane/
#   /usr/local/share/locale/
#   /usr/local/share/doc/xsane/
#
AM_CPPFLAGS = \
	-DPATH_SANE_DATA_DIR=$(datadir)/sane \
	-DPATH_XSANE_DOC_DIR=$(docdir) \
	-DLOCALEDIR=$(localedir)

# Current XSane master does not install its XPM/PNM resources.
# Install all scanner/vendor/application logos and start/calibration
# images into the directory expected by PATH_SANE_DATA_DIR.
install-data-hook:
	$(MKDIR_P) "$(DESTDIR)$(datadir)/sane/xsane"
	@for f in $(srcdir)/*.xpm $(srcdir)/*.pnm; do \
		if test -f "$$f"; then \
			echo "  INSTALL DATA $$f"; \
			$(INSTALL_DATA) "$$f" "$(DESTDIR)$(datadir)/sane/xsane/"; \
		fi; \
	done
