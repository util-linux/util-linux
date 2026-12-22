/* SPDX-License-Identifier: LGPL-2.1-or-later */
/*
 * This file is part of libmount from util-linux project.
 *
 * Copyright (C) 2022 Karel Zak <kzak@redhat.com>
 *
 * libmount is free software; you can redistribute it and/or modify it
 * under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; either version 2.1 of the License, or
 * (at your option) any later version.
 *
 *
 * This is fsconfig/fsopen based mount.
 *
 * Please, see the comment in libmount/src/hooks.c to understand how hooks work.
 *
 * Operations: functions and STAGE, all is prepared in hook_prepare():
 *
 * mount:
 *	- fsopen	PRE
 *	- fsmount	MOUNT
 *	- mount_setattr MOUNT (VFS flags)
 *	- mount_move	POST
 *	- mount_setattr POST (propagation)
 *
 * remount:
 *	- open_tree	PRE
 *	- fsconfig      MOUNT (FS reconfigure)
 *	- mount_setattr	MOUNT (VFS flags)
 *	- mount_setattr POST (propagation)
 *
 * propagation-only:
 *	- open_tree	PRE
 *	- mount_setattr	POST (propagation)
 *
 * move:
 *	- open_tree	PRE
 *	- mount_move	POST
 *
 * bind:
 *	- open_tree	PRE (clone)
 *	- mount_setattr MOUNT (VFS flags)
 *	- mount_move	POST
 */

#include "mountP.h"
#include "env.h"
#include "fileutils.h"	/* statx() fallback */
#include "strutils.h"
#include "mangle.h"
#include "linux_version.h"

#ifdef USE_LIBMOUNT_MOUNTFD_SUPPORT

#define get_sysapi(_cxt) mnt_context_get_sysapi(_cxt)

static void close_sysapi_fds(struct libmnt_sysapi *api)
{
	if (api->fd_fs >= 0)
		close(api->fd_fs);
	if (api->fd_tree >= 0)
		close(api->fd_tree);

	api->fd_tree = api->fd_fs = -1;
}

static void hookset_set_syscall_status(struct libmnt_context *cxt,
				       const char *name, int x)
{
	struct libmnt_sysapi *api;

	mnt_context_syscall_save_status(cxt, name, x);

	if (!x)
		mnt_context_reset_mesgs(cxt);	/* reset om error */

	api = get_sysapi(cxt);
	if (api && api->fd_fs >= 0)
		mnt_context_read_mesgs(cxt, api->fd_fs);
}

/*
 * This hookset uses 'struct libmnt_sysapi' (mountP.h) as hookset data.
 */
static void free_hookset_data(	struct libmnt_context *cxt,
				const struct libmnt_hookset *hs)
{
	struct libmnt_sysapi *api = mnt_context_get_hookset_data(cxt, hs);

	if (!api)
		return;

	close_sysapi_fds(api);

	free(api->subdir);
	free(api);

	mnt_context_set_hookset_data(cxt, hs, NULL);
}

/* global data, used by all callbacks */
static struct libmnt_sysapi *new_hookset_data(
				struct libmnt_context *cxt,
				const struct libmnt_hookset *hs)
{
	struct libmnt_sysapi *api = calloc(1, sizeof(struct libmnt_sysapi));

	if (!api)
		return NULL;
	api->fd_fs = api->fd_tree = -1;

	if (mnt_context_set_hookset_data(cxt, hs, api) != 0) {
		/* probably ENOMEM problem */
		free(api);
		api = NULL;
	}
	return api;
}

/* de-initiallize this module */
static int hookset_deinit(struct libmnt_context *cxt, const struct libmnt_hookset *hs)
{
	DBG_OBJ(HOOK, hs, ul_debug("deinit '%s'", hs->name));

	/* remove all our hooks */
	while (mnt_context_remove_hook(cxt, hs, 0, NULL) == 0);

	/* free and remove global hookset data */
	free_hookset_data(cxt, hs);

	return 0;
}

