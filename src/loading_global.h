#ifndef LOADING_GLOBAL_H
#define LOADING_GLOBAL_H

#include <QtGlobal>

#if defined(LOADING_KIT_SHARED)
#  if defined(LOADING_KIT_BUILD_LIB)
#    define LOADING_KIT_EXPORT Q_DECL_EXPORT
#  else
#    define LOADING_KIT_EXPORT Q_DECL_IMPORT
#  endif
#else
#  define LOADING_KIT_EXPORT
#endif

#endif  // LOADING_GLOBAL_H
