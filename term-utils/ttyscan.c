/*
 * No copyright is claimed.  This code is in the public domain; do with
 * it what you wish.
 *
 * ttyscan.c - find terminals of the logged-in users in /proc
 *
 * systemd-logind usually does not know the terminal of an SSH session.
 * sshd sets PAM_TTY to the literal string "ssh", because when the PAM
 * session is opened it does not know yet whether a pty will be requested
 * at all; pam_systemd therefore registers the session without a terminal.
 * The name is acquired later by logind -- from utmp.  Where utmp is
 * disabled that never happens, the terminal of such a session stays
 * unknown forever, and wall(1) has nothing to write to.
 *
 * The controlling terminal is an attribute of the POSIX session, so it can
 * be read back from any process of the login session; which process opened
 * the device is irrelevant.  The processes of a session are collected by
 * cgroup -- the same way logind tracks them -- and not by the parent-child
 * hierarchy, which says nothing about session membership.
 */
#include <sys/stat.h>
#include <sys/types.h>

#include <dirent.h>
#include <errno.h>
#include <paths.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "c.h"
#include "fileutils.h"
#include "pathnames.h"
#include "procfs.h"
#include "strv.h"
#include "sysfs.h"
#include "ttyscan.h"
#include "xalloc.h"

/* The terminals are searched for in /proc and in the cgroups, and the
 * sessions come from logind; all this is Linux only. */
#if defined(__linux__) && defined(USE_SYSTEMD) \
    && HAVE_DECL_SD_SESSION_GET_USERNAME == 1
# include "dl-systemd.h"
# define USE_TTYSCAN	1
#endif

int ul_ttyscan_mode(const char *str)
{
	if (!str)
		return -EINVAL;
	if (strcmp(str, "never") == 0)
		return UL_TTYSCAN_NEVER;
	if (strcmp(str, "auto") == 0)
		return UL_TTYSCAN_AUTO;
	if (strcmp(str, "always") == 0)
		return UL_TTYSCAN_ALWAYS;

	return -EINVAL;
}

#ifdef USE_TTYSCAN

/* cgroups of a login session are flat, be defensive about delegation */
#define TTYSCAN_MAX_DEPTH	8

struct ttyscan {
	int mode;
	ul_ttyscan_callback cb;
	void *data;

	struct path_cxt *pc;	/* reused /proc/<pid> context */
	char **seen;		/* already reported terminals */
	char **scanned;		/* already scanned cgroups */
	int count;
};

/*
 * Returns the controlling terminal of @pid, or 0 if the process has none.
 * All processes of the POSIX session share the same value.
 */
static dev_t proc_get_ctty(struct ttyscan *scan, pid_t pid)
{
	uint64_t num = 0;

	if (procfs_process_init_path(scan->pc, pid) != 0)
		return 0;
	if (procfs_process_get_stat_nth(scan->pc, 7, &num) != 0 || num == 0)
		return 0;

	/* tty_nr is encoded in the kernel's "old" dev_t format */
	return makedev((num >> 8) & 0xfff,
		       (num & 0xff) | ((num >> 12) & 0xfff00));
}

/* Converts terminal device number to a name relative to /dev */
static char *devno_to_name(dev_t devno)
{
	char buf[PATH_MAX];
	unsigned int maj = major(devno), min = minor(devno);
	struct stat st;

	/* devpts is not exported in sysfs; the slave index is the minor
	 * number, on old kernels extended by the major number */
	if (maj >= 136 && maj <= 143) {
		unsigned int idx[] = { min, min + (maj - 136) * 256 };

		for (size_t i = 0; i < ARRAY_SIZE(idx); i++) {
			snprintf(buf, sizeof(buf), _PATH_DEV "pts/%u", idx[i]);

			if (stat(buf, &st) == 0 && st.st_rdev == devno)
				return xstrdup(buf + strlen(_PATH_DEV));
		}
		return NULL;
	}

	if (sysfs_chrdev_devno_to_devname(devno, buf, sizeof(buf)))
		return xstrdup(buf);

	return NULL;
}

/*
 * Reduces the cgroup path to the @slice component, for example
 *
 *   /user.slice/user-1000.slice/user@1000.service/app.slice/foo.scope
 *   -> /user.slice/user-1000.slice		for "user-1000.slice"
 *
 * The slice name is provided by libsystemd, the layout of the tree is not
 * assumed here.
 */
