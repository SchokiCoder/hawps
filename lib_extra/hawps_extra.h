/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2024 - 2026  Andy Frank Schoknecht
 */

#ifndef _HAWPS_EXTRA_H
#define _HAWPS_EXTRA_H

#include "hawps_color.h"
#include "hawps_network.h"
#include "hawps_runtime.h"
#include "hawps_tool.h"

/* Macros
 */

/* Constant defines
 */

#define CELSIUS_TO_KELVIN 273.15

/* Types
 */

/* Function declarations
 */

bool
checkFlagArg(
	int         argc,
	char      **argv,
	const int   idx);

bool
handleFlagNumberArg(
	int           argc,
	char        **argv,
	const float   max,
	const float   min,
	int          *idx,
	float        *out);

bool
handleNumberArg(
	const char   *parent,
	const char   *arg,
	const float   max,
	const float   min,
	float        *out);

void
hawpsExtraInit(void);

/* Function definitions
 */

#ifdef HAWPS_IMPL

bool
checkFlagArg(
	int         argc,
	char      **argv,
	const int   idx)
{
	if (argc <= idx + 1) {
		fprintf(
			stderr,
			"The argument \"%s\" needs to be followed by a value\n",
			argv[idx]);
		return false;
	}

	return true;
}

bool
handleFlagNumberArg(
	int           argc,
	char        **argv,
	const float   max,
	const float   min,
	int          *idx,
	float        *out)
{
	if (!checkFlagArg(argc, argv, *idx)) {
		return false;
	}
	*idx += 1;

	return handleNumberArg(argv[*idx - 1], argv[*idx], max, min, out);
}

bool
handleNumberArg(
	const char   *parent,
	const char   *arg,
	const float   max,
	const float   min,
	float        *out)
{
	float val;

	if (NULL == arg) {
		fprintf(
			stderr,
			"The argument \"%s\" needs to be followed by a value\n",
			parent);
		return false;
	}

	errno = 0;
	val = strtof(arg, NULL);
	if (errno != 0) {
		fprintf(
			stderr,
			"The value for \"%s\" is malformed\n",
			parent);
		return false;
	}

	if (min > val) {
		fprintf(
			stderr,
			"The value for \"%s\" must be at least %f\n",
			parent,
			min);
			return false;
	}
	if (max < val) {
		fprintf(
			stderr,
			"The value for \"%s\" must be at most %f\n",
			parent,
			max);
			return false;
	}

	*out = val;
	return true;
}

void
hawpsExtraInit(void)
{
	glowcolorInit();

	netLog = stdout;
}

#endif /* HAWPS_IMPL */

#endif /* _HAWPS_EXTRA_H */
