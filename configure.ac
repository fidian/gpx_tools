AC_PREREQ([2.69])
AC_INIT([gpx-tools], [1.3], [fidian@rumkin.com], [gpx-tools], [https://github.com/fidian/gpx_tools])
AM_INIT_AUTOMAKE([-Wall -Werror foreign])

dnl Generated files are committed. Do not try to rebuild them just because git
dnl does not preserve timestamps.
AM_MAINTAINER_MODE([disable])
AC_CONFIG_HEADERS([config.h])
AC_CONFIG_FILES([Makefile doc/Makefile src/Makefile tests/Makefile])

AC_PROG_CC
AC_PROG_INSTALL

AC_ARG_WITH([expathdr],
  [AS_HELP_STRING([--with-expathdr=DIR], [directory containing expat.h])],
  [CPPFLAGS="$CPPFLAGS -I$withval"])
AC_ARG_WITH([libexpat],
  [AS_HELP_STRING([--with-libexpat=DIR], [directory containing the expat library])],
  [LDFLAGS="$LDFLAGS -L$withval"])

AC_CHECK_HEADER([expat.h], [],
  [AC_MSG_ERROR([expat.h was not found; install the expat development package or use --with-expathdr])])
AC_CHECK_LIB([expat], [XML_ParserCreate], [],
  [AC_MSG_ERROR([the expat library was not found; install it or use --with-libexpat])])

AC_OUTPUT