static int cgroup_trim_to_slice(char *cgroup, const char *slice)
{
	size_t len = strlen(slice);
	char *p = cgroup;

	while ((p = strstr(p, slice))) {
		/* accept a complete path component only */
		if (p > cgroup && *(p - 1) == '/'
		    && (p[len] == '/' || p[len] == '\0')) {
			p[len] = '\0';
			return 0;
		}
		p += len;
	}

	return -EINVAL;
}

static int ttyscan_add(struct ttyscan *scan, const char *name, const char *user)
{
	char **p;
	int rc;

	if (!name || !*name || !user)
		return 0;

	UL_STRV_FOREACH(p, scan->seen) {
		if (strcmp(*p, name) == 0)
			return 0;
	}

	rc = ul_strv_extend(&scan->seen, name);
	if (rc != 0)
		return rc;

	rc = scan->cb(name, user, scan->data);
	if (rc == 0)
		scan->count++;

	return rc;
}

static int ttyscan_add_devno(struct ttyscan *scan, dev_t devno, const char *user)
{
	char *name;
	int rc;

	if (!devno)
		return 0;

	name = devno_to_name(devno);
	if (!name)
		return 0;

	rc = ttyscan_add(scan, name, user);
	free(name);

	return rc;
}

/* Collects terminals of all processes in the @path cgroup */
static int scan_cgroup(struct ttyscan *scan, const char *path,
		       const char *user, int depth)
{
	char buf[PATH_MAX];
	struct dirent *d;
	DIR *dir;
	FILE *f;
	int rc = 0;

	if (depth > TTYSCAN_MAX_DEPTH)
		return 0;

	snprintf(buf, sizeof(buf), "%s/cgroup.procs", path);

	f = fopen(buf, "r");
	if (f) {
		int pid;

		while (rc == 0 && fscanf(f, "%d", &pid) == 1)
			rc = ttyscan_add_devno(scan, proc_get_ctty(scan, pid),
					       user);
		fclose(f);
	}
	if (rc != 0)
		return rc;

	/* the session scope is a leaf cgroup, unless it has been delegated */
	dir = opendir(path);
	if (!dir)
		return 0;

	while (rc == 0 && (d = xreaddir(dir))) {
		if (d->d_type != DT_DIR)
			continue;
		snprintf(buf, sizeof(buf), "%s/%s", path, d->d_name);
		rc = scan_cgroup(scan, buf, user, depth + 1);
	}

	closedir(dir);
	return rc;
}

/* Have the processes of this cgroup been scanned already? */
static int is_scanned(struct ttyscan *scan, const char *cgroup)
{
	char **p;

	UL_STRV_FOREACH(p, scan->scanned) {
		if (strcmp(*p, cgroup) == 0)
			return 1;
	}

	return 0;
}

/* Reports the terminal logind knows about */
static int session_add_tty(struct ttyscan *scan, const char *session)
{
	char *user = NULL, *tty = NULL;
	int rc = 0;

	if (systemd_call(sd_session_get_username)(session, &user) < 0)
		goto done;
	if (systemd_call(sd_session_get_tty)(session, &tty) < 0 || !*tty)
		goto done;

	rc = ttyscan_add(scan, tty, user);
done:
	free(user);
	free(tty);
	return rc;
}

/*
 * Reads the terminals of the session processes from /proc.
 *
 * UL_TTYSCAN_AUTO    the processes of the session, when logind has no
 *                    terminal name for it
 * UL_TTYSCAN_ALWAYS  the processes of the whole user slice, which also
 *                    covers the terminal emulators -- they are started by
 *                    the service manager of the user and are not members
 *                    of any login session
 */
