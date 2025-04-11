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

# Checks for libraries. Necessary first, then optional.
PKG_CHECK_MODULES(GTK3, [gtk+-3.0], [GTK3_LIBS="$GTK3_LIBS" GTK3_CFLAGS="$GTK3_CFLAGS"], [HAVE_GTK=yes])
PKG_CHECK_MODULES([SANE], [sane-backends >= 1.0.0], [HAVE_SANE=yes])
PKG_CHECK_MODULES([ZLIB], [zlib])

HAVE_LIBJPEG=0
HAVE_LIBPNG=0
HAVE_LIBTIFF=0
HAVE_LIBLCMS2=0

if test "${USE_JPEG}" = "yes"; then
	PKG_CHECK_MODULES([JPEG], [libjpeg], [HAVE_LIBJPEG=1])
fi

if test "${USE_PNG}" = "yes"; then
	PKG_CHECK_MODULES([PNG], [libpng], [HAVE_LIBPNG=1])
fi

if test "${USE_LCMS}" = "yes"; then
	PKG_CHECK_MODULES([LCMS2], [lcms2], [HAVE_LIBLCMS2=1])
fi

if test "${USE_TIFF}" = "yes"; then
	PKG_CHECK_MODULES([TIFF], [libtiff-4], [HAVE_LIBTIFF=1])
fi

if test "${USE_NLS}" = yes; then
  if test "$USE_INCLUDED_LIBINTL" = yes; then
    CPPFLAGS="$CPPFLAGS -I\$(top_builddir)/intl"
    INTLSUB=intl
  fi
fi   

# Set option component defines.
AC_DEFINE_UNQUOTED([HAVE_LIBJPEG], [$HAVE_LIBJPEG], [Define if LIBJPEG is to be used.])
AC_DEFINE_UNQUOTED([HAVE_LIBPNG], [$HAVE_LIBPNG], [Define if LIBPNG is to be used.])
AC_DEFINE_UNQUOTED([HAVE_LIBLCMS2], [$HAVE_LIBLCMS2], [Define if LIBLCMS2 is to be used.])
AC_DEFINE_UNQUOTED([HAVE_LIBTIFF], [$HAVE_LIBTIFF], [Define if LIBTIFF is to be used.])

# Checks for header files.
AC_FUNC_ALLOCA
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
AC_CHECK_FUNCS([atexit, getcwd lstat mempcpy memset mkdir munmap pow putenv rmdir select setenv setlocale sigprocmask snprintf socket sqrt stpcpy strcasecmp strchr strdup strerror strftime strncasecmp strndup strpbrk strsep strrchr strstr strtol usleep])

# Summary of features.
echo ""
echo "******************** OPTIONS ******************"
echo "JPEG Enabled: " ${HAVE_LIBJPEG}
echo "PNG Enabled: " ${HAVE_LIBPNG}
echo "TIFF Enabled: " ${HAVE_LIBTIFF}
echo "LCMS Enabled: " ${HAVE_LIBLCMS2}
echo "***********************************************"
echo ""

AC_CONFIG_FILES([Makefile
                 doc/Makefile
                 lib/Makefile
                 po/Makefile.in
                 src/Makefile])
AC_OUTPUT
