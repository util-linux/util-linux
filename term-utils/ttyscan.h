/*
 * No copyright is claimed.  This code is in the public domain; do with
 * it what you wish.
 */
#ifndef UTIL_LINUX_TTYSCAN_H
#define UTIL_LINUX_TTYSCAN_H

enum {
	UL_TTYSCAN_NEVER = 0,	/* use utmp and logind data only */
	UL_TTYSCAN_AUTO,	/* complete logind sessions with no terminal */
	UL_TTYSCAN_ALWAYS	/* all terminals of the logged-in users */
};

/*
 * Called for each terminal found.  The @tty name is relative to /dev and
 * @user is the login name of the session owner.  Returns 0 to continue, a
 * negative number to abort the scan.
 */
typedef int (*ul_ttyscan_callback)(const char *tty, const char *user, void *data);

extern int ul_ttyscan_mode(const char *str);
extern int ul_ttyscan(int mode, ul_ttyscan_callback cb, void *data);

#endif /* UTIL_LINUX_TTYSCAN_H */
