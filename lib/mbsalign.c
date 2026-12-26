/*
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *
 * Align/Truncate a string in a given screen width
 * Copyright (C) 2009-2010 Free Software Foundation, Inc.
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU Lesser General Public License as published by the
 * Free Software Foundation, either version 2.1 of the License, or (at your
 * option) any later version.
 *
 * Written by Pádraig Brady.
 */
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdbool.h>
#include <limits.h>
#include <ctype.h>

#include "c.h"
#include "cctype.h"
#include "mbsalign.h"
#include "nls.h"
#include "strutils.h"
#include "widechar.h"

/*
 * Bytes that all the functions below copy verbatim and count as one cell.
 * Backslash is excluded, it may start a "\x" sequence that is re-encoded.
 *
 * Scanning for runs of these is only correct when UL_MBS_ASCII_SAFE is set,
 * otherwise a byte below 0x80 may be a trail byte of a multibyte character.
 */
static inline int is_plain_ascii(unsigned char c)
{
	return c_isascii(c) && isprint(c) && c != '\\';
}

/* Return the byte after a complete ANSI escape sequence, or NULL. */
static const char *skip_ansi_escape(const char *p, const char *end)
{
	const char *q;

	if (p >= end || (unsigned char) *p != '\033' || p + 1 >= end)
		return NULL;

	q = p + 1;
	if (*q == '[') {
		q++;
		/* CSI parameter bytes (0x30-0x3f) are followed by intermediate
		 * bytes (0x20-0x2f) and a final byte (0x40-0x7e). None of them
		 * occupies a cell.
		 */
		while (q < end && (unsigned char) *q >= 0x30
				&& (unsigned char) *q <= 0x3f)
			q++;
		while (q < end && (unsigned char) *q >= 0x20
				&& (unsigned char) *q <= 0x2f)
			q++;
		if (q < end && (unsigned char) *q >= 0x40
				&& (unsigned char) *q <= 0x7e)
			return q + 1;
	} else if (*q == ']') {
		/* OSC payload is terminated by BEL or ST (ESC '\\'), any other
		 * ESC means that the sequence is not complete.
		 */
		for (q++; q < end && *q; q++) {
			if (*q == '\a')
				return q + 1;
			if (*q == '\033')
				return q + 1 < end && q[1] == '\\' ? q + 2 : NULL;
		}
	} else if (*q && strchr("()*+", *q) && q + 1 < end)
		return q + 2;

	return NULL;
}

/*
 * Evaluates the UL_MBS_* flags for the current locale. Not inlined on
 * purpose: it is the only thing in mbsalign.h that would need nls.h, and
 * nls.h has to be included after UL_TEXTDOMAIN_EXPLICIT in the libraries.
 */
int ul_mbs_locale_flags(void)
{
	return ul_locale_is_ascii_safe() ? UL_MBS_ASCII_SAFE : 0;
}

/*
 * Counts number of cells in multibyte string. All control and
 * non-printable chars are ignored.
 *
 * Returns: number of cells.
 */
size_t mbs_nwidth(const char *buf, size_t bufsz, int flags)
{
	const char *p = buf, *last = buf;
	size_t width = 0;

#ifdef HAVE_WIDECHAR
	mbstate_t st;
	memset(&st, 0, sizeof(st));
#endif
	if (p && *p && bufsz)
		last = p + (bufsz - 1);

	while (p && *p && p <= last) {
		if (*p == '\033') {
			const char *e = skip_ansi_escape(p, last + 1);

			p = e ? e : p + 1;
			continue;
		}
		if (iscntrl((unsigned char) *p)) {
			p++;
			continue;
		}
		/* count a run of plain ASCII without decoding it */
		if ((flags & UL_MBS_ASCII_SAFE) && is_plain_ascii(*p)) {
			size_t len = 1;

			while (p + len <= last && is_plain_ascii(p[len]))
				len++;
			width += len;
			p += len;
			continue;
		}
#ifdef HAVE_WIDECHAR
		wchar_t wc;
		size_t len = mbrtowc(&wc, p, last + 1 - p, &st);

		if (len == 0)
			break;
		if (len == (size_t) -1 || len == (size_t) -2) {
			memset(&st, 0, sizeof(st));
			len = 1;
		} else if (iswprint(wc)) {
			int x = wcwidth(wc);
			if (x > 0)
				width += x;
		}
		p += len;
#else
		if (isprint((unsigned char) *p))
			width++;
		p++;
#endif
	}

	return width;
}

