/* tre-config.h — config for util-linux embedded TRE library */
#ifndef TRE_CONFIG_H
#define TRE_CONFIG_H

#define TRE_VERSION "0.8.0"
#define TRE_VERSION_1 0
#define TRE_VERSION_2 8
#define TRE_VERSION_3 0

/* Features */
#define HAVE_WCHAR_H 1
#define HAVE_WCTYPE_H 1
#define HAVE_ISWCTYPE 1
#define HAVE_WCSWIDTH 1
#define TRE_WCHAR 1
#define TRE_MULTIBYTE 1

/* Match algorithms */
/* Backtracking matcher — disabled because backrefs are rejected
 * at the filter layer (tre_have_backrefs() check in filter-param.c). */
/* #undef TRE_USE_BACKTRACKING */
#define TRE_USE_PARALLEL 1

/* System */
/* Disable alloca — recursive expansion can overflow the stack */
/* #undef TRE_USE_ALLOCA */
#define TRE_HAVE_STDINT_H 1
#define TRE_HAVE_STDDEF_H 1

/* Approximate matching (disabled — not used by libsmartcols filter) */
/* #undef TRE_APPROX */

#endif /* TRE_CONFIG_H */