static inline int fsconfig_set_value(
			struct libmnt_context *cxt,
			const struct libmnt_hookset *hs,
			int fd,
			const char *name, const char *value)
{
	int rc;
	char *s = NULL;

	/* Remove \, and \" escapes, both supported by ul_optstr_next() */
	if (value && strchr(value, '\\')) {
		s = strdup(value);
		if (!s)
			return -ENOMEM;
		unescape_string(s, ",\"");
		value = s;
	}

	DBG_OBJ(HOOK, hs, ul_debug("  fsconfig(name=\"%s\" value=\"%s\")", name,
				value ? : ""));
	if (value) {
		rc = fsconfig(fd, FSCONFIG_SET_STRING, name, value, 0);
		free(s);
	} else
		rc = fsconfig(fd, FSCONFIG_SET_FLAG, name, NULL, 0);

	hookset_set_syscall_status(cxt, "fsconfig", rc == 0);
	return rc;
}

/*
 * Sets the directory @path for the option @name. If @use_fd is set then the
 * directory is specified by a file descriptor, which is the only way to use a
 * name longer than FSCONFIG_VALUE_MAX. The overlayfs layers accept a file
 * descriptor since Linux 6.13.
 *
 * The @path has to be already unescaped.
 *
 * Returns 0 on success, negative errno on error.
 */
int mnt_fsconfig_set_dir(struct libmnt_context *cxt,
			 const struct libmnt_hookset *hs,
			 int fd, const char *name, const char *path,
			 int use_fd)
{
	int rc, dfd, errsv;

	if (!use_fd) {
		DBG_OBJ(HOOK, hs, ul_debug("  fsconfig(name=\"%s\" value=\"%s\")",
					name, path));

		rc = fsconfig(fd, FSCONFIG_SET_STRING, name, path, 0);
		hookset_set_syscall_status(cxt, "fsconfig", rc == 0);
		return rc == 0 ? 0 : -errno;
	}

	/* Note that the path is resolved by libmount here rather than by the
	 * kernel. For unprivileged mounts we refuse symlinks, the same way as
	 * for the other paths libmount opens on behalf of the user. */
	if (mnt_context_is_restricted(cxt))
		dfd = ul_open_no_symlinks(path, O_PATH | O_DIRECTORY | O_CLOEXEC, 0);
	else
		dfd = open(path, O_PATH | O_DIRECTORY | O_CLOEXEC);

	if (dfd < 0) {
		errsv = errno;

		/* The path is resolved by libmount, so there is no syscall
		 * status from the kernel to report the failure. Note that
		 * this also resets the messages. */
		hookset_set_syscall_status(cxt, "open", 0);

		/* There is no kernel message either. Without our own message
		 * mnt_context_get_mount_excode() falls back to the generic
		 * errno messages, which talk about the mount source rather
		 * than about the directory we cannot open. */
		errno = errsv;
		/* TRANSLATORS: Do not translate "e ". It is a message
		 * classifier. The arguments are a mount option name and its
		 * value, for example "lowerdir+=/path/to/dir". */
		mnt_context_sprintf_mesg(cxt, _("e %s=%s: %m"), name, path);

		DBG_OBJ(HOOK, hs, ul_debug("  failed to open '%s' [errno=%d]",
					path, errsv));
		errno = errsv;
		return -errsv;
	}

	DBG_OBJ(HOOK, hs, ul_debug("  fsconfig(name=\"%s\" fd=%d [%s])",
				name, dfd, path));

	rc = fsconfig(fd, FSCONFIG_SET_FD, name, NULL, dfd);
	hookset_set_syscall_status(cxt, "fsconfig", rc == 0);

	errsv = errno;
	close(dfd);		/* keep errno from fsconfig() */
	errno = errsv;

	return rc == 0 ? 0 : -errsv;
}