size_t mbs_width(const char *s, int flags)
{
	if (!s || !*s)
		return 0;
	return mbs_nwidth(s, strlen(s), flags);
}

/*
 * Counts number of cells in multibyte string. For all control and
 * non-printable chars is the result width enlarged to store \x?? hex
 * sequence. See mbs_safe_encode().
 *
 * Returns: number of cells, @sz returns number of bytes.
 */
size_t mbs_safe_nwidth(const char *buf, size_t bufsz, size_t *sz, int flags)
{
	const char *p = buf, *last = buf;
	size_t width = 0, bytes = 0;

#ifdef HAVE_WIDECHAR
	mbstate_t st;
	memset(&st, 0, sizeof(st));
#endif
	if (p && *p && bufsz)
		last = p + (bufsz - 1);

	while (p && *p && p <= last) {
		/* count a run of plain ASCII without decoding it */
		if ((flags & UL_MBS_ASCII_SAFE) && is_plain_ascii(*p)) {
			size_t len = 1;

			while (p + len <= last && is_plain_ascii(p[len]))
				len++;
			width += len, bytes += len;
			p += len;
			continue;
		}

		if ((p < last && *p == '\\' && *(p + 1) == 'x')
		    || iscntrl((unsigned char) *p)) {
			width += 4, bytes += 4;		/* *p encoded to \x?? */
			p++;
		}
#ifdef HAVE_WIDECHAR
		else {
			wchar_t wc;
			size_t len = mbrtowc(&wc, p, last + 1 - p, &st);

			if (len == 0)
				break;

			if (len == (size_t) -1 || len == (size_t) -2) {
				memset(&st, 0, sizeof(st));
				len = 1;
				if (isprint((unsigned char) *p))
					width += 1, bytes += 1;
				else
					width += 4, bytes += 4;

			} else if (!iswprint(wc)) {
				width += len * 4;	/* hex encode whole sequence */
				bytes += len * 4;
			} else {
				width += wcwidth(wc);	/* number of cells */
				bytes += len;		/* number of bytes */
			}
			p += len;
		}
#else
		else if (!isprint((unsigned char) *p)) {
			width += 4, bytes += 4;		/* *p encoded to \x?? */
			p++;
		} else {
			width++, bytes++;
			p++;
		}
#endif
	}

	if (sz)
		*sz = bytes;
	return width;
}

size_t mbs_safe_width(const char *s, int flags)
{
	if (!s || !*s)
		return 0;
	return mbs_safe_nwidth(s, strlen(s), NULL, flags);
}

/*
 * Copy @s to @buf and replace control and non-printable chars with
 * \x?? hex sequence. The @width returns number of cells. The @safechars
 * are not encoded.
 *
 * The @buf has to be big enough to store mbs_safe_encode_size(strlen(s)))
 * bytes.
 */
