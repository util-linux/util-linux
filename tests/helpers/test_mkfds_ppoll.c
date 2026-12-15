/*
 * test_mkfds_ppoll.c - call ppoll(2) DIRECTLY
 *
 * Written by Masatake YAMATO <yamato@redhat.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it would be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://gnu.org/licenses/>.
 *
 */

/* Why this ppoll multiplexer must be defined here?
 *
 * Glibc defines sigset_t its own way. However, it is not what kernel
 * expects.
 *
 * If an application uses the glibc's sigset_t via ppoll(2) wrapper,
 * there is no problem; the wrapper function may translate the glibc's
 * sigset_t to what kernel expects.
 *
 * Here, we want to use ppoll(2) directly. In this case, the glibc's sigset_t
 * becomes an issue. To use ppoll(2) directly, we have to include <asm/poll.h>.
 * Including both <poll.h> provided by glibc and <asm/poll.h> provided by kernel
 * causes "redefined ***" errors.
 *
 * This file is for defining the poll multiplexer only with <asm/poll.h>.
 *
 */
#ifdef HAVE_SIGSET_T		/* defined in config.h */

#include "test_mkfds.h"

/* c.h conflicts with raw kernel headers used below */
#include <err.h>
#include <string.h>		/* memset */
#include <errno.h>		/* EINTR */
#include <linux/poll.h>		/* struct pollfd */
#include <asm/signal.h>		/* _NSIG, on the archs exporting it */

extern long syscall(long number, ...);
extern void *calloc(size_t nmemb, size_t size);
extern void free(void *ptr);

#ifndef EXIT_FAILURE
# define EXIT_FAILURE 1
#endif
#ifndef XALLOC_EXIT_CODE
# define XALLOC_EXIT_CODE EXIT_FAILURE
#endif

/* Copied from include/xalloc.h */
static void *xcalloc(const size_t nelems, const size_t size)
{
	void *ret = calloc(nelems, size);

	if (!ret && size && nelems)
		err(XALLOC_EXIT_CODE, "cannot allocate %zu bytes", size);
	return ret;
}

/*
 * The last argument of ppoll(2) is the size of the signal mask, and the
 * kernel rejects every value but the size of its own sigset_t with EINVAL.
 * That size is _NSIG / 8 bytes.
 *
 * Neither sigset_t available in userspace can be used to compute it. The
 * glibc one is much larger, and the one <asm/signal.h> exports is not the
 * kernel's either: alpha, arm, m68k, s390 and x86 override it with a plain
 * "unsigned long" to "cater to libcs that poke about in kernel headers".
 * That is 4 bytes on 32bit, where ppoll(2) then always fails.
 *
 * The exported _NSIG is not trustworthy either. Those archs do not export
 * it at all, and sparc exports the pre-POSIX.1b value 32 unless
 * __WANT_POSIX1B_SIGNALS__ is defined, while its kernel uses 64. No kernel
 * uses fewer than 64 signals, so take the exported value only when it is
 * larger: that picks up the 128 of MIPS and leaves everyone else at 64.
 */
#if defined(_NSIG) && _NSIG > 64
# define KERNEL_NSIG	_NSIG
#else
# define KERNEL_NSIG	64
#endif

struct kernel_sigset {
	unsigned long sig[KERNEL_NSIG / (8 * sizeof(unsigned long))];
};

/* sigemptyset may not be defined and/or declared in asm/signal.h */
static void clear_sigset(struct kernel_sigset *sigset)
{
	memset(sigset, 0, sizeof(*sigset));
}

#ifdef __NR_ppoll
DEFUN_WAIT_EVENT_POLL(ppoll,
		      "ppoll",
		      struct kernel_sigset sigset;,
		      clear_sigset(&sigset);,
		      syscall(__NR_ppoll, pfds, n, NULL, &sigset, sizeof(sigset)))
#endif

#endif	/* HAVE_SIGSET_T */