static int configure_superblock(struct libmnt_context *cxt,
				const struct libmnt_hookset *hs,
				int fd, int force_rwro)
{
	struct libmnt_optlist *ol;
	struct libmnt_iter itr;
	struct libmnt_opt *opt;
	const char *type;
	int rc = 0, has_rwro = 0;

	DBG_OBJ(HOOK, hs, ul_debug(" config FS"));

	ol = mnt_context_get_optlist(cxt);
	if (!ol)
		return -ENOMEM;

	type = mnt_context_get_mounttype(cxt);

	mnt_reset_iter(&itr, MNT_ITER_FORWARD);

	while (mnt_optlist_next_opt(ol, &itr, &opt) == 0) {
		const char *name = mnt_opt_get_name(opt);
		const char *value = mnt_opt_get_value(opt);
		const struct libmnt_optmap *ent = mnt_opt_get_mapent(opt);
		const int is_linux = ent && mnt_opt_get_map(opt) == cxt->map_linux;

		if (is_linux && ent->id == MS_RDONLY) {
			/* ignore if specified as "ro=vfs" */
			if (mnt_opt_value_with(opt, "vfs")
			    && !mnt_opt_value_with(opt, "fs"))
				continue;
			/* Use ro/rw for superblock (for backward compatibility) */
			value = NULL;
			has_rwro = 1;

		} else if (is_linux && ent->mask & MNT_SUPERBLOCK) {
			/* Use some old MS_* (VFS) flags as superblock flags */
			;

		} else if (!name || mnt_opt_get_map(opt) || mnt_opt_is_external(opt))
			/* Ignore VFS flags, userspace and external options */
			continue;

		if (!value && mnt_opt_is_sepnodata(opt))
			value = "";	/* force use the value as string */

		/* overlayfs layer directories are not limited by the maximum
		 * size of the fsconfig() value, see overlayfs.c */
		rc = mnt_overlay_set_option(cxt, hs, fd, type, name, value);
		if (rc < 0)
			goto done;
		if (rc > 0) {
			rc = 0;
			continue;	/* already set */
		}

		rc = fsconfig_set_value(cxt, hs, fd, name, value);
		if (rc != 0)
			goto done;
	}

	if (force_rwro && !has_rwro)
		rc = fsconfig_set_value(cxt, hs, fd, "rw", NULL);

done:
	DBG_OBJ(HOOK, hs, ul_debug(" config done [rc=%d]", rc));
	return rc != 0 && errno ? -errno : rc;
}

static int create_superblock(struct libmnt_context *cxt,
		const struct libmnt_hookset *hs, int fd)
{
	int rc = 0;

	DBG_OBJ(HOOK, hs, ul_debug(" create FS %s",
			mnt_context_is_exclusive(cxt) ? "excl" : ""));
	errno = 0;

	if (mnt_context_is_exclusive(cxt))
		rc = fsconfig(fd, FSCONFIG_CMD_CREATE_EXCL, NULL, NULL, 0);
	else
		rc = fsconfig(fd, FSCONFIG_CMD_CREATE, NULL, NULL, 0);

	hookset_set_syscall_status(cxt, "fsconfig", rc == 0);

	DBG_OBJ(HOOK, hs, ul_debug(" create done [rc=%d]", rc));
	return rc != 0 && errno ? -errno : rc;
}

static int open_fs_configuration_context(struct libmnt_context *cxt,
					 struct libmnt_sysapi *api,
					 const char *type)
{
	if (!type)
		return -EINVAL;

	DBG(HOOK, ul_debug(" fsopen(%s)", type));

	api->fd_fs = fsopen(type, FSOPEN_CLOEXEC);
	hookset_set_syscall_status(cxt, "fsopen", api->fd_fs >= 0);
	if (api->fd_fs < 0)
		return -errno;
	api->is_new_fs = 1;
	return api->fd_fs;
}

