AC_INIT([flame], [2.3], [flame@tik.ee.ethz.ch])
AM_INIT_AUTOMAKE([-Wall -Werror foreign])

AC_PREREQ(2.61)

# Checks for programs.
AC_PROG_CXX

# Checks for libraries.
AC_PROG_RANLIB

# Checks for header files.
AC_CHECK_HEADERS([stdint.h])

# Use default boost libraries or specify --with-boost-... options
AC_ARG_WITH(boost-python,
	[ --with-boost-python=<name> name of boost-python library],
	[BOOST_PYTHON=${withval}],
	[AC_MSG_ERROR([Please specify the boost libraries (see INSTALL.txt)])]
)
AC_SUBST(BOOST_PYTHON)

# Checks for typedefs, structures, and compiler characteristics.
AM_PATH_PYTHON([2.4])
AC_HEADER_STDBOOL
AC_C_CONST
AC_TYPE_SIZE_T
AC_TYPE_UINT16_T
AC_TYPE_UINT8_T

# Checks for library functions.

AC_CONFIG_FILES([Makefile
                 src/Makefile
                 test/Makefile])
AC_OUTPUT
