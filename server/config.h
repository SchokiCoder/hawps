/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2024 - 2026  Andy Frank Schoknecht
 */

#ifndef _CONFIG_H
#define _CONFIG_H

#include <float.h>
#include <stdint.h>

#define MAX_AUTOSAVE_INTERVAL FLT_MAX   /* seconds */
#define MAX_NET_PORT          UINT16_MAX
#define MAX_NET_SLOTS         FLT_MAX
#define MAX_NEW_WORLD_W       FLT_MAX
#define MAX_NEW_WORLD_H       FLT_MAX
#define MAX_NET_SENDRATE      FLT_MAX
#define MAX_TICKRATE          FLT_MAX
#define MAX_WORLD_TEMPERATURE FLT_MAX

#define MIN_AUTOSAVE_INTERVAL 0.0 /* seconds */
#define MIN_NET_PORT          1.0
#define MIN_NET_SLOTS         1.0
#define MIN_NEW_WORLD_W       2.0
#define MIN_NEW_WORLD_H       2.0
#define MIN_NET_SENDRATE      FLT_MIN
#define MIN_TICKRATE          0.5
#define MIN_WORLD_TEMPERATURE 0.0

#define STD_AUTOSAVE_INTERVAL 30    /* seconds */
#define STD_BLACKLIST_PATH    "blacklist.txt"
#define STD_LOG_PATH          APP_NAME "_log.txt"
#define STD_NET_PORT          25565
#define STD_NET_SLOTS         16
#define STD_NEW_WORLD_W       32
#define STD_NEW_WORLD_H       24
#define STD_TICKRATE          24.0
#define STD_WORLD_PATH        "server.wld"
#define STD_WORLD_TEMPERATURE (20.0 + CELSIUS_TO_KELVIN)

/* @User, DO NOT TOUCH, beyond this point!
 */

/* This constant is not meant to stick around,
 * if the configuration method changes.
 * This just a reminder for devs to remove a chapter in the help text.
 */
#define CONFIGURED_AT "compile time"

#endif /* _CONFIG_H */