char *mbs_safe_encode_to_buffer(const char *s, size_t *width, char *buf, size_t bufsiz, const char *safechars, int flags)
{
	const char *p = s;
	char *r;
	int rsz;
	size_t sz = s ? strlen(s) : 0;

#ifdef HAVE_WIDECHAR
	mbstate_t st;
	memset(&st, 0, sizeof(st));
#endif
	if (!sz || !buf || !bufsiz)
		return NULL;

	r = buf;
	rsz = (int) bufsiz;
	*width = 0;

	while (p && *p) {
		/*
		 * Copy a run of plain ASCII by one memcpy(). Note that
		 * @safechars are copied verbatim too, but they do not count
		 * as cells, so they have to stay out of the run.
		 */
		if ((flags & UL_MBS_ASCII_SAFE) && is_plain_ascii(*p)
		    && !(safechars && strchr(safechars, *p))) {
			size_t len = 1;

			while (is_plain_ascii(p[len])
			       && !(safechars && strchr(safechars, p[len])))
				len++;

			if (rsz < (int) len + 1)
				len = rsz > 1 ? (size_t) rsz - 1 : 0;
			if (!len)
				break;

			memcpy(r, p, len);
			r += len;
			rsz -= len;
			*width += len;
			p += len;
			continue;
		}

		if (safechars && strchr(safechars, *p)) {
			if (rsz < 2)
				break;
			*r++ = *p++;
			rsz--;
			continue;
		}

		if ((*p == '\\' && *(p + 1) == 'x')
		    || iscntrl((unsigned char) *p)) {
			if (rsz < 5)
				break;
			snprintf(r, rsz, "\\x%02x", (unsigned char) *p);
			r += 4;
			rsz -= 4;
			*width += 4;
			p++;
		}
#ifdef HAVE_WIDECHAR
		else {
			wchar_t wc;
			size_t len = mbrtowc(&wc, p, sz - (p - s), &st);

			if (len == 0)
				break;		/* end of string */

			if (len == (size_t) -1 || len == (size_t) -2) {
				memset(&st, 0, sizeof(st));
				len = 1;
				/*
				 * Not valid multibyte sequence -- maybe it's
				 * printable char according to the current locales.
				 */
				if (!isprint((unsigned char) *p)) {
					if (rsz < 5)
						break;
					snprintf(r, rsz, "\\x%02x", (unsigned char) *p);
					r += 4;
					rsz -= 4;
					*width += 4;
				} else {
					if (rsz < 2)
						break;
					(*width)++;
					*r++ = *p;
					rsz--;
				}
			} else if (!iswprint(wc)) {
				size_t i;
				for (i = 0; i < len; i++) {
					if (rsz < 5)
						break;
					snprintf(r, rsz, "\\x%02x", (unsigned char) p[i]);
					r += 4;
					rsz -= 4;
					*width += 4;
				}
				if (i < len)
					break;
			} else {
				if (rsz < (int)len + 1)
					break;
				memcpy(r, p, len);
				r += len;
				rsz -= len;
				*width += wcwidth(wc);
			}
			p += len;
		}
#else
		else if (!isprint((unsigned char) *p)) {
			if (rsz < 5)
				break;
			snprintf(r, rsz, "\\x%02x", (unsigned char) *p);
			p++;
			r += 4;
			rsz -= 4;
			*width += 4;
		} else {
			if (rsz < 2)
				break;
			*r++ = *p++;
			rsz--;
			(*width)++;
		}
#endif
	}

	*r = '\0';
	return buf;
}

/*
 * Copy @s to @buf and replace broken sequences to \x?? hex sequence. The
 * @width returns number of cells. The @safechars are not encoded.
 *
 * The @buf has to be big enough to store mbs_safe_encode_size(strlen(s)))
 * bytes.
 */
char *mbs_invalid_encode_to_buffer(const char *s, size_t *width, char *buf, size_t bufsiz, int flags)
{
	const char *p = s;
	char *r;
	int rsz;
	size_t sz = s ? strlen(s) : 0;

#ifdef HAVE_WIDECHAR
	mbstate_t st;
	memset(&st, 0, sizeof(st));
#endif
	if (!sz || !buf || !bufsiz)
		return NULL;

	r = buf;
	rsz = (int) bufsiz;
	*width = 0;

	while (p && *p) {
		/* copy a run of plain ASCII without decoding it */
		if ((flags & UL_MBS_ASCII_SAFE) && is_plain_ascii(*p)) {
			size_t rlen = 1;

			while (is_plain_ascii(p[rlen]))
				rlen++;

			if (rsz < (int) rlen + 1)
				rlen = rsz > 1 ? (size_t) rsz - 1 : 0;
			if (!rlen)
				break;

			r = mempcpy(r, p, rlen);
			rsz -= rlen;
			*width += rlen;
			p += rlen;
			continue;
		}
#ifdef HAVE_WIDECHAR
		wchar_t wc;
		size_t len = mbrtowc(&wc, p, sz - (p - s), &st);
#else
		size_t len = 1;
#endif

		if (len == 0)
			break;		/* end of string */

		if (len == (size_t) -1 || len == (size_t) -2) {
			memset(&st, 0, sizeof(st));
			len = 1;
			/*
			 * Not valid multibyte sequence -- maybe it's
			 * printable char according to the current locales.
			 */
			if (!isprint((unsigned char) *p)) {
				if (rsz < 5)
					break;
				snprintf(r, rsz, "\\x%02x", (unsigned char) *p);
				r += 4;
				rsz -= 4;
				*width += 4;
			} else {
				if (rsz < 2)
					break;
				(*width)++;
				*r++ = *p;
				rsz--;
			}
		} else if (*p == '\\' && *(p + 1) == 'x') {
			if (rsz < 5)
				break;
			snprintf(r, rsz, "\\x%02x", (unsigned char) *p);
			r += 4;
			rsz -= 4;
			*width += 4;
		} else {
			if (rsz < (int)len + 1)
				break;
			r = mempcpy(r, p, len);
			rsz -= len;
			*width += wcwidth(wc);
		}
		p += len;
	}

	*r = '\0';
	return buf;
}

