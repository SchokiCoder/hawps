/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2024 - 2026  Andy Frank Schoknecht
 */

#ifndef _CONFIG_H
#define _CONFIG_H

#include <float.h>

#include "types.h"

/* color settings
 */
#define APLHA_LOSS_PER_STATE 25

#define SPAWNER_R 128
#define SPAWNER_G 0
#define SPAWNER_B 128
#define SPAWNER_A 125

#define THERMAL_VISION_R 100
#define THERMAL_VISION_G 0
#define THERMAL_VISION_B 0

#define TOOL_HOVER_R 80
#define TOOL_HOVER_G 120
#define TOOL_HOVER_B 120
#define TOOL_HOVER_A SPAWNER_A

/* looks settings
 */
#define CMDLINE_CURSOR      '<'
#define CMDLINE_INDICATOR   ':'
#define STATUSBAR_SEPARATOR " | "

static const char DOT_APPEARANCE[] = {
	'X',
	'X',
	'+',
	'-',
};

/* key binds
 */
#define KEY_QUIT          'q'
#define KEY_USE           'e'
#define KEY_SWITCH_VISION 't'
#define KEY_PREVIOUS_MAT  'u'
#define KEY_FIRST_MAT     'U'
#define KEY_NEXT_MAT      'i'
#define KEY_LAST_MAT      'I'
#define KEY_BRUSH         'a'
#define KEY_SPAWNER       's'
#define KEY_ERASER        'd'
#define KEY_HEATER        'f'
#define KEY_COOLER        'g'
#define KEY_LEFT          'h'
#define KEY_LEFT_MAX      'H'
#define KEY_DOWN          'j'
#define KEY_DOWN_MAX      'J'
#define KEY_UP            'k'
#define KEY_UP_MAX        'K'
#define KEY_RIGHT         'l'
#define KEY_RIGHT_MAX     'L'
#define KEY_RADIUS_DOWN   'c'
#define KEY_RADIUS_MIN    'C'
#define KEY_RADIUS_UP     'v'
#define KEY_RADIUS_MAX    'V'
#define KEY_SIMSPEED_DOWN 'b'
#define KEY_SIMSPEED_MIN  'B'
#define KEY_SIMSPEED_UP   'n'
#define KEY_SIMSPEED_MAX  'N'
#define KEY_CMD           ':'
#define KEY_PAUSE         ' '

/* statusbar settings
 * keep the length of both arrays equal or else...
 */
static enum StatusbarElement STATUSBAR_DISPLAY_ORDER[] = {
	SBE_WORLD_NAME, /* first */
	SBE_NET_HOST,
	SBE_VIEW,
	SBE_SPEED,
	SBE_COORDS,
};

static enum StatusbarElement STATUSBAR_DISPLAY_PRIORITY[] = {
	SBE_SPEED,      /* most important */
	SBE_VIEW,
	SBE_WORLD_NAME,
	SBE_NET_HOST,
	SBE_COORDS,
};

/* settings
 */
#define AUTOSAVE_INTERVAL        20   /* seconds */
#define FEEDBACK_LIFETIME        3    /* seconds */
#define MAX_FONT_SIZE            128.0
#define MIN_FONT_SIZE            1.0
#define MAX_FRAMERATE            FLT_MAX
#define MIN_FRAMERATE            0.1
#define MAX_RADIUS               32
#define MIN_RADIUS               1
#define MAX_TICKRATE             (STD_TICKRATE * 2.0 * 2.0 * 2.0 * 2.0 * 2.0)
#define MIN_TICKRATE             (STD_TICKRATE / 2.0 / 2.0 / 2.0 / 2.0 / 2.0)
#define MAX_THERMORATE           FLT_MAX
#define MIN_THERMORATE           0.0
#define MAX_WORLD_SCALE          FLT_MAX
#define MIN_WORLD_SCALE          1.0
#define MAX_WORLD_TEMPERATURE    FLT_MAX
#define MIN_WORLD_TEMPERATURE    0.0
#define NET_DISCONNECT_WORLDNAME "localcopy"
#define SDL_WIN_WIDTH            640
#define SDL_WIN_HEIGHT           480
#define THERMAL_VISION_MIN_T     (-75.0 + CELSIUS_TO_KELVIN)

/* defaults for runtime settings
 */
#define STD_BRUSH_RADIUS      2
#define STD_ERASER_RADIUS     5
#define STD_FRAMERATE         60.0
#define STD_SELECTED_TOOL     TOOL_BRUSH
#define STD_SPAWN_TEMPERATURE (20.0 + CELSIUS_TO_KELVIN)
#define STD_THERMO_RATE       250.0
#define STD_THERMO_RADIUS     STD_BRUSH_RADIUS
#define STD_TICKRATE          24.0

/* defaults for startup settings
 */
#define STD_FONT_SIZE         22
#define STD_NET_HOST          "localhost"
#define STD_NET_PORT          "25565"
#define STD_WORLD_SCALE       16

/* size values
 * Consider only touching them when you have special hardware or problems.
 */
#define BUF_SIZE              128
#define CMDLINE_SIZE          81
#define DISPLAY_SIZE_MODIFIER 1.25
#define INPUT_SIZE            16
#define PATH_SIZE             256




/* @User, DO NOT TOUCH, beyond this point!
 */

/* This constant is not meant to stick around,
 * if the configuration method changes.
 * This just a reminder for devs to remove a chapter in the help text.
 */
#define CONFIGURED_AT "compile time"

#define FIRST_REAL_MAT MAT_SAND

#endif /* _CONFIG_H */
