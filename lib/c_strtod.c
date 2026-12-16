/*
 * Locale-independent strtod() and friends.
 *
 * This file may be redistributed under the terms of the
 * GNU Lesser General Public License.
 *
 * Copyright (C) 2021 Karel Zak <kzak@redhat.com>
 */
#include "c.h"

#include <locale.h>
#include <stdlib.h>
#include <string.h>

#include "c_strtod.h"

#ifdef __APPLE__
# include <xlocale.h>
#endif

#if defined(HAVE_NEWLOCALE) && \
    (defined(HAVE_STRTOD_L) || defined(HAVE_STRTOLD_L) || defined(HAVE_USELOCALE))
# define USE_CLOCALE
#endif

#if defined(USE_CLOCALE)
static volatile locale_t c_locale;

static locale_t get_c_locale(void)
{
	if (!c_locale)
		c_locale = newlocale(LC_ALL_MASK, "C", (locale_t) 0);
	return c_locale;
}
#endif

/*
 * A) _func_l() for the "C" locale
 */
#define UL_STRTO_L(_func_l, str, end)	do {				\
		locale_t cl = get_c_locale();				\
		if (cl)							\
			return _func_l(str, end, cl);			\
	} while (0)

/*
 * B) classic _func(), but switch to the "C" locale by uselocale()
 */
#define UL_STRTO_USELOCALE(_type, _func, str, end)	do {		\
		locale_t cl = get_c_locale();				\
		if (cl) {						\
			_type lres;					\
			int lerrsv;					\
			locale_t org_cl = uselocale(cl);		\
									\
			if (!org_cl)					\
				return 0;				\
			lres = _func(str, end);				\
			lerrsv = errno;					\
									\
			uselocale(org_cl);				\
			errno = lerrsv;					\
			return lres;					\
		}							\
	} while (0)

/*
 * Pick the best method available for the particular function. Both A) and B)
 * return the result, the empty definition means that neither is available and
 * the C) fallback in UL_DEFINE_C_STRTO() does the conversion.
 *
 * Adding another conversion means to add such a block and one
 * UL_DEFINE_C_STRTO() line below.
 */
#if defined(USE_CLOCALE) && defined(HAVE_STRTOD_L)
# define UL_C_STRTOD(str, end)	UL_STRTO_L(strtod_l, str, end)
#elif defined(USE_CLOCALE) && defined(HAVE_USELOCALE)
# define UL_C_STRTOD(str, end)	UL_STRTO_USELOCALE(double, strtod, str, end)
#else
# define UL_C_STRTOD(str, end)	do { } while (0)	/* use C) below */
#endif

#if defined(USE_CLOCALE) && defined(HAVE_STRTOLD_L)
# define UL_C_STRTOLD(str, end)	UL_STRTO_L(strtold_l, str, end)
#elif defined(USE_CLOCALE) && defined(HAVE_USELOCALE)
# define UL_C_STRTOLD(str, end)	UL_STRTO_USELOCALE(long double, strtold, str, end)
#else
# define UL_C_STRTOLD(str, end)	do { } while (0)	/* use C) below */
#endif

/*
 * Define a locale-independent variant of the libc _func().
 */
#define UL_DEFINE_C_STRTO(_name, _type, _func, _c_func)			\
_type _name(char const *str, char **end)				\
{									\
	_type res;							\
	int errsv;							\
	char *org_locale;						\
									\
	/* A) or B); returns the result if the method is available */	\
	_c_func(str, end);						\
									\
	/* C) classic _func(), but switch to "C" by setlocale() */	\
	org_locale = setlocale(LC_NUMERIC, NULL);			\
	if (org_locale) {						\
		org_locale = strdup(org_locale);			\
		if (!org_locale)					\
			return 0;					\
									\
		setlocale(LC_NUMERIC, "C");				\
	}								\
	res = _func(str, end);						\
	errsv = errno;							\
									\
	if (org_locale) {						\
		setlocale(LC_NUMERIC, org_locale);			\
		free(org_locale);					\
	}								\
	errno = errsv;							\
	return res;							\
}

UL_DEFINE_C_STRTO(c_strtod,  double,      strtod,  UL_C_STRTOD)
UL_DEFINE_C_STRTO(c_strtold, long double, strtold, UL_C_STRTOLD)

#ifdef TEST_PROGRAM
int main(int argc, char *argv[])
{
	double res;
	long double lres;
	char *end;

	if (argc < 2) {
		fprintf(stderr, "usage: %s decimal.number\n",
				program_invocation_short_name);
		return EXIT_FAILURE;
	}

	res = c_strtod(argv[1], &end);
	printf("c_strtod:  %g, errno: %d, endptr: '%s'\n", res, errno, end);

	lres = c_strtold(argv[1], &end);
	printf("c_strtold: %Lg, errno: %d, endptr: '%s'\n", lres, errno, end);

	return errno ? EXIT_FAILURE : EXIT_SUCCESS;
}
#endif
