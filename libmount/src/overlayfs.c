/* SPDX-License-Identifier: LGPL-2.1-or-later */
/*
 * This file is part of libmount from util-linux project.
 *
 * Copyright (C) 2026 Karel Zak <kzak@redhat.com>
 *
 * libmount is free software; you can redistribute it and/or modify it
 * under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; either version 2.1 of the License, or
 * (at your option) any later version.
 *
 *
 * Overlayfs layer directories.
 *
 * The classic "lowerdir=" option is a colon separated list of all the lower
 * layers, where "::" introduces data-only layers, for example
 *
 *	lowerdir=/lower1:/lower2::/data1::/data2
 *
 * Such a list easily exceeds the maximum size of the value accepted by
 * fsconfig(FSCONFIG_SET_STRING), although the classic mount(2) syscall is
 * limited by the size of the options page only. Linux 6.7 added "lowerdir+="
 * and "datadir+=" to specify the layers one by one, so that the limit applies
 * to a single directory rather than to the complete list.
 *
 * Note that the kernel unescapes the directory names from "lowerdir=", but
 * not from "lowerdir+=" and "datadir+=" (see ovl_mount_dir_noesc() in
 * fs/overlayfs/params.c), libmount has to do it.
 *
 * The only entry point is mnt_overlay_set_option(), called from
 * hook_mount.c for all the superblock options.
 */
#include "mountP.h"

#ifdef USE_LIBMOUNT_MOUNTFD_SUPPORT

enum {
	OVL_AUTO = 0,
	OVL_ALWAYS,
	OVL_NEVER
};

/* Iterator over the directories in the "lowerdir=" option */
struct ovl_dirs {
	char	*buf;		/* writable copy of the option value */
	char	*next;		/* the rest of the list */
	int	isdata;		/* the next directory is a data-only layer */
};

/* Reads a tri-state setting from /etc/mount/fs.d/<type>.conf */
static int overlay_config(struct libmnt_context *cxt,
			  const char *type, const char *key)
{
	const char *x = mnt_config_get_value(cxt, "fs.d", type, key);

	if (!x)
		return OVL_AUTO;
	if (strcmp(x, "always") == 0)
		return OVL_ALWAYS;
	if (strcmp(x, "never") == 0)
		return OVL_NEVER;
	if (strcmp(x, "auto") != 0)
		DBG(CXT, ul_debug("overlay: unknown value \"%s\" for \"%s\", "
				  "using \"auto\"", x, key));
	return OVL_AUTO;
}

/*
 * Removes backslashes, the same way as ovl_unescape() in the kernel does.
 */
static void overlay_unescape(char *str)
{
	char *p = str;

	for (;; str++, p++) {
		if (*str == '\\')
			str++;
		*p = *str;
		if (!*str)
			break;
	}
}

/*
 * Initializes @ovl to iterate over the directories in the "lowerdir=" @value.
 * The caller has to call overlay_deinit_dirs() when done.
 */
static int overlay_init_dirs(struct ovl_dirs *ovl, const char *value)
{
	memset(ovl, 0, sizeof(*ovl));

	/* the directory names are unescaped and zero-terminated in place */
	ovl->buf = strdup(value);
	if (!ovl->buf)
		return -ENOMEM;

	ovl->next = ovl->buf;
	return 0;
}

static void overlay_deinit_dirs(struct ovl_dirs *ovl)
{
	free(ovl->buf);
	ovl->buf = ovl->next = NULL;
}

/*
 * Returns the next directory from the list, already unescaped. The @isdata is
 * set for data-only layers.
 *
 * Returns 0 on success, 1 at the end of the list, <0 on error.
 */
