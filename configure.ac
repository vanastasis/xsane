# Process this file with autoconf to produce a configure script.

AC_PREREQ([2.71])
AC_INIT([xsane], [1.0], [sane-devel@alioth-lists.debian.net])
AM_INIT_AUTOMAKE([foreign])

XSANE_PACKAGE_VERSION="$PACKAGE-$AC_PACKAGE_VERSION"
AC_DEFINE_UNQUOTED(XSANE_PACKAGE_VERSION, "$XSANE_PACKAGE_VERSION", [Define the name and version of main executable])

AC_CONFIG_HEADERS([include/config.h])

# Checks for programs.
AC_PROG_CC
AC_PROG_INSTALL
AC_PROG_LN_S
AC_PROG_RANLIB

# Options
AC_ARG_ENABLE(jpeg, [  --disable-jpeg          do not include JPEG support], USE_JPEG=$enableval, USE_JPEG=yes)
AC_ARG_ENABLE(png,  [  --disable-png           do not include PNG support], USE_PNG=$enableval, USE_PNG=yes)
AC_ARG_ENABLE(lcms, [  --disable-lcms          do not include LCMS2 support], USE_LCMS=$enableval, USE_LCMS=yes)
AC_ARG_ENABLE(tiff, [  --disable-tiff          do not include TIFF support], USE_TIFF=$enableval, USE_TIFF=yes)
AC_ARG_ENABLE(gimp, [  --disable-gimp          do not include GIMP plugin mode], USE_GIMP=$enableval, USE_GIMP=yes)

# Checks for libraries. Necessary first, then optional.
PKG_CHECK_MODULES(GTK3, [gtk+-3.0], [GTK3_LIBS="$GTK3_LIBS" GTK3_CFLAGS="$GTK3_CFLAGS"], [HAVE_GTK=yes])
PKG_CHECK_MODULES([SANE], [sane-backends >= 1.0.0], [HAVE_SANE=yes])
PKG_CHECK_MODULES([ZLIB], [zlib], [
	AC_DEFINE([HAVE_LIBZ], [1], [Define if ZLIB is to be used.])
	])
	

if test "${USE_JPEG}" = "yes"; then
	PKG_CHECK_MODULES([JPEG], [libjpeg], , [USE_JPEG=no])
	if test "${USE_JPEG}" = "yes"; then
		AC_DEFINE([HAVE_LIBJPEG], [1], [Define if LIBJPEG is to be used.])
	fi
fi

if test "${USE_PNG}" = "yes"; then
	PKG_CHECK_MODULES([PNG], [libpng], , [USE_PNG=no])
	if test "${USE_PNG}" = "yes"; then
		AC_DEFINE([HAVE_LIBPNG], [1], [Define if LIBPNG is to be used.])
	fi
fi

if test "${USE_LCMS}" = "yes"; then
	PKG_CHECK_MODULES([LCMS2], [lcms2], , [USE_LCMS=no])
	if test "${USE_LCMS}" = "yes"; then
		AC_DEFINE_UNQUOTED([HAVE_LIBLCMS2], [$HAVE_LIBLCMS2], [Define if LIBLCMS2 is to be used.])
		AC_DEFINE_UNQUOTED([HAVE_LIBLCMS], [$HAVE_LIBLCMS2], [Define if LIBLCMS is to be used.])
	fi
fi

if test "${USE_TIFF}" = "yes"; then
	PKG_CHECK_MODULES([TIFF], [libtiff-4], , [USE_TIFF=no])
	if test "${USE_TIFF}" = "yes"; then
		AC_DEFINE([HAVE_LIBTIFF], [1], [Define if LIBTIFF is to be used.])
	fi
fi

if test "${USE_GIMP}" = "yes"; then
	PKG_CHECK_MODULES([GIMP], [gimp-3.0], , [USE_GIMP=no])
	if test "${USE_GIMP}" = "yes"; then
		AC_DEFINE([HAVE_GIMP3], [1], [Define if GIMP3 is to be used.])
		AC_DEFINE([HAVE_ANY_GIMP], [1], [Define if any GIMP is to be used.])
		USE_GIMP_VER=3
	else
		PKG_CHECK_MODULES([GIMP], [gimp-2.0], , [USE_GIMP=no])
		if test "${USE_GIMP}" = "yes"; then
			AC_DEFINE([HAVE_GIMP2], [1], [Define if GIMP2 is to be used.])
			AC_DEFINE([HAVE_ANY_GIMP], [1], [Define if any GIMP is to be used.])
			USE_GIMP_VER=2
		fi
	fi
fi

if test "${USE_NLS}" = yes; then
  if test "$USE_INCLUDED_LIBINTL" = yes; then
    CPPFLAGS="$CPPFLAGS -I\$(top_builddir)/intl"
    INTLSUB=intl
  fi
fi   
# Checks for header files.
AC_CHECK_HEADERS([argz.h fcntl.h libintl.h malloc.h netdb.h netinet/in.h nl_types.h strings.h 
				  sys/param.h sys/socket.h sys/time.h unistd.h])

# Checks for typedefs, structures, and compiler characteristics.
AC_CHECK_HEADER_STDBOOL
AC_C_INLINE
AC_TYPE_MODE_T
AC_TYPE_OFF_T
AC_TYPE_PID_T
AC_TYPE_SIZE_T
AC_TYPE_SSIZE_T
AC_TYPE_UID_T
AC_TYPE_UINT32_T

# Checks for library functions.
AM_GNU_GETTEXT([external])
AM_GNU_GETTEXT_REQUIRE_VERSION([0.19.8])
AC_FUNC_FORK
AC_FUNC_LSTAT_FOLLOWS_SLASHED_SYMLINK
AC_FUNC_MALLOC
AC_FUNC_MMAP
AC_FUNC_REALLOC
AC_FUNC_STRTOD
AC_CHECK_FUNCS([atexit, getcwd log10 lstat mempcpy memset mkdir munmap pow putenv rmdir select setenv setlocale sigprocmask snprintf socket sqrt stpcpy strcasecmp strchr strdup strerror strftime strncasecmp strndup strpbrk strsep strrchr strstr strtol usleep])

AC_CHECK_LIB([m], [log10])

# Summary of features.
echo ""
echo "******************** OPTIONS ******************"
echo "JPEG Enabled: " ${USE_JPEG}
echo "PNG Enabled:  " ${USE_PNG}
echo "TIFF Enabled: " ${USE_TIFF}
echo "LCMS Enabled: " ${USE_LCMS}
echo -n "GIMP Enabled: " ${USE_GIMP} 
if test ${USE_GIMP} = yes; then
	echo " (ver. ${USE_GIMP_VER})"
fi
echo "***********************************************"
echo ""

AC_CONFIG_FILES([Makefile
                 doc/Makefile
                 lib/Makefile
                 po/Makefile.in
                 src/Makefile])
AC_OUTPUT