static int hook_create_mount(struct libmnt_context *cxt,
			const struct libmnt_hookset *hs,
			void *data __attribute__((__unused__)))
{
	struct libmnt_sysapi *api;
	const char *src;
	int rc = 0;

	assert(cxt);

	if (mnt_context_helper_executed(cxt))
		return 0;

	assert(cxt->fs);

	api = get_sysapi(cxt);
	assert(api);

	if (api->fd_fs < 0) {
		const char *type = mnt_context_get_mounttype(cxt);

		rc = open_fs_configuration_context(cxt, api, type);
		if (rc < 0) {
			rc = api->fd_fs;
			goto done;
		}
	}

	src = mnt_fs_get_srcpath(cxt->fs);
	if (!src)
		return -EINVAL;

	DBG_OBJ(HOOK, hs, ul_debug("init FS"));

	rc = fsconfig(api->fd_fs, FSCONFIG_SET_STRING, "source", src, 0);
	hookset_set_syscall_status(cxt, "fsconfig", rc == 0);

	if (!rc)
		rc = configure_superblock(cxt, hs, api->fd_fs, 0);
	if (!rc)
		rc = create_superblock(cxt, hs, api->fd_fs);

	if (!rc) {
		int fd = fsmount(api->fd_fs, FSMOUNT_CLOEXEC, 0);
		hookset_set_syscall_status(cxt, "fsmount", fd >= 0);

		if (fd >= 0 && api->subdir) {
			/*
			 * Subdir for Linux >= 6.15, see hook_subdir.c for
			 * more details.
			 *
			 * Use mnt_open_tree() to safely resolve the subdir
			 * path within the detached tree (no symlink following,
			 * no escape via ".."), then clone with open_tree().
			 */
			DBG_OBJ(HOOK, hs, ul_debug("opening subdir (detached) '%s'", api->subdir));
			int sub_fd = mnt_open_tree(fd, api->subdir,
					AT_NO_AUTOMOUNT |
					AT_RECURSIVE | OPEN_TREE_CLOEXEC |
					OPEN_TREE_CLONE,
					RESOLVE_NO_SYMLINKS | RESOLVE_BENEATH);
			hookset_set_syscall_status(cxt, "open_tree", sub_fd >= 0);
			close(fd);
			fd = sub_fd;
		}

		if (fd < 0)
			rc = -errno;
		api->fd_tree = fd;
	}

	if (rc)
		/* cleanup after fail (libmount may only try the FS type) */
		close_sysapi_fds(api);

	/* Read the IDs of the new mount while it's still detached, they are
	 * used to verify the target after move_mount(), see
	 * mnt_context_finalize_target() which also stores them to utab. */
	if (!rc && cxt->fs)
		mnt_fs_fetch_ids(cxt->fs, api->fd_tree);

done:
	DBG_OBJ(HOOK, hs, ul_debug("create FS done [rc=%d, id=%d, uniq=%" PRIu64 "]",
				rc, cxt->fs ? cxt->fs->id : -1,
				cxt->fs ? cxt->fs->uniq_id : (uint64_t) 0));
	return rc;
}

static int hook_reconfigure_mount(struct libmnt_context *cxt,
			const struct libmnt_hookset *hs,
			void *data __attribute__((__unused__)))
{
	struct libmnt_sysapi *api;
	int rc = 0;

	assert(cxt);

	if (mnt_context_helper_executed(cxt))
		return 0;

	api = get_sysapi(cxt);
	assert(api);
	assert(api->fd_tree >= 0);

	if (api->fd_fs < 0) {
		api->fd_fs = fspick(api->fd_tree, "", FSPICK_CLOEXEC |
						      FSPICK_EMPTY_PATH |
						      FSPICK_NO_AUTOMOUNT);
		hookset_set_syscall_status(cxt, "fspick", api->fd_fs >= 0);
		if (api->fd_fs < 0)
			return -errno;
	}

	rc = configure_superblock(cxt, hs, api->fd_fs, 1);
	if (!rc) {
		DBG_OBJ(HOOK, hs, ul_debug("reconfigure FS"));
		rc = fsconfig(api->fd_fs, FSCONFIG_CMD_RECONFIGURE, NULL, NULL, 0);
		hookset_set_syscall_status(cxt, "fsconfig", rc == 0);
	}

	DBG_OBJ(HOOK, hs, ul_debug("reconf FS done [rc=%d]", rc));
	return rc;
}