static int overlay_next_dir(struct ovl_dirs *ovl, char **dir, int *isdata)
{
	char *p;
	int ndelim = 0;

	if (!ovl->next || !*ovl->next)
		return 1;

	*dir = p = ovl->next;
	*isdata = ovl->isdata;

	/* find the end of the directory name */
	while (*p && *p != ':') {
		if (*p == '\\' && *(p + 1))
			p++;
		p++;
	}

	/* ":" separates the layers, "::" introduces data-only layers */
	while (*p == ':') {
		*p++ = '\0';
		ndelim++;
	}

	/* the same restrictions as in ovl_parse_param_split_lowerdirs() */
	if (!**dir			/* empty directory name */
	    || ndelim > 2		/* more than "::" */
	    || (ndelim && !*p))		/* trailing colons */
		return -EINVAL;

	overlay_unescape(*dir);

	ovl->next = p;
	ovl->isdata = ndelim == 2;
	return 0;
}

/*
 * Returns 1 if the "lowerdir=" @value has to be split into "lowerdir+=" and
 * "datadir+=" options.
 */
static int want_split(struct libmnt_context *cxt,
		      const char *type, const char *value)
{
	switch (overlay_config(cxt, type, "split_dir")) {
	case OVL_ALWAYS:
		return 1;
	case OVL_NEVER:
		return 0;
	}

	/* "auto" (default) -- split only when the list does not fit into
	 * fsconfig(FSCONFIG_SET_STRING). Escape sequences are counted too,
	 * so that we never underestimate the size. */
	return strlen(value) > FSCONFIG_VALUE_MAX;
}

/*
 * Splits the "lowerdir=" @value and sets the directories one by one by
 * "lowerdir+=" and "datadir+=". The kernel requires all "lowerdir+=" before
 * any "datadir+=", which is the same order as in the original list.
 *
 * Returns 1 when all the directories have been set, 0 when the caller has to
 * use the classic "lowerdir=" option, <0 on error.
 */
static int set_lowerdir(struct libmnt_context *cxt,
			const struct libmnt_hookset *hs,
			int fd, const char *value)
{
	struct ovl_dirs ovl;
	char *dir = NULL;
	int rc, isdata = 0;

	DBG_OBJ(HOOK, hs, ul_debug(" splitting lowerdir="));

	rc = overlay_init_dirs(&ovl, value);
	if (rc)
		return rc;

	for (;;) {
		rc = overlay_next_dir(&ovl, &dir, &isdata);
		if (rc > 0) {
			rc = 1;		/* all the directories are set */
			break;
		}
		if (rc < 0) {
			/*
			 * The value does not follow the syntax we know. Let
			 * the kernel parse and refuse it, so that the user
			 * gets the kernel error message rather than ours --
			 * as far as the value still fits into one option,
			 * otherwise fsconfig() refuses it on its own. Note
			 * that "lowerdir=" drops all the layers we may have
			 * already set, see ovl_reset_lowerdirs() in the
			 * kernel.
			 */
			DBG_OBJ(HOOK, hs, ul_debug(" malformed lowerdir=, keep as-is"));
			rc = 0;
			break;
		}

		rc = mnt_fsconfig_set_dir(cxt, hs, fd,
				isdata ? "datadir+" : "lowerdir+", dir);
		if (rc != 0)
			break;		/* error, rc < 0 */
	}

	overlay_deinit_dirs(&ovl);
	return rc;
}

/*
 * Sets the overlayfs layer option @name (with the value @value) in a way
 * which is not limited to FSCONFIG_VALUE_MAX. All the other options, and all
 * the other filesystem types, are left to the caller.
 *
 * Returns 1 if the option has been set, 0 if the caller has to set it in the
 * usual way, <0 on error.
 */
int mnt_overlay_set_option(struct libmnt_context *cxt,
			   const struct libmnt_hookset *hs,
			   int fd, const char *type,
			   const char *name, const char *value)
{
	if (!type || strcmp(type, "overlay") != 0)
		return 0;
	if (!name || !value || !*value)
		return 0;

	if (strcmp(name, "lowerdir") == 0) {
		if (!want_split(cxt, type, value))
			return 0;
		return set_lowerdir(cxt, hs, fd, value);
	}

	return 0;
}

#endif /* USE_LIBMOUNT_MOUNTFD_SUPPORT */