/*
 * Guess size
 */
size_t mbs_safe_encode_size(size_t bytes)
{
	return (bytes * 4) + 1;
}

/*
 * Count size of the original string in bytes (count \x?? as one byte)
 */
size_t mbs_safe_decode_size(const char *p)
{
	size_t bytes = 0;

	while (p && *p) {
		if (*p == '\\' && *(p + 1) == 'x' &&
		    isxdigit(*(p + 2)) && isxdigit(*(p + 3)))
			p += 4;
		else
			p++;
		bytes++;
	}
	return bytes;
}

/*
 * Returns allocated string where all control and non-printable chars are
 * replaced with \x?? hex sequence.
 */
char *mbs_safe_encode(const char *s, size_t *width, int flags)
{
	size_t sz = s ? strlen(s) : 0;
	size_t bufsz;
	char *buf, *ret = NULL;

	if (!sz)
		return NULL;
	bufsz = mbs_safe_encode_size(sz);
	buf = malloc(bufsz);
	if (buf)
		ret = mbs_safe_encode_to_buffer(s, width, buf, bufsz, NULL, flags);
	if (!ret)
		free(buf);
	return ret;
}

/*
 * Returns allocated string where all broken widechars chars are
 * replaced with \x?? hex sequence.
 */
char *mbs_invalid_encode(const char *s, size_t *width, int flags)
{
	size_t sz = s ? strlen(s) : 0;
	size_t bufsz;
	char *buf, *ret = NULL;

	if (!sz)
		return NULL;
	bufsz = mbs_safe_encode_size(sz);
	buf = malloc(bufsz);
	if (buf)
		ret = mbs_invalid_encode_to_buffer(s, width, buf, bufsz, flags);
	if (!ret)
		free(buf);
	return ret;
}

#ifdef HAVE_WIDECHAR

static bool
wc_ensure_printable (wchar_t *wchars)
{
  bool replaced = false;
  wchar_t *wc = wchars;
  while (*wc)
    {
      if (!iswprint ((wint_t) *wc))
        {
          *wc = 0xFFFD; /* L'\uFFFD' (replacement char) */
          replaced = true;
        }
      wc++;
    }
  return replaced;
}

/* Return the wchar after a complete ANSI escape sequence, or NULL. */
static wchar_t *
wc_skip_ansi_escape (wchar_t *wc)
{
  wchar_t *p = wc + 1;

  if (*wc != L'\033' || !*p)
    return NULL;

  if (*p == L'[')
    {
      p++;
      while (*p >= 0x30 && *p <= 0x3f)
        p++;
      while (*p >= 0x20 && *p <= 0x2f)
        p++;
      if (*p >= 0x40 && *p <= 0x7e)
        return p + 1;
    }
  else if (*p == L']')
    {
      /* OSC, see skip_ansi_escape() */
      for (p++; *p; p++)
        {
          if (*p == L'\a')
            return p + 1;
          if (*p == L'\033')
            return p[1] == L'\\' ? p + 2 : NULL;
        }
    }
  else if ((*p == L'(' || *p == L')' || *p == L'*' || *p == L'+') && p[1])
    return p + 2;

  return NULL;
}