static int set_vfsflags(struct libmnt_context *cxt,
			const struct libmnt_hookset *hs,
			uint64_t set, uint64_t clr, int recursive)
{
	struct libmnt_sysapi *api;
	struct mount_attr attr = { .attr_clr = 0 };
	unsigned int callflags = AT_EMPTY_PATH;
	int rc;

	api = get_sysapi(cxt);
	assert(api);

	/* fallback only; necessary when init_sysapi() during preparation
	 * cannot open the tree -- for example when we call /sbin/mount.<type> */
	if (api->fd_tree < 0 && mnt_fs_get_target(cxt->fs)) {
		rc = api->fd_tree = mnt_context_open_tree(cxt, NULL, (unsigned long) -1);
		if (rc < 0)
			return rc;
		rc = 0;
	}

	if (recursive)
		callflags |= AT_RECURSIVE;

	DBG_OBJ(HOOK, hs, ul_debug(
			"mount_setattr(set=0x%08" PRIx64" clr=0x%08" PRIx64")", set, clr));
	attr.attr_set = set;
	attr.attr_clr = clr;

	errno = 0;
	rc = mount_setattr(api->fd_tree, "", callflags, &attr, sizeof(attr));
	hookset_set_syscall_status(cxt, "mount_setattr", rc == 0);

	if (rc && errno == EINVAL)
		return -MNT_ERR_APPLYFLAGS;

	return rc == 0 ? 0 : -errno;
}

static int hook_set_vfsflags(struct libmnt_context *cxt,
			const struct libmnt_hookset *hs,
			void *data __attribute__((__unused__)))
{
	struct libmnt_optlist *ol;
	uint64_t set = 0, clr = 0;
	int rc = 0;

	if (mnt_context_helper_executed(cxt))
		return 0;

	DBG_OBJ(HOOK, hs, ul_debug("setting VFS flags"));

	ol = mnt_context_get_optlist(cxt);
	if (!ol)
		return -ENOMEM;

	/* normal flags */
	rc = mnt_optlist_get_attrs(ol, &set, &clr, MNT_OL_NOREC);
	if (!rc && (set || clr))
		rc = set_vfsflags(cxt, hs, set, clr, 0);

	/* recursive flags */
	set = clr = 0;
	if (!rc)
		rc = mnt_optlist_get_attrs(ol, &set, &clr, MNT_OL_REC);
	if (!rc && (set || clr))
		rc = set_vfsflags(cxt, hs, set, clr, 1);

	return rc;
}

