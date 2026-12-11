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

enum NumberRequirement {
	NR_NONE,
	NR_NOT_NEGATIVE,
	NR_POSITIVE,
};

/* Function declarations
 */

bool
check_flag_arg(int         argc,
               char      **argv,
               const int   idx);

bool
handle_flag_number_arg(int                            argc,
                       char                         **argv,
                       int                           *idx,
                       float                         *out,
                       const enum NumberRequirement   requirement);

bool
handle_number_arg(const char                    *parent,
                  const char                    *arg,
                  float                         *out,
                  const enum NumberRequirement   requirement);

void
hawps_extra_init(void);

/* Function definitions
 */

#ifdef HAWPS_IMPL

bool
check_flag_arg(int         argc,
               char      **argv,
               const int   idx)
{
	if (argc <= idx + 1) {
		fprintf(stderr,
		        "The argument \"%s\" needs to be followed by a value\n",
		        argv[idx]);
		return false;
	}

	return true;
}

bool
handle_flag_number_arg(int                            argc,
                       char                         **argv,
                       int                           *idx,
                       float                         *out,
                       const enum NumberRequirement   requirement)
{
	if (!check_flag_arg(argc, argv, *idx)) {
		return false;
	}
	*idx += 1;

	return handle_number_arg(argv[*idx - 1], argv[*idx], out, requirement);
}

bool
handle_number_arg(const char                    *parent,
                  const char                    *arg,
                  float                         *out,
                  const enum NumberRequirement   requirement)
{
	float val;

	if (NULL == arg) {
		fprintf(stderr,
		        "The argument \"%s\" needs to be followed by a value\n",
		        parent);
		return false;
	}

	errno = 0;
	val = strtof(arg, NULL);
	if (errno != 0) {
		fprintf(stderr,
		        "The value for \"%s\" is malformed\n",
		        parent);
		return false;
	}

	switch (requirement) {
	case NR_NONE:
		break;

	case NR_NOT_NEGATIVE:
		if (val < 0.0) {
			fprintf(stderr,
			        "The value for \"%s\" must not be negative\n",
			        parent);
			return false;
		}
		break;

	case NR_POSITIVE:
		if (val <= 0.0) {
			fprintf(stderr,
			        "The value for \"%s\" must be positive\n",
			        parent);
			return false;
		}
		break;
	}

	*out = val;
	return true;
}

void
hawps_extra_init(void)
{
	glowcolor_init();

	net_log = stdout;
}

#endif /* HAWPS_IMPL */

#endif /* _HAWPS_EXTRA_H */