/* Truncate wchar string to width cells.
 * Returns number of cells used.  */

static size_t
wc_truncate (wchar_t *wc, size_t width)
{
  size_t cells = 0;
  int next_cells = 0;

  while (*wc)
    {
      wchar_t *after_escape = wc_skip_ansi_escape (wc);
      if (after_escape)
        {
          wc = after_escape;
          continue;
        }

      next_cells = wcwidth (*wc);
      if (next_cells == -1) /* non printable */
        {
          *wc = 0xFFFD; /* L'\uFFFD' (replacement char) */
          next_cells = 1;
        }
      if (cells + next_cells > width)
        break;

      cells += next_cells;
      wc++;
    }
  *wc = L'\0';
  return cells;
}

static int
rpl_wcswidth (const wchar_t *s, size_t n)
{
  int ret = 0;

  while (n-- > 0 && *s != L'\0')
    {
      int nwidth = wcwidth (*s++);
      if (nwidth == -1)             /* non printable */
        return -1;
      if (ret > (INT_MAX - nwidth)) /* overflow */
        return -1;
      ret += nwidth;
    }

  return ret;
}
#endif /* HAVE_WIDECHAR */

/* Truncate multi-byte string to @width and returns number of
 * bytes of the new string @str, and in @width returns number
 * of cells.
 */
size_t
mbs_truncate(char *str, size_t *width)
{
	ssize_t bytes = strlen(str);
#ifdef HAVE_WIDECHAR
	ssize_t sz = mbstowcs(NULL, str, 0);
	wchar_t *wcs = NULL;

	if (sz == (ssize_t) -1)
		goto done;

	wcs = calloc(1, (sz + 1) * sizeof(wchar_t));
	if (!wcs)
		goto done;

	if (!mbstowcs(wcs, str, sz))
		goto done;
	*width = wc_truncate(wcs, *width);
	bytes = wcstombs(str, wcs, bytes);
done:
	free(wcs);
#else
	{
		const char *p = str;
		const char *end = str + bytes;
		size_t cells = 0;

		while (p < end) {
			const char *after_escape = skip_ansi_escape(p, end);

			if (after_escape) {
				p = after_escape;
				continue;
			}
			if (cells >= *width)
				break;
			p++;
			cells++;
		}
		bytes = p - str;
		*width = cells;
	}
#endif
	if (bytes >= 0)
		str[bytes] = '\0';
	return bytes;
}

/* Write N_SPACES space characters to DEST while ensuring
   nothing is written beyond DEST_END. A terminating NUL
   is always added to DEST.
   A pointer to the terminating NUL is returned.  */

static char*
mbs_align_pad (char *dest, const char* dest_end, size_t n_spaces, int padchar)
{
  for (/* nothing */; n_spaces && (dest < dest_end); n_spaces--)
    *dest++ = padchar;
  *dest = '\0';
  return dest;
}

size_t
mbsalign (const char *src, char *dest, size_t dest_size,
          size_t *width, mbs_align_t align, int flags)
{
	return mbsalign_with_padding(src, dest, dest_size, width, align, flags, ' ');
}

/* Align a string, SRC, in a field of *WIDTH columns, handling multi-byte
   characters; write the result into the DEST_SIZE-byte buffer, DEST.
   ALIGNMENT specifies whether to left- or right-justify or to center.
   If SRC requires more than *WIDTH columns, truncate it to fit.
   When centering, the number of trailing spaces may be one less than the
   number of leading spaces. The FLAGS parameter is unused at present.
   Return the length in bytes required for the final result, not counting
   the trailing NUL.  A return value of DEST_SIZE or larger means there
   wasn't enough space.  DEST will be NUL terminated in any case.
   Return (size_t) -1 upon error (invalid multi-byte sequence in SRC,
   or malloc failure), unless MBA_UNIBYTE_FALLBACK is specified.
   Update *WIDTH to indicate how many columns were used before padding.  */

