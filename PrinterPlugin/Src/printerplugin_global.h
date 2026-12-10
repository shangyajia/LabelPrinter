#pragma once

#include <QtCore/qglobal.h>

#ifndef BUILD_STATIC
# if defined(PRINTERPLUGIN_LIB)
#  define PRINTERPLUGIN_EXPORT Q_DECL_EXPORT
# else
#  define PRINTERPLUGIN_EXPORT Q_DECL_IMPORT
# endif
#else
# define PRINTERPLUGIN_EXPORT
#endif
