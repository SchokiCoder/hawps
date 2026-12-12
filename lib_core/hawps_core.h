/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2024 - 2026  Andy Frank Schoknecht
 */

#ifndef _HAWPS_CORE_H
#define _HAWPS_CORE_H

#include <stdlib.h>
#include <time.h>

#include "hawps_mat.h"
#include "hawps_world.h"

/* Macros
 */

#ifndef ARRLEN
#define ARRLEN(arr) (sizeof(arr) / sizeof(arr[0]))
#endif

/* Constant defines
 */

/* Types
 */

/* Function declarations
 */

void
hawpsCoreInit(void);

/* Function definitions
 */

#ifdef HAWPS_IMPL

void
hawpsCoreInit(void)
{
	srand(clock());
}

#endif /* HAWPS_IMPL */

#endif /* _HAWPS_CORE_H */