static int hook_set_propagation(struct libmnt_context *cxt,
			const struct libmnt_hookset *hs,
			void *data __attribute__((__unused__)))
{
	struct libmnt_sysapi *api;
	struct libmnt_optlist *ol;
	struct libmnt_iter itr;
	struct libmnt_opt *opt;
	int rc = 0;

	DBG_OBJ(HOOK, hs, ul_debug("setting propagation"));

	ol = mnt_context_get_optlist(cxt);
	if (!ol)
		return -ENOMEM;

	api = get_sysapi(cxt);
	assert(api);

	/* fallback only; necessary when init_sysapi() during preparation
	 * cannot open the tree -- for example when we call /sbin/mount.<type> */
	if (api->fd_tree < 0 && mnt_fs_get_target(cxt->fs)) {
		rc = api->fd_tree = mnt_context_open_tree(cxt, NULL, (unsigned long) -1);
		if (rc < 0)
			goto done;
		rc = 0;
	}

	mnt_reset_iter(&itr, MNT_ITER_FORWARD);

	while (mnt_optlist_next_opt(ol, &itr, &opt) == 0) {
		const struct libmnt_optmap *map = mnt_opt_get_map(opt);
		const struct libmnt_optmap *ent = mnt_opt_get_mapent(opt);
		struct mount_attr attr = { .attr_clr = 0 };
		unsigned int flgs = AT_EMPTY_PATH;

		if (cxt->map_linux != map)
			continue;
		if (mnt_opt_is_external(opt))
			continue;
		if (!ent || !ent->id || !(ent->id & MS_PROPAGATION))
			continue;

		attr.propagation = ent->id & MS_PROPAGATION;
		if (ent->id & MS_REC)
			flgs |= AT_RECURSIVE;

		DBG_OBJ(HOOK, hs, ul_debug(
			"mount_setattr(propagation=0x%08" PRIx64")",
			(uint64_t) attr.propagation));

		rc = mount_setattr(api->fd_tree, "", flgs, &attr, sizeof(attr));
		hookset_set_syscall_status(cxt, "mount_setattr", rc == 0);

		if (rc && errno == EINVAL)
			return -MNT_ERR_APPLYFLAGS;
		if (rc != 0)
			break;
	}
done:
	return rc == 0 ? 0 : -errno;
}

static int hook_attach_target(struct libmnt_context *cxt,
		const struct libmnt_hookset *hs,
		void *data __attribute__((__unused__)))
{
	struct libmnt_sysapi *api;
	struct libmnt_optlist *ol;
	unsigned int flags;
	const char *target;
	int rc = 0;

	if (mnt_context_helper_executed(cxt))
		return 0;

	target = mnt_fs_get_target(cxt->fs);
	if (!target)
		return -EINVAL;

	api = get_sysapi(cxt);
	assert(api);
	assert(api->fd_tree >= 0);

	DBG_OBJ(HOOK, hs, ul_debug("move_mount(to=%s)", target));

	/* umount old target if we created a clone */
	if (cxt->force_clone
	    && !api->is_new_fs
	    && !mnt_optlist_is_bind(cxt->optlist)) {

		DBG_OBJ(HOOK, hs, ul_debug("remove expired target"));
		umount2(target, MNT_DETACH);
	}

	flags = MOVE_MOUNT_F_EMPTY_PATH;
	if (mnt_context_is_beneath(cxt))
		flags |= MOVE_MOUNT_BENEATH;

	/* fd_target is open in restricted mode (see prepare_target()) */
	if (mnt_context_target_fd_required(cxt)) {
		int fd = mnt_context_get_target_fd(cxt);

		if (fd < 0)
			return -errno;
		flags |= MOVE_MOUNT_T_EMPTY_PATH;
		rc = move_mount(api->fd_tree, "", fd, "", flags);
	} else
		rc = move_mount(api->fd_tree, "", AT_FDCWD, target, flags);

	hookset_set_syscall_status(cxt, "move_mount", rc == 0);

	if (rc != 0)
		return -errno;

	ol = mnt_context_get_optlist(cxt);
	if (ol && mnt_optlist_is_move(ol))
		mnt_fs_mark_moved(cxt->fs);
	else
		mnt_fs_mark_attached(cxt->fs);

	/* re-open to point to the mounted filesystem root; the function
	 * already returns a negative error code, for example -EPERM when
	 * the mount does not match the pinned target */
	return mnt_context_finalize_target(cxt);
}

static inline int fsopen_is_supported(void)
{
	int dummy, rc = 1;

	errno = 0;
	dummy = fsopen(NULL, FSOPEN_CLOEXEC);

	if (errno == ENOSYS)
		rc = 0;
	if (dummy >= 0)
		close(dummy);
	return rc;
}

static inline int mount_setattr_is_supported(void)
{
	int rc;

	errno = 0;
	rc = mount_setattr(-1, NULL, 0, NULL, 0);
	return !(rc == -1 && errno == ENOSYS);
}