static int session_scan_procs(struct ttyscan *scan, const char *session)
{
	char *user = NULL, *tty = NULL, *type = NULL, *cgroup = NULL,
	     *slice = NULL;
	char path[PATH_MAX];
	pid_t leader;
	uid_t uid;
	int rc = 0;

	if (systemd_call(sd_session_get_username)(session, &user) < 0)
		goto done;

	if (scan->mode != UL_TTYSCAN_ALWAYS) {
		/* logind knows the terminal already */
		if (systemd_call(sd_session_get_tty)(session, &tty) >= 0 && *tty)
			goto done;

		/* logind acquires the terminal name for "tty" sessions
		 * only, do not complete anything else */
		if (systemd_call(sd_session_get_type)(session, &type) < 0
		    || strcmp(type, "tty") != 0)
			goto done;
	}

	if (systemd_call(sd_session_get_leader)(session, &leader) < 0)
		goto done;
	if (systemd_call(sd_pid_get_cgroup)(leader, &cgroup) < 0)
		goto done;

	/*
	 * Extend the scan from the session to the whole slice of the user.
	 * sd_pid_get_owner_uid() makes sure the session is in a user slice,
	 * and not for example in system.slice, before anything larger than
	 * the session is scanned.
	 *
	 * All this is best effort.  When the slice cannot be determined the
	 * path is left as it is and the session alone is scanned, like for
	 * UL_TTYSCAN_AUTO.
	 */
	if (scan->mode == UL_TTYSCAN_ALWAYS
	    && systemd_call(sd_pid_get_owner_uid)(leader, &uid) == 0
	    && systemd_call(sd_pid_get_slice)(leader, &slice) == 0)
		cgroup_trim_to_slice(cgroup, slice);

	/* the user may have more sessions in the same slice */
	if (is_scanned(scan, cgroup))
		goto done;
	rc = ul_strv_extend(&scan->scanned, cgroup);
	if (rc != 0)
		goto done;

	snprintf(path, sizeof(path), "%s%s", _PATH_SYS_CGROUP, cgroup);
	if (access(path, F_OK) != 0)
		/* cgroup v1 */
		snprintf(path, sizeof(path), "%s/systemd%s",
				_PATH_SYS_CGROUP, cgroup);

	rc = scan_cgroup(scan, path, user, 0);
done:
	free(user);
	free(tty);
	free(type);
	free(cgroup);
	free(slice);
	return rc;
}

/*
 * The sessions are the primary source.  /proc is read for the processes of
 * the sessions only, and only for the terminals logind cannot name.
 */
static int scan_sessions(struct ttyscan *scan)
{
	char **sessions = NULL;
	int n, rc = 0;

	n = systemd_call(sd_get_sessions)(&sessions);
	if (n < 0)
		return n;

	/*
	 * Keep the two steps apart, do not merge the loops.  A terminal may
	 * be claimed by a session and sit in the slice of another user at
	 * the same time -- for example a sudo session in a terminal window
	 * of the desktop.  All the sessions have to be asked before the
	 * first process is read, otherwise the owner reported for such a
	 * terminal would depend on the order of the session list.
	 */
	for (int i = 0; rc == 0 && i < n; i++)
		rc = session_add_tty(scan, sessions[i]);

	if (scan->mode != UL_TTYSCAN_NEVER) {
		for (int i = 0; rc == 0 && i < n; i++)
			rc = session_scan_procs(scan, sessions[i]);
	}

	for (int i = 0; i < n; i++)
		free(sessions[i]);
	free(sessions);

	return rc;
}

int ul_ttyscan(int mode, ul_ttyscan_callback cb, void *data)
{
	struct ttyscan scan = { .mode = mode, .cb = cb, .data = data };
	int rc;

	if (ul_dlopen_libsystemd() != 0 || systemd_call(sd_booted)() <= 0)
		return 0;

	scan.pc = ul_new_procfs_path(getpid(), NULL);
	if (!scan.pc)
		return -ENOMEM;

	rc = scan_sessions(&scan);

	ul_unref_path(scan.pc);
	ul_strv_free(scan.seen);
	ul_strv_free(scan.scanned);

	return rc != 0 ? rc : scan.count;
}

#else /* !USE_TTYSCAN */

int ul_ttyscan(int mode __attribute__((__unused__)),
	       ul_ttyscan_callback cb __attribute__((__unused__)),
	       void *data __attribute__((__unused__)))
{
	return 0;
}

#endif /* USE_TTYSCAN */

#ifdef TEST_PROGRAM_TTYSCAN
# include <err.h>

static int print_tty(const char *tty, const char *user, void *data
		     __attribute__((__unused__)))
{
	printf("%-12s %s\n", tty, user);
	return 0;
}

int main(int argc, char *argv[])
{
	int mode, n;

	if (argc != 2)
		errx(EXIT_FAILURE, "usage: %s never|auto|always", argv[0]);

	mode = ul_ttyscan_mode(argv[1]);
	if (mode < 0)
		errx(EXIT_FAILURE, "unsupported mode: %s", argv[1]);

	n = ul_ttyscan(mode, print_tty, NULL);
	if (n < 0)
		errx(EXIT_FAILURE, "scan failed: %s", strerror(-n));

	printf("%d terminal(s)\n", n);
	return EXIT_SUCCESS;
}
#endif /* TEST_PROGRAM_TTYSCAN */
