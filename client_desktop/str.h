/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2024 - 2026  Andy Frank Schoknecht
 */

#ifndef _STR_H
#define _STR_H

#include <stddef.h>
#include <string.h>

/* Macros
 */

/* Constant defines
 */

/* Function declarations
 */

/* @dst: Destination string.
 * @dstSize: Destination string size, not length.
 * @catPos: Position at which to concatenate, overwriting everything behind.
 * @src: Source string
 *
 * Returns the amount of written bytes.
 */
size_t
stringCat(
	char         *restrict dst,
	const size_t           dstSize,
	const size_t           catPos,
	const char   *restrict src);

/* @dst: Destination string.
 * @dstSize: Destination string size, not length.
 * @src: Source string
 *
 * Returns the amount of written bytes.
 */
size_t
stringCopy(
	char         *restrict dst,
	const size_t           dstSize,
	const char   *restrict src);

/* @str: String to be converted.
 * @out: Resulting number.
 *
 * Returns the amount of read bytes.
 */
size_t
stringToUint(
	const char   *str,
	unsigned int *out);

/* Function definitions
 */

#ifdef HAWPS_IMPL

size_t
stringCat(
	char         *restrict dst,
	const size_t           dstSize,
	const size_t           catPos,
	const char   *restrict src)
{
	size_t copyLen;
	size_t srcLen;

	srcLen = strlen(src);

	copyLen = dstSize - catPos - 1;
	if (srcLen < copyLen) {
		copyLen = srcLen;
	}

	memcpy(&dst[catPos], src, copyLen);
	dst[catPos + copyLen] = '\0';

	return copyLen;
}

size_t
stringCopy(
	char         *restrict dst,
	const size_t           dstSize,
	const char   *restrict src)
{
	return stringCat(dst, dstSize, 0, src);
}

size_t
stringToUint(
	const char   *str,
	unsigned int *out)
{
	size_t i;

	*out = 0;
	for (i = 0; str[i] >= '0' && str[i] <= '9'; i++) {
		*out = *out * 10 + (str[i] - '0');
	}

	return i;
}

#endif /* HAWPS_IMPL */

#endif /* _STR_H */