/*
 * open_tree() and fsopen()
 */
static int init_sysapi(struct libmnt_context *cxt,
		       const struct libmnt_hookset *hs,
		       unsigned long flags)
{
	struct libmnt_sysapi *api;
	const char *path = NULL;

	assert(cxt);
	assert(hs);

	DBG_OBJ(HOOK, hs, ul_debug("initialize API fds"));

	/* A) tree based operation -- the tree is mount point */
	if ((flags & MS_REMOUNT)
	    || mnt_context_propagation_only(cxt)) {
		DBG_OBJ(HOOK, hs, ul_debug(" REMOUNT/propagation"));
		path = mnt_fs_get_target(cxt->fs);
		if (!path)
			return -EINVAL;

	/* B) tree based operation -- the tree is mount source */
	} else if ((flags & MS_BIND)
	    || (flags & MS_MOVE)) {
		DBG_OBJ(HOOK, hs, ul_debug(" BIND/MOVE"));
		path = mnt_fs_get_srcpath(cxt->fs);
		if (!path)
			return -EINVAL;
	}

	api = new_hookset_data(cxt, hs);
	if (!api)
		return -ENOMEM;

	if (path) {
		api->fd_tree = mnt_context_open_tree(cxt, path, flags);
		if (api->fd_tree < 0)
			goto fail;

	/* C) FS based operation
	 *
	 *  Note, fstype is optional and may be specified later if mount by
	 *  list of FS types (mount -t foo,bar,ext4). In this case fsopen()
	 *  is called later in hook_create_mount(). */
	} else {
		const char *type = mnt_fs_get_fstype(cxt->fs);
		int rc = 0;

		/* fsopen() to create a superblock */
		if (cxt->helper == NULL && type && !strchr(type, ','))
			rc = open_fs_configuration_context(cxt, api,
					mnt_context_get_mounttype(cxt));

		/* dummy fsopen() to test if API is available */
		else if (!fsopen_is_supported()) {
			errno = ENOSYS;
			rc = -errno;
			hookset_set_syscall_status(cxt, "fsopen", rc == 0);
		}
		if (rc < 0)
			goto fail;
	}

	return 0;
fail:
	DBG_OBJ(HOOK, hs, ul_debug("init fs/tree failed [errno=%d %m]", errno));
	return -errno;
}

static int force_classic_mount(struct libmnt_context *cxt)
{
	const char *env = safe_getenv("LIBMOUNT_FORCE_MOUNT2");

	if (env) {
		if (strcmp(env, "always") == 0)
			return 1;
		if (strcmp(env, "never") == 0)
			return 0;
	}

	/* "auto" (default) -- try to be smart */

	/* For external /sbin/mount.<type> helpers we use the new API only for
	 * propagation setting. In this case, the usability of mount_setattr()
	 * will be verified later */
	if (cxt->helper)
		return 0;

	/*
	 * The current kernel btrfs driver does not completely implement
	 * fsconfig() as it does not work with selinux stuff.
	 *
	 * Don't use the new mount API in this situation. Let's hope this issue
	 * is temporary.
	 */
	{
		const char *type = mnt_fs_get_fstype(cxt->fs);

		if (type && strcmp(type, "btrfs") == 0 && cxt->has_selinux_opt)
			return 1;
	}

	return 0;
}


/*
 * Analyze library context and register hook to call mount-like syscalls.
 *
 * Note that this function interprets classic MS_* flags by new Linux mount FD
 * based API.
 *
 * Returns: 0 on success, <0 on error, >0 on recover-able error
 */