size_t
mbsalign_with_padding (const char *src, char *dest, size_t dest_size,
	               size_t *width, mbs_align_t align,
#ifdef HAVE_WIDECHAR
		       int flags,
#else
		       int flags __attribute__((__unused__)),
#endif
		       int padchar)
{
  size_t ret = -1;
  size_t src_size = strlen (src) + 1;
  char *newstr = NULL;
  wchar_t *str_wc = NULL;
  const char *str_to_print = src;
  size_t n_cols = src_size - 1;
  size_t n_used_bytes = n_cols; /* Not including NUL */
  size_t n_spaces = 0, space_left;

#ifdef HAVE_WIDECHAR
  bool conversion = false;
  bool wc_enabled = false;

  /* In multi-byte locales convert to wide characters
     to allow easy truncation. Also determine number
     of screen columns used.  */
  if (MB_CUR_MAX > 1)
    {
      size_t src_chars = mbstowcs (NULL, src, 0);
      if (src_chars == (size_t) -1)
        {
          if (flags & MBA_UNIBYTE_FALLBACK)
            goto mbsalign_unibyte;
          else
            goto mbsalign_cleanup;
        }
      src_chars += 1; /* make space for NUL */
      str_wc = malloc (src_chars * sizeof (wchar_t));
      if (str_wc == NULL)
        {
          if (flags & MBA_UNIBYTE_FALLBACK)
            goto mbsalign_unibyte;
          else
            goto mbsalign_cleanup;
        }
      if (mbstowcs (str_wc, src, src_chars) != 0)
        {
          str_wc[src_chars - 1] = L'\0';
          wc_enabled = true;
          conversion = wc_ensure_printable (str_wc);
          n_cols = rpl_wcswidth (str_wc, src_chars);
        }
    }

  /* If we transformed or need to truncate the source string
     then create a modified copy of it.  */
  if (wc_enabled && (conversion || (n_cols > *width)))
    {
        if (conversion)
          {
             /* May have increased the size by converting
                \t to \uFFFD for example.  */
            src_size = wcstombs(NULL, str_wc, 0) + 1;
          }
        newstr = malloc (src_size);
        if (newstr == NULL)
        {
          if (flags & MBA_UNIBYTE_FALLBACK)
            goto mbsalign_unibyte;
          else
            goto mbsalign_cleanup;
        }
        str_to_print = newstr;
        n_cols = wc_truncate (str_wc, *width);
        n_used_bytes = wcstombs (newstr, str_wc, src_size);
    }

mbsalign_unibyte:
#endif

  if (n_cols > *width) /* Unibyte truncation required.  */
    {
      n_cols = *width;
      n_used_bytes = n_cols;
    }

  if (*width > n_cols) /* Padding required.  */
    n_spaces = *width - n_cols;

  /* indicate to caller how many cells needed (not including padding).  */
  *width = n_cols;

  /* indicate to caller how many bytes needed (not including NUL).  */
  ret = n_used_bytes + (n_spaces * 1);

  /* Write as much NUL terminated output to DEST as possible.  */
  if (dest_size != 0)
    {
      char *dest_end = dest + dest_size - 1;
      size_t start_spaces;
      size_t end_spaces;

      switch (align)
        {
        case MBS_ALIGN_CENTER:
          start_spaces = n_spaces / 2 + n_spaces % 2;
          end_spaces = n_spaces / 2;
          break;
        case MBS_ALIGN_LEFT:
          start_spaces = 0;
          end_spaces = n_spaces;
          break;
        case MBS_ALIGN_RIGHT:
          start_spaces = n_spaces;
          end_spaces = 0;
          break;
	default:
	  abort();
        }

      dest = mbs_align_pad (dest, dest_end, start_spaces, padchar);
      space_left = dest_end - dest;
      dest = mempcpy (dest, str_to_print, min (n_used_bytes, space_left));
      mbs_align_pad (dest, dest_end, end_spaces, padchar);
    }
#ifdef HAVE_WIDECHAR
mbsalign_cleanup:
#endif
  free (str_wc);
  free (newstr);

  return ret;
}
