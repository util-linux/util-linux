/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * Copyright (C) 2018 Vaclav Dolezal <vdolezal@redhat.com>
 *
 * This file is part of util-linux.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <locale.h>

#include "mbsalign.h"
#include "xalloc.h"

/* like mbs_safe_encode(), but backslash-escapes characters from @unsafe */
static char *unsafe_encode(const char *s, size_t *width, const char *unsafe)
{
	char *buf = NULL;
	size_t bufsz = 0;

	if (!s || !width || !unsafe)
		return NULL;

	bufsz = mbs_safe_encode_size(strlen(s));
	buf = xmalloc(bufsz);
	if(!mbs_safe_encode_to_buffer(s, width, buf, bufsz, NULL, unsafe)) {
		free(buf);
		return NULL;
	}

	return buf;
}

int main(int argc, char **argv)
{
	int i = 1;
	char *(*encode_fn)(const char *, size_t *) = mbs_safe_encode;
	const char *unsafe = NULL;

	setlocale(LC_ALL, "");

	if (i < argc) {
		if (!strcmp(argv[i], "--safe")) {
			i++;
			encode_fn = mbs_safe_encode;
		} else if (!strcmp(argv[i], "--invalid")) {
			i++;
			encode_fn = mbs_invalid_encode;
		} else if (!strcmp(argv[i], "--unsafe") && i + 1 < argc) {
			unsafe = argv[i + 1];
			i += 2;
		} else if (!strcmp(argv[i], "--")) {
			i++;
		}
	}

	for (; i < argc; i++) {
		size_t width;
		char *res;
		if (unsafe)
			res = unsafe_encode(argv[i], &width, unsafe);
		else
			res = encode_fn(argv[i], &width);
		printf("%zu %s\n", width, res);
		free(res);
	}

	return 0;
}