static int hook_prepare(struct libmnt_context *cxt,
			const struct libmnt_hookset *hs,
			void *data __attribute__((__unused__)))
{
	struct libmnt_optlist *ol;
	unsigned long flags = 0;
	uint64_t set = 0, clr = 0;
	int rc = 0;

	assert(cxt);
	assert(hs == &hookset_mount);

	if (force_classic_mount(cxt)) {
		DBG_OBJ(HOOK, hs, ul_debug("new API disabled"));
		return 0;
	}

	DBG_OBJ(HOOK, hs, ul_debug("prepare mount"));

	ol = mnt_context_get_optlist(cxt);
	if (!ol)
		return -ENOMEM;

	/* classic MS_* flags (include operations like MS_REMOUNT, etc) */
	rc = mnt_optlist_get_flags(ol, &flags, cxt->map_linux, 0);

	/* MOUNT_ATTR_* flags for mount_setattr() */
	if (!rc)
		rc = mnt_optlist_get_attrs(ol, &set, &clr, 0);

	/* open_tree() or fsopen() */
	if (!rc) {
		rc = init_sysapi(cxt, hs, flags);
		if (rc && cxt->syscall_status == -ENOSYS)
			goto enosys;
	}

	/* check mutually exclusive operations */
	if (!rc && (flags & MS_BIND) && (flags & MS_MOVE))
		return -EINVAL;
	if (!rc && (flags & MS_MOVE) && (flags & MS_REMOUNT))
		return -EINVAL;

	/* classic remount (note -oremount,bind,ro is not superblock reconfiguration) */
	if (!rc
	    && cxt->helper == NULL
	    && (flags & MS_REMOUNT)
	    && !(flags & MS_BIND))
		rc = mnt_context_append_hook(cxt, hs, MNT_STAGE_MOUNT, NULL,
					hook_reconfigure_mount);

	/* create a new FS instance */
	else if (!rc
	    && cxt->helper == NULL
	    && !(flags & MS_BIND)
	    && !(flags & MS_MOVE)
	    && !(flags & MS_REMOUNT)
	    && !mnt_context_propagation_only(cxt))
		rc = mnt_context_append_hook(cxt, hs, MNT_STAGE_MOUNT, NULL,
					hook_create_mount);

	/* call mount_setattr() */
	if (!rc
	    && cxt->helper == NULL
	    && (set != 0 || clr != 0 || (flags & MS_REMOUNT))) {
		/*
		 * mount_setattr() supported, but not usable for remount
		 * https://github.com/torvalds/linux/commit/dd8b477f9a3d8edb136207acb3652e1a34a661b7
		 */
		if (get_linux_version() < KERNEL_VERSION(5, 14, 0))
			goto enosys;

		if (!mount_setattr_is_supported())
			goto enosys;

		rc = mnt_context_append_hook(cxt, hs, MNT_STAGE_MOUNT, NULL,
					hook_set_vfsflags);
	}

	/* call move_mount() to attach target */
	if (!rc
	    && cxt->helper == NULL
	    && (cxt->force_clone ||
			(!(flags & MS_REMOUNT) && !mnt_context_propagation_only(cxt))))
		rc = mnt_context_append_hook(cxt, hs, MNT_STAGE_MOUNT_POST, NULL,
					hook_attach_target);

	/* set propagation (has to be attached to VFS) */
	if (!rc && mnt_optlist_get_propagation(ol)) {
		if (!mount_setattr_is_supported())
			goto enosys;

		rc = mnt_context_append_hook(cxt, hs, MNT_STAGE_MOUNT_POST, NULL,
					hook_set_propagation);
	}

	DBG_OBJ(HOOK, hs, ul_debug("prepare mount done [rc=%d]", rc));
	return rc;

enosys:
	/* we need to recover from this error, so hook_mount_legacy.c
	 * can try to continue */
	DBG_OBJ(HOOK, hs, ul_debug("failed to init new API"));
	mnt_context_syscall_reset_status(cxt);
	hookset_deinit(cxt, hs);
	return 1;
}

const struct libmnt_hookset hookset_mount =
{
	.name = "__mount",

	.firststage = MNT_STAGE_PREP,
	.firstcall = hook_prepare,

	.deinit = hookset_deinit
};
#endif /* USE_LIBMOUNT_MOUNTFD_SUPPORT */
