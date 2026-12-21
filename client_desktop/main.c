/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2024 - 2026  Andy Frank Schoknecht
 */

#define HAWPS_IMPL
#include <errno.h>
#include <hawps_core.h>
#include <hawps_extra.h>
#include <pthread.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "config.h"
#include "int_to_string.h"
#include "str.h"
#include "types.h"

#ifdef BACKEND_SDL
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#else
#include "csi.h"
#endif

/* Macros
 */

#ifdef BACKEND_SDL
#else

#define DOT_EMPTY_LINES_RENDER_LOOP \
	for (y = 0; y < worldDrawSpaceH; y++) { \
		memset(&out[written], ' ', worldDraw.w + worldDrawSpaceW); \
		written += worldDraw.w + worldDrawSpaceW;\
	}

#define DOT_RENDER_LOOP(COLOR_FN_CALL) \
	for (y = worldDraw.y; y < worldDraw.h + worldDraw.y; y++) { \
		for (x = worldDraw.x; x < worldDraw.w + worldDraw.x; x++) { \
			written += renderDot( \
				&out[written], \
				outSize - written, \
				COLOR_FN_CALL, \
				world, \
				x, \
				y); \
		} \
		memset(&out[written], ' ', worldDrawSpaceW); \
		written += worldDrawSpaceW;\
	} \
	DOT_EMPTY_LINES_RENDER_LOOP

#define DOT_RENDER_LOOP_NO_COLOR \
	for (y = worldDraw.y; y < worldDraw.h + worldDraw.y; y++) { \
		for (x = worldDraw.x; x < worldDraw.w + worldDraw.x; x++) { \
			written += renderDotNoColor( \
				&out[written], \
				world, \
				x, \
				y); \
		} \
		memset(&out[written], ' ', worldDrawSpaceW); \
		written += worldDrawSpaceW;\
	} \
	DOT_EMPTY_LINES_RENDER_LOOP

#endif /* BACKEND_SDL */

/* Constant defines
 */

#define CMD_BRUSH                   "brush"
#define CMD_BRUSH_SHORT             "b"
#define CMD_BRUSHRADIUS             "brushradius"
#define CMD_BRUSHRADIUS_SHORT       "br"
#define CMD_CLEAR                   "clear"
#define CMD_CLEAR_SHORT             "cl"
#define CMD_CLEARALL                "clearall"
#define CMD_CLEARALL_SHORT          "cla"
#define CMD_CONNECT                 "connect"
#define CMD_CONNECT_SHORT           "cnct"
#define CMD_COOLER                  "cooler"
#define CMD_COOLER_SHORT            "c"
#define CMD_DEFAULTS                "defaults"
#define CMD_DEFAULTS_SHORT          "def"
#define CMD_DISCONNECT              "disconnect"
#define CMD_DISCONNECT_SHORT        "dcnct"
#define CMD_ERASER                  "eraser"
#define CMD_ERASER_SHORT            "e"
#define CMD_ERASERRADIUS            "eraserradius"
#define CMD_ERASERRADIUS_SHORT      "er"
#define CMD_FRAMERATE               "framerate"
#define CMD_FRAMERATE_SHORT         "fr"
#define CMD_GLOWCOLOR               "glowcolor"
#define CMD_GLOWCOLOR_SHORT         "gc"
#define CMD_HEATER                  "heater"
#define CMD_HEATER_SHORT            "h"
#define CMD_LOAD                    "load"
#define CMD_LOAD_SHORT              "ld"
#define CMD_MAT                     "mat"
#define CMD_MAT_SHORT               "m"
#define CMD_NEW                     "new"
#define CMD_NOGLOWCOLOR             "noglowcolor"
#define CMD_NOGLOWCOLOR_SHORT       "nogc"
#define CMD_NORMALVISION            "normalvision"
#define CMD_NORMALVISION_SHORT      "nv"
#define CMD_PAUSE                   "pause"
#define CMD_PAUSE_SHORT             "p"
#define CMD_QUIT                    "quit"
#define CMD_QUIT_SHORT              "q"
#define CMD_SAVE                    "save"
#define CMD_SAVE_SHORT              "sv"
#define CMD_SPAWNER                 "spawner"
#define CMD_SPAWNER_SHORT           "s"
#define CMD_SPAWNTEMPERATURE        "spawntemperature"
#define CMD_SPAWNTEMPERATURE_SHORT  "st"
#define CMD_SPAWNTEMPERATUREK       "spawntemperaturek"
#define CMD_SPAWNTEMPERATUREK_SHORT "stk"
#define CMD_TEMPERATURE             "temperature"
#define CMD_TEMPERATURE_SHORT       "t"
#define CMD_TEMPERATUREK            "temperaturek"
#define CMD_TEMPERATUREK_SHORT      "tk"
#define CMD_THERMORADIUS            "thermoradius"
#define CMD_THERMORADIUS_SHORT      "thrd"
#define CMD_THERMORATE              "thermorate"
#define CMD_THERMORATE_SHORT        "thrt"
#define CMD_THERMOVISION            "thermovision"
#define CMD_THERMOVISION_SHORT      "thv"
#define CMD_TICKRATE                "tickrate"
#define CMD_TICKRATE_SHORT          "tr"

#ifdef BACKEND_SDL
#define CMDL_SIZE (CMDLINE_SIZE + 2)
#endif

#define FEEDBACK_FEATURE_DISABLED_NET "Not available when online."

#define FLAG_ABOUT                  "-about"
#define FLAG_ABOUT_SHORT            "-a"
#define FLAG_AUTOSAVE_ALL           "-autosaveall"
#define FLAG_AUTOSAVE_ALL_SHORT     "-asva"
#define FLAG_AUTOSAVE_NONE          "-autosavenone"
#define FLAG_AUTOSAVE_NONE_SHORT    "-asvn"
#define FLAG_BRUSHRADIUS            "-brushradius"
#define FLAG_BRUSHRADIUS_SHORT      "-br"
#define FLAG_CONNECT                "-connect"
#define FLAG_CONNECT_SHORT          "-cn"
#define FLAG_ERASERRADIUS           "-eraserradius"
#define FLAG_ERASERRADIUS_SHORT     "-er"
#define FLAG_FRAMERATE              "-framerate"
#define FLAG_FRAMERATE_SHORT        "-fr"
#define FLAG_HELP                   "-help"
#define FLAG_HELP_SHORT             "-h"
#define FLAG_LOAD_WORLD             "-loadworld"
#define FLAG_LOAD_WORLD_SHORT       "-ldwld"
#define FLAG_NOGLOWCOLOR            "-noglowcolor"
#define FLAG_NOGLOWCOLOR_SHORT      "-nogc"
#define FLAG_SPAWNTEMPERATURE       "-spawntemperature"
#define FLAG_SPAWNTEMPERATURE_SHORT "-st"
#define FLAG_THERMORADIUS           "-thermoradius"
#define FLAG_THERMORADIUS_SHORT     "-thrd"
#define FLAG_THERMORATE             "-thermorate"
#define FLAG_THERMORATE_SHORT       "-thrt"
#define FLAG_TICKRATE               "-tickrate"
#define FLAG_TICKRATE_SHORT         "-tr"
#define FLAG_VERSION                "-version"
#define FLAG_VERSION_SHORT          "-v"

#ifdef BACKEND_SDL
#define FLAG_FONT_PATH              "-fontpath"
#define FLAG_FONT_PATH_SHORT        "-fp"
#define FLAG_FONT_SIZE              "-fontsize"
#define FLAG_FONT_SIZE_SHORT        "-fs"
#define FLAG_WORLD_SCALE            "-worldscale"
#define FLAG_WORLD_SCALE_SHORT      "-wldsc"
#else
#define FLAG_NOCOLOR                "-nocolor"
#define FLAG_NOCOLOR_SHORT          "-noc"
#endif

#define KEY_USE_THERMO_CONTINUE_LIMIT 0.5

#ifdef _WIN32
#define PATH_DELIM "\\"
#else
#define PATH_DELIM "/"
#endif

#define SIG_INT  '\003'
#define SIG_TSTP '\032'

#define WORLDNAME_NEW    "new"
#define WORLDNAME_SIZE   32
#define WORLDNAME_MAXLEN (WORLDNAME_SIZE - 2)
#define WORLDNAME_TYPE   ".wld"

/* Types
 */

struct ToolOptions {
	enum Mat  brushMat;
	int       brushRadius;
	int       eraserRadius;
	enum Tool selTool;
	float     spawnTemperature;
	enum Mat  spawnerMat;
	int       thermoRadius;
	float     thermoRate;
	int       x;
	int       y;
};

/* Constants
 */

static const char APP_ABOUT[] = "The source code of \"" APP_NAME_FORMAL "\" "
"aka " APP_NAME " " APP_VERSION " is available,\n"
"licensed under the " APP_LICENSE " at:\n"
APP_REPOSITORY "\n"
"\n"
"If you did not receive a copy of the license, see below:\n"
APP_LICENSE_URL "\n";

static const char APP_HELP[] = "Usage: %s [OPTIONS]\n"
"\n"
"Silly program to simulate physics in *very* convincing ways.\n"
"It'll be great. Trust me.\n"
"\n";

static const char APP_HELP_COMMANDS[] = "Commands:\n"
"\n"
"    You can enter these commands into the internal command line.\n"
"    There is a short and a long variant for most commands.\n"
"    Some accept arguments.\n"
"\n"
"    " CMD_BRUSH_SHORT " " CMD_BRUSH " [TEXT]\n"
"        Selects the brush as active tool, and, if given, a material for it.\n"
"\n"
"    " CMD_BRUSHRADIUS_SHORT " " CMD_BRUSHRADIUS " NUMBER\n"
"        Sets the brush radius to the given number.\n"
"\n"
"    " CMD_CLEAR_SHORT " " CMD_CLEAR "\n"
"        Clears the world.\n"
"\n"
"    " CMD_CLEARALL_SHORT " " CMD_CLEARALL "\n"
"        Clears the world, including spawners.\n"
"\n"
"    " CMD_CONNECT_SHORT " " CMD_CONNECT " HOST[:PORT]\n"
"        Tries to connect to the given host.\n"
"        Host can IPv4, IPv6 address or hostname, and may have a port.\n"
"        Example: 192.168.0.42:25565\n"
"        Default port: %s\n"
"\n"
"    " CMD_COOLER_SHORT " " CMD_COOLER "\n"
"        Selects the cooler as active tool.\n"
"\n"
"    " CMD_DEFAULTS_SHORT " " CMD_DEFAULTS "\n"
"        Sets everything back to default settings.\n"
"\n"
"    " CMD_DISCONNECT_SHORT " " CMD_DISCONNECT "\n"
"        Disconnects from a server, leaving you with a local copy.\n"
"\n"
"    " CMD_ERASER_SHORT " " CMD_ERASER "\n"
"        Selects the eraser as active tool.\n"
"\n"
"    " CMD_ERASERRADIUS_SHORT " " CMD_ERASERRADIUS " NUMBER\n"
"        Sets the eraser radius to the given number.\n"
"\n"
"    " CMD_FRAMERATE_SHORT " " CMD_FRAMERATE " DECIMAL\n"
"        Sets the rate-limit for frames per second.\n"
"\n"
"    " CMD_GLOWCOLOR_SHORT " " CMD_GLOWCOLOR "\n"
"        Enables dot glow coloring.\n"
"\n"
"    " CMD_HEATER_SHORT " " CMD_HEATER "\n"
"        Selects the heater as active tool.\n"
"\n"
"    " CMD_LOAD_SHORT " " CMD_LOAD " [TEXT]\n"
"        Loads the world with given name or with current name.\n"
"        Max name length: %i\n"
"\n"
"    " CMD_MAT_SHORT " " CMD_MAT " TEXT\n"
"        Sets the material of the currently active tool.\n"
"\n"
"    " CMD_NEW "\n"
"        Opens a new world.\n"
"\n"
"    " CMD_NOGLOWCOLOR_SHORT " " CMD_NOGLOWCOLOR "\n"
"        Disables dot glow coloring.\n"
"\n"
"    " CMD_NORMALVISION_SHORT " " CMD_NORMALVISION "\n"
"        Disables thermal vision.\n"
"\n"
"    " CMD_PAUSE_SHORT " " CMD_PAUSE "\n"
"        Pauses the simulation.\n"
"\n"
"    " CMD_QUIT_SHORT " " CMD_QUIT "\n"
"        Quits and closes the application.\n"
"\n"
"    " CMD_SAVE_SHORT " " CMD_SAVE " [TEXT]\n"
"        Saves the world with given name or with current name.\n"
"        Max name length: %i\n"
"\n"
"    " CMD_SPAWNER_SHORT " " CMD_SPAWNER " [TEXT]\n"
"        Selects the spawner as active tool, and, if given, a material for it.\n"
"\n"
"    " CMD_SPAWNTEMPERATURE_SHORT " " CMD_SPAWNTEMPERATURE " DECIMAL\n"
"        Sets the temperature of newly spawned dots.\n"
"\n"
"    " CMD_SPAWNTEMPERATUREK_SHORT " " CMD_SPAWNTEMPERATUREK " DECIMAL\n"
"        Sets the temperature of newly spawned dots, in Kelvin.\n"
"\n"
"    " CMD_TEMPERATURE_SHORT " " CMD_TEMPERATURE " DECIMAL\n"
"        Sets the temperature of all existing dots.\n"
"\n"
"    " CMD_TEMPERATUREK_SHORT " " CMD_TEMPERATUREK " DECIMAL\n"
"        Sets the temperature of all existing dots, in Kelvin.\n"
"\n"
"    " CMD_THERMORADIUS_SHORT " " CMD_THERMORADIUS " NUMBER\n"
"        Sets the radius of thermo tools to the given number.\n"
"\n"
"    " CMD_THERMORATE_SHORT " " CMD_THERMORATE " DECIMAL\n"
"        Sets the rate of thermo tools, at which heating or cooling occurs.\n"
"\n"
"    " CMD_THERMOVISION_SHORT " " CMD_THERMOVISION "\n"
"        Enables the thermal vision.\n"
"\n"
"    " CMD_TICKRATE_SHORT " " CMD_TICKRATE " DECIMAL\n"
"        Sets the rate for ticks, thus world simulations, per second.\n"
"\n";

static const char APP_HELP_FLAGS[] = "Options:\n"
"\n"
"    " FLAG_ABOUT_SHORT " " FLAG_ABOUT "\n"
"        Prints program name, version, license and other info, and exits.\n"
"\n"
"    " FLAG_AUTOSAVE_ALL_SHORT " " FLAG_AUTOSAVE_ALL "\n"
"        Enables autosave for all worlds,\n"
"        which is only enabled for world '" WORLDNAME_NEW "' by default.\n"
"\n"
"    " FLAG_AUTOSAVE_NONE_SHORT " " FLAG_AUTOSAVE_NONE "\n"
"        Disables autosave for all worlds.\n"
"\n"
"    " FLAG_BRUSHRADIUS_SHORT " " FLAG_BRUSHRADIUS " NUMBER\n"
"        Sets the radius of the brush.\n"
"        Default: %i\n"
"\n"
"    " FLAG_CONNECT_SHORT " " FLAG_CONNECT " HOST[:PORT]\n"
"        Sets the host and if given the port, and tries to connect.\n"
"        Host can IPv4, IPv6 address or hostname, and may have a port.\n"
"        Valid examples:\n"
"            192.168.0.47\n"
"            102.16.0.200:25565\n"
"            a00:d993::\n"
"            [a00:d993::]:25565\n"
"            www.youactuallyhostthis.net\n"
"        Port can range from %i to %i.\n"
"        Default port: %s\n"
"\n"
"    " FLAG_ERASERRADIUS_SHORT " " FLAG_ERASERRADIUS " NUMBER\n"
"        Sets the radius of the eraser.\n"
"        Default: %i\n"
"\n"
"    " FLAG_FRAMERATE_SHORT " " FLAG_FRAMERATE " DECIMAL\n"
"        Sets the rate-limit for frames per second.\n"
"        Default: %.2f\n"
"\n"
"    " FLAG_HELP_SHORT " " FLAG_HELP "\n"
"        Prints this message, and exits.\n"
"\n"
"    " FLAG_LOAD_WORLD_SHORT " " FLAG_LOAD_WORLD " TEXT\n"
"        Loads a world from given filepath, for start up.\n"
"\n"
"    " FLAG_NOGLOWCOLOR_SHORT " " FLAG_NOGLOWCOLOR "\n"
"        Disables dot glow coloring.\n"
"\n"
"    " FLAG_SPAWNTEMPERATURE_SHORT " " FLAG_SPAWNTEMPERATURE " DECIMAL\n"
"        Sets the temperature of every new dot, in Kelvin.\n"
"        0 °C == %.2f K\n"
"        Default: %.2f\n"
"\n"
"    " FLAG_THERMORADIUS_SHORT " " FLAG_THERMORADIUS " NUMBER\n"
"        Sets the radius of thermo tools.\n"
"        Default: %i\n"
"\n"
"    " FLAG_THERMORATE_SHORT " " FLAG_THERMORATE " DECIMAL\n"
"        Sets the rate of thermo tools, at which heating or cooling occurs.\n"
"        Default: %.2f\n"
"\n"
"    " FLAG_TICKRATE_SHORT " " FLAG_TICKRATE " DECIMAL\n"
"        Sets the rate for ticks, thus world simulations, per second.\n"
"        Default: %.2f\n"
"\n"
"    " FLAG_VERSION_SHORT " " FLAG_VERSION "\n"
"        Prints version information then exits.\n"
"\n";

#ifdef BACKEND_SDL
static const char APP_HELP_FLAGS_SDL[] = "SDL backend options:\n"
"\n"
"    " FLAG_FONT_PATH_SHORT " " FLAG_FONT_PATH " TEXT\n"
"        Sets the path for the globally used font.\n"
"\n"
"    " FLAG_FONT_SIZE_SHORT " " FLAG_FONT_SIZE " NUMBER\n"
"        Sets the size of the globally used font.\n"
"        Default: %i\n"
"        Max:     %i\n"
"\n"
"    " FLAG_WORLD_SCALE_SHORT " " FLAG_WORLD_SCALE " NUMBER\n"
"        Sets the size of a single dot in the world, in pixels.\n"
"        Default: %i\n"
"\n";
#else
static const char APP_HELP_FLAGS_TERMINAL[] = "Terminal backend options:\n"
"\n"
"    " FLAG_NOCOLOR_SHORT " " FLAG_NOCOLOR "\n"
"        Disables all world dot coloring.\n"
"\n";
#endif

static const char APP_HELP_MATERIALS[] = "Material list:\n"
"\n";

static const char APP_HELP_KEYBINDS[] = "Keybinds:\n"
"\n"
"    Currently, this program is configured at " CONFIGURED_AT ".\n"
"    It is static.\n"
"    Therefore you can't just change binds.\n"
"\n"
"    %c Escape\n"
"        Quit the program.\n"
"\n"
"    F5\n"
"        Take a screenshot.\n"
"\n"
"    F6\n"
"        Quicksave, under current worldname.\n"
"\n"
"    F7\n"
"        Quickload, from current worldname.\n"
"\n"
"    %c Left-Mouse\n"
"        Use currently active tool.\n"
"\n"
"    Middle-Mouse\n"
"        Pick material for currently active tool.\n"
"\n"
"    Right-Mouse\n"
"        Drag world view.\n"
"\n"
"    %c\n"
"        Toggle the thermal vision.\n"
"        The grayscale ranges from %.0f to %.0f degrees Celsius.\n"
"\n"
"    %c\n"
"        Select the previous material from the material list, for current tool.\n"
"\n"
"    %c\n"
"        Select the first from the material list, for current tool.\n"
"\n"
"    %c\n"
"        Select the next from the material list, for current tool.\n"
"\n"
"    %c\n"
"        Select the last material from the material list, for current tool.\n"
"\n"
"    %c\n"
"        Set brush as current tool.\n"
"\n"
"    %c\n"
"        Set spawner as current tool.\n"
"\n"
"    %c\n"
"        Set eraser as current tool.\n"
"\n"
"    %c\n"
"        Set heater as current tool.\n"
"\n"
"    %c\n"
"        Set cooler as current tool.\n"
"\n"
"    %c Left\n"
"        Move tool cursor left.\n"
"\n"
"    %c Home\n"
"        Move tool cursor leftmost.\n"
"\n"
"    %c Down\n"
"        Move tool cursor down.\n"
"\n"
"    %c PgDn\n"
"        Move tool cursor to the bottom.\n"
"\n"
"    %c Up\n"
"        Move tool cursor up.\n"
"\n"
"    %c PgUp\n"
"        Move tool cursor to the top.\n"
"\n"
"    %c Right\n"
"        Move tool cursor right.\n"
"\n"
"    %c End\n"
"        Move tool cursor rightmost.\n"
"\n"
"    Ctrl+Home\n"
"        Move tool cursor leftmost and to the top.\n"
"\n"
"    Ctrl+End\n"
"        Move tool cursor rightmost and to the bottom.\n"
"\n"
"    %c Mouse-Wheel-Down\n"
"        Decrease tool radius.\n"
"\n"
"    %c\n"
"        Set smallest tool radius.\n"
"\n"
"    %c Mouse-Wheel-Up\n"
"        Increase tool radius.\n"
"\n"
"    %c\n"
"        Set biggest tool radius.\n"
"\n"
"    %c\n"
"        Decrease the simulation speed.\n"
"\n"
"    %c\n"
"        Set to slowest simulation speed.\n"
"\n"
"    %c\n"
"        Increase the simulation speed.\n"
"\n"
"    %c\n"
"        Set to fastest simulation speed.\n"
"\n"
"    %c\n"
"        Enter the command line.\n"
"\n"
"    %s\n"
"        Pause world simulation.\n"
"\n";

#ifdef BACKEND_SDL
#if defined(__linux__)
static const char *FONTPATH[] = {
	"/usr/share/fonts/liberation-sans-fonts/LiberationSans-Regular.ttf",
	"/usr/share/fonts/open-sans/OpenSans-Regular.ttf",
	"/usr/share/fonts/adwaita-sans-fonts/AdwaitaSans-Regular.ttf",
	"/usr/share/fonts/google-noto-sans-cjk-vf-fonts/NotoSansCJK-VF.ttc",
	"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
	"/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
	"/usr/share/fonts/truetype/ubuntu/Ubuntu-Th.ttf",
	"/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf",
};
#elif defined(_WIN32)
static const char *FONTPATH[] = {
	"C:\\Windows\\Fonts\\segoeui.ttf",
	"C:\\Windows\\Fonts\\arial.ttf",
	"C:\\Windows\\Fonts\\cour.ttf",
};
#elif defined(__APPLE__)
static const char *FONTPATH[] = {
	"/System/Library/Fonts/SFNS.ttf",
};
#else
static const char *FONTPATH[] = {
	"/usr/share/fonts/truetype/freefont/FreeSans.ttf",
};
#endif
#endif /* BACKEND_SDL */

/* Function declarations
 */

void
commandConnect(
#ifdef BACKEND_SDL
	TTF_Font               *font,
	SDL_Renderer           *renderer,
	SDL_FRect              *worldDst,
	const size_t            worldScale,
	SDL_Texture           **worldTx,
#else
	const int               winH,
	struct Rect            *worldDraw,
	int                    *worldDrawSpaceW,
	int                    *worldDrawSpaceH,
#endif
	struct Client          *cl,
	char                  **restrict feedback,
	NSecs                  *feedbackExpiration,
	struct NetAddr         *na,
	const NSecs             now,
	size_t                 *statusbarElems,
	enum StatusbarElement  *statusbarElem,
	struct ToolOptions     *toolOpts,
	const int               winW,
	struct World           *world,
	char                   *worldName);

void
commandDisconnectCore(
	struct Client  *cl,
	struct NetAddr *na);

void
commandLoadCore(
	struct Client  *cl,
	const char     *cwd,
	struct NetAddr *na,
	struct World   *world,
	const char     *worldName);

void
commandNew(
#ifdef BACKEND_SDL
	SDL_Renderer       *renderer,
	const size_t        worldAreaW,
	const size_t        worldAreaH,
	SDL_FRect          *worldDst,
	const size_t        worldScale,
	SDL_Texture       **worldTx,
#else
	const int           winW,
	const int           winH,
	struct Rect        *worldDraw,
	int                *worldDrawSpaceW,
	int                *worldDrawSpaceH,
#endif
	struct ToolOptions *toolOpts,
	struct World       *world,
	char               *worldName);

void
commandSaveCore(
	const char         *cwd,
	const struct World  world,
	const char         *worldName);

void
commandScreenshot(
#ifdef BACKEND_SDL
	SDL_Renderer             *r,
	const size_t              worldAreaW,
	const size_t              worldAreaH,
#else
	const size_t              displaySize,
	const size_t              dotDepth,
	const bool                noColor,
	const bool                noGlowcolor,
	const struct ToolOptions  toolOpts,
	const struct World        world,
	const struct Rect         worldDraw,
#endif
	const char               *cwd,
	char                    **feedback,
	NSecs                    *feedbackExpiration,
	const NSecs               now,
	const bool                thVision);

void
commandTemperature(
	const float   newTemperature,
	struct World *world);

#ifdef BACKEND_SDL
void
draw(
	const char                  *cmdline,
	const char                  *feedback,
	TTF_Font                    *font,
	const size_t                 fontSize,
	const enum InputMode         inputMode,
	const char                  *netHost,
	const bool                   noGlowcolor,
	const bool                   paused,
	const size_t                 statusbarElems,
	const enum StatusbarElement *statusbarElem,
	const bool                   thVision,
	const float                  tickrate,
	const struct ToolOptions     toolOpts,
	SDL_Renderer                *r,
	const struct World           world,
	const SDL_FRect              worldDst,
	const char                  *worldName,
	SDL_Texture                 *worldTx);

#else

void
draw(
	const char                  *cmdline,
	const size_t                 cmdlineLen,
	const size_t                 cmdlineShift,
	char                        *display,
	const size_t                 displaySize,
	const size_t                 dotDepth,
	const char                  *feedback,
	const enum InputMode         inputMode,
	const char                  *netHost,
	const bool                   noColor,
	const bool                   noGlowcolor,
	const bool                   paused,
	const size_t                 statusbarElems,
	const enum StatusbarElement *statusbarElem,
	const float                  tickrate,
	const bool                   thVision,
	const struct ToolOptions     toolOpts,
	const int                    winW,
	const struct World           world,
	const struct Rect            worldDraw,
	const int                    worldDrawSpaceW,
	const int                    worldDrawSpaceH,
	const char                  *worldName);
#endif /* BACKEND_SDL */

struct Rgba
getNormalDotColor(
	const struct World world,
	const int          x,
	const int          y);

struct Rgba
getNormalDotColorSimple(
	const struct World world,
	const int          x,
	const int          y);

struct Rgba
getThermalDotColor(
	const struct World world,
	const int          x,
	const int          y);

void
handleAdvancedCommand(
	const char            *cmd,
	const char            *arg,
#ifdef BACKEND_SDL
	TTF_Font              *font,
	SDL_Renderer          *renderer,
	SDL_FRect             *worldDst,
	const size_t           worldScale,
	SDL_Texture          **worldTx,
#else
	const int              winH,
	struct Rect           *worldDraw,
	int                   *worldDrawSpaceW,
	int                   *worldDrawSpaceH,
#endif
	struct Client         *cl,
	const char            *cwd,
	char                 **feedback,
	NSecs                 *feedbackExpiration,
	float                 *framerate,
	struct NetAddr        *na,
	const NSecs            now,
	size_t                *statusbarElems,
	enum StatusbarElement *statusbarElem,
	float                 *tickrate,
	struct ToolOptions    *toolOpts,
	int                   *winW,
	struct World          *world,
	char                  *worldName);

bool
handleArgs(
	int                  argc,
	char               **argv,
#ifdef BACKEND_SDL
	char               **fontPath,
	size_t              *fontSize,
	size_t              *worldScale,
#else
	bool                *noColor,
#endif
	bool                *autosaveAll,
	bool                *autosaveNone,
	float               *framerate,
	struct NetAddr      *na,
	bool                *noGlowcolor,
	float               *tickrate,
	struct ToolOptions  *toolOpts,
	char               **worldInitPath);

void
handleAutosave(
	const bool          autosaveAll,
	const bool          autosaveNone,
	const char         *cwd,
	NSecs              *lastAutosave,
	const NSecs         now,
	const struct World  world,
	const char         *worldName);

void
handleCmdlineShift(
	const size_t          cmdlineLen,
	size_t               *cmdlineShift,
	const int             winW);

void
handleCommand(
	char                  *cmdline,
	const size_t           cmdlineLen,
#ifdef BACKEND_SDL
	TTF_Font              *font,
	SDL_Renderer          *renderer,
	const size_t           worldAreaW,
	const size_t           worldAreaH,
	SDL_FRect             *worldDst,
	const size_t           worldScale,
	SDL_Texture          **worldTx,
#else
	const int              winH,
	struct Rect           *worldDraw,
	int                   *worldDrawSpaceW,
	int                   *worldDrawSpaceH,
#endif
	bool                  *active,
	struct Client         *cl,
	const char            *cwd,
	char                 **feedback,
	NSecs                 *feedbackExpiration,
	float                 *framerate,
	struct NetAddr        *na,
	bool                  *noGlowcolor,
	const NSecs            now,
	bool                  *paused,
	size_t                *statusbarElems,
	enum StatusbarElement *statusbarElem,
	bool                  *thVision,
	float                 *tickrate,
	struct ToolOptions    *toolOpts,
	int                   *winW,
	struct World          *world,
	char                  *worldName);

#ifdef BACKEND_SDL
#else
void
handleCommandInput(
	const char            *in,
	bool                  *active,
	struct Client         *cl,
	char                  *cmdline,
	size_t                *cmdlineLen,
	size_t                *cmdlineShift,
	const char            *cwd,
	char                 **feedback,
	NSecs                 *feedbackExpiration,
	float                 *framerate,
	enum InputMode        *inputMode,
	struct NetAddr        *na,
	bool                  *noGlowcolor,
	NSecs                  now,
	bool                  *paused,
	size_t                *statusbarElems,
	enum StatusbarElement *statusbarElem,
	bool                  *thVision,
	float                 *tickrate,
	struct ToolOptions    *toolOpts,
	int                   *winW,
	const int              winH,
	struct World          *world,
	struct Rect           *worldDraw,
	int                   *worldDrawSpaceW,
	int                   *worldDrawSpaceH,
	char                  *worldName);
#endif /* BACKEND_SDL */

void
handleInput(
#ifdef BACKEND_SDL
	TTF_Font              *font,
	const size_t           fontSize,
	SDL_Renderer          *renderer,
	SDL_Window            *win,
	int                   *winH,
	size_t                *worldAreaW,
	size_t                *worldAreaH,
	SDL_FRect             *worldDst,
	const size_t           worldScale,
	SDL_Texture          **worldTx,
#else
	size_t                *cmdlineShift,
	const size_t           displaySize,
	const size_t           dotDepth,
	bool                  *lmbPressed,
	const bool             noColor,
	const int              winH,
	struct Rect           *worldDraw,
	int                   *worldDrawSpaceW,
	int                   *worldDrawSpaceH,
#endif /* BACKEND_SDL */
	bool                  *active,
	struct Client         *cl,
	char                  *cmdline,
	size_t                *cmdlineLen,
	const char            *cwd,
	const float            delta,
	int                   *dragStartX,
	int                   *dragStartY,
	char                 **feedback,
	NSecs                 *feedbackExpiration,
	float                 *framerate,
	enum InputMode        *inputMode,
	NSecs                 *lastKeyUse,
	struct NetAddr        *na,
	bool                  *noGlowcolor,
	const NSecs            now,
	bool                  *paused,
	size_t                *statusbarElems,
	enum StatusbarElement *statusbarElem,
	float                 *tickrate,
	bool                  *thVision,
	struct ToolOptions    *toolOpts,
	int                   *winW,
	struct World          *world,
	char                  *worldName);

#ifdef BACKEND_SDL
void
handleMouseState(
	struct Client        *cl,
	const float           delta,
	int                  *dragStartX,
	int                  *dragStartY,
	const struct NetAddr  na,
	struct ToolOptions   *toolOpts,
	SDL_Window           *win,
	struct World         *world,
	const size_t          worldAreaW,
	const size_t          worldAreaH,
	SDL_FRect            *worldDst);

#else

void
handleMouseInput(
	const char           *in,
	struct Client        *cl,
	const float           delta,
	int                  *dragStartX,
	int                  *dragStartY,
	bool                 *lmbPressed,
	const struct NetAddr  na,
	struct ToolOptions   *toolOpts,
	struct World         *world,
	struct Rect          *worldDraw);
#endif /* BACKEND_SDL */

#ifdef BACKEND_SDL
#else
void
handleNormalCsiInput(
	const char            *in,
	struct Client         *cl,
	const char            *cwd,
	const float            delta,
	const size_t           displaySize,
	const size_t           dotDepth,
	int                   *dragStartX,
	int                   *dragStartY,
	char                 **feedback,
	NSecs                 *feedbackExpiration,
	bool                  *lmbPressed,
	struct NetAddr        *na,
	const bool             noColor,
	const bool             noGlowcolor,
	const NSecs            now,
	size_t                *statusbarElems,
	enum StatusbarElement *statusbarElem,
	const bool             thVision,
	struct ToolOptions    *toolOpts,
	const int              winW,
	struct World          *world,
	struct Rect           *worldDraw,
	const char            *worldName);
#endif /* BACKEND_SDL */

/* @in: Input.
 * @worldDraw: Runtime data.
 * @active: Runtime data.
 * @delta: Runtime data.
 * @inputMode: Runtime data.
 * @lastKeyUse: Runtime data.
 * @now: Runtime data.
 * @paused: Runtime data.
 * @tickrate: Runtime data.
 * @thVision: Runtime data.
 * @toolOpts: Runtime data.
 * @world: Runtime data.
 *
 * Returns true if the input had been fully handled.
 */
bool
handleNormalInput(
	const char           *in,
#ifdef BACKEND_SDL
	const size_t          worldAreaW,
	const size_t          worldAreaH,
	SDL_FRect            *worldDst,
	const size_t          worldScale,
#else
	struct Rect          *worldDraw,
#endif
	bool                 *active,
	struct Client        *cl,
	const float           delta,
	char                **feedback,
	NSecs                *feedbackExpiration,
	enum InputMode       *inputMode,
	NSecs                *lastKeyUse,
	const struct NetAddr  na,
	const NSecs           now,
	bool                 *paused,
	float                *tickrate,
	bool                 *thVision,
	struct ToolOptions   *toolOpts,
	struct World         *world);

#ifdef BACKEND_SDL
void
handleResize(
	const size_t        fontSize,
	SDL_Window         *win,
	int                *winW,
	int                *winH,
	size_t             *worldAreaW,
	size_t             *worldAreaH,
	SDL_FRect          *worldDst);

#else

void
handleResize(
	const size_t            cmdlineLen,
	size_t                 *cmdlineShift,
	char                  **display,
	size_t                 *displaySize,
	const size_t            dotDepth,
	const enum InputMode    inputMode,
	const char             *netHost,
	size_t                 *statusbarElems,
	enum StatusbarElement  *statusbarElem,
	struct ToolOptions     *toolOpts,
	int                    *winW,
	int                    *winH,
	const struct World      world,
	struct Rect            *worldDraw,
	int                    *worldDrawSpaceW,
	int                    *worldDrawSpaceH,
	const char             *worldName);
#endif /* BACKEND_SDL */

void
handleSimpleCommand(
	const char             *cmdline,
#ifdef BACKEND_SDL
	TTF_Font               *font,
	SDL_Renderer           *renderer,
	const size_t            worldAreaW,
	const size_t            worldAreaH,
	SDL_FRect              *worldDst,
	const size_t            worldScale,
	SDL_Texture           **worldTx,
#else
	const int               winH,
	struct Rect            *worldDraw,
	int                    *worldDrawSpaceW,
	int                    *worldDrawSpaceH,
#endif
	bool                   *active,
	struct Client          *cl,
	const char             *cwd,
	char                  **feedback,
	NSecs                  *feedbackExpiration,
	float                  *framerate,
	struct NetAddr         *na,
	bool                   *noGlowcolor,
	const NSecs             now,
	bool                   *paused,
	size_t                 *statusbarElems,
	enum StatusbarElement  *statusbarElem,
	bool                   *thVision,
	float                  *tickrate,
	struct ToolOptions     *toolOpts,
	int                    *winW,
	struct World           *world,
	char                   *worldName);

void
handleStatusbarResize(
#ifdef BACKEND_SDL
	TTF_Font              *font,
#endif
	const char            *netHost,
	size_t                *statusbarElems,
	enum StatusbarElement *statusbarElem,
	const size_t           winW,
	const char            *worldName);

#ifdef BACKEND_SDL
void
handleWorldDstClampX(
	const size_t  worldAreaW,
	SDL_FRect    *worldDst);
#endif /* BACKEND_SDL */

#ifdef BACKEND_SDL
void
handleWorldDstClampY(
	const size_t  worldAreaH,
	SDL_FRect    *worldDst);
#endif /* BACKEND_SDL */

void
handleWorldResize(
#ifdef BACKEND_SDL
	SDL_Renderer        *renderer,
	SDL_FRect           *worldDst,
	const size_t         worldScale,
	SDL_Texture        **worldTx,
#else
	const int            winW,
	const int            winH,
	struct Rect         *worldDraw,
	int                 *worldDrawSpaceW,
	int                 *worldDrawSpaceH,
#endif
	struct ToolOptions  *toolOpts,
	const struct World   world);

void
netTick(
	struct Client          *cl,
	char                  **feedback,
	NSecs                  *feedbackExpiration,
#ifdef BACKEND_SDL
	TTF_Font               *font,
#endif
	struct NetAddr         *na,
	const NSecs             now,
	size_t                 *statusbarElems,
	enum StatusbarElement  *statusbarElem,
	float                  *tickrate,
	const int               winW,
	struct World           *world,
	const char             *worldName,
	float                  *worldTemperature);

void
quickload(
	struct Client   *cl,
	const char      *cwd,
	char           **feedback,
	NSecs           *feedbackExpiration,
	struct NetAddr  *na,
	const NSecs      now,
	struct World    *world,
	const char      *worldName);

#ifdef BACKEND_SDL
#else
size_t
renderDot(
	char               *out,
	const size_t        outSize,
	const struct Rgba   color,
	const struct World  world,
	const int           x,
	const int           y);
#endif /* BACKEND_SDL */

#ifdef BACKEND_SDL
#else
size_t
renderDotNoColor(
	char               *out,
	const struct World  world,
	const int           x,
	const int           y);
#endif /* BACKEND_SDL */

#ifdef BACKEND_SDL
void
renderWorld(
	const bool          noGlowcolor,
	SDL_Renderer       *r,
	const bool          thVision,
	struct ToolOptions  toolOpts,
	const struct World  world);

#else

size_t
renderWorld(
	char               *out,
	const size_t        outSize,
	const size_t        dotDepth,
	const bool          noColor,
	const bool          noGlowcolor,
	const bool          thVision,
	struct ToolOptions  toolOpts,
	const struct World  world,
	const struct Rect   worldDraw,
	const int           worldDrawSpaceW,
	const int           worldDrawSpaceH);
#endif /* BACKEND_SDL */

void
setFeedback(
	char          **feedback,
	NSecs          *feedbackExpiration,
	const NSecs     now,
	char           *str);

void
toolRadiusAdd(
	const int           radiusChange,
	struct ToolOptions *toolOpts);

struct ToolOptions
ToolOptionsNew(void);

void
useTool(
	struct Client        *cl,
	const float           delta,
	const struct NetAddr  na,
	struct ToolOptions    toolOpts,
	struct World         *world);

void
worldNameFromPath(
	char         *path,
	char         *worldName,
	const size_t  worldNameSize);

size_t
writeStatusbarElem(
	char                        *out,
	const size_t                 outSize,
	const char                  *netHost,
	const bool                   paused,
	const enum StatusbarElement  sbe,
	const bool                   thVision,
	const float                  tickrate,
	struct ToolOptions           toolOpts,
	const char                  *worldName);

size_t
writeToolHint(
	char                     *out,
	const size_t              outSize,
	const struct ToolOptions  toolOpts);

/* Function definitions
 */

void
commandConnect(
#ifdef BACKEND_SDL
	TTF_Font               *font,
	SDL_Renderer           *renderer,
	SDL_FRect              *worldDst,
	const size_t            worldScale,
	SDL_Texture           **worldTx,
#else
	const int               winH,
	struct Rect            *worldDraw,
	int                    *worldDrawSpaceW,
	int                    *worldDrawSpaceH,
#endif
	struct Client          *cl,
	char                  **restrict feedback,
	NSecs                  *feedbackExpiration,
	struct NetAddr         *na,
	const NSecs             now,
	size_t                 *statusbarElems,
	enum StatusbarElement  *statusbarElem,
	struct ToolOptions     *toolOpts,
	const int               winW,
	struct World           *world,
	char                   *worldName)
{
	struct World tempwld;

	if (NULL == na->host) {
		setFeedback(
			feedback,
			feedbackExpiration,
			now,
			"Network target is invalid.");
		handleStatusbarResize(
#ifdef BACKEND_SDL
			font,
#endif
			na->host,
			statusbarElems,
			statusbarElem,
			winW,
			worldName);
		return;
	}

	if (NULL == na->port) {
		na->port = STD_NET_PORT;
	}

	tempwld = *world;
	memset(world, 0, sizeof(*world));

	if (ClientConnect(cl, na->host, na->port, world) != NE_OKAY) {
		setFeedback(
			feedback,
			feedbackExpiration,
			getNow(),
			"Could not connect.");
		NetAddrFree(na);
		*world = tempwld;
		handleStatusbarResize(
#ifdef BACKEND_SDL
			font,
#endif
			na->host,
			statusbarElems,
			statusbarElem,
			winW,
			worldName);
		return;
	}

	stringCopy(worldName, WORLDNAME_SIZE, NET_DISCONNECT_WORLDNAME);
	WorldFree(&tempwld);
	handleStatusbarResize(
#ifdef BACKEND_SDL
		font,
#endif
		na->host,
		statusbarElems,
		statusbarElem,
		winW,
		worldName);

	handleWorldResize(
#ifdef BACKEND_SDL
		renderer,
		worldDst,
		worldScale,
		worldTx,
#else
		winW,
		winH,
		worldDraw,
		worldDrawSpaceW,
		worldDrawSpaceH,
#endif
		toolOpts,
		*world);
}

void
commandDisconnectCore(
	struct Client  *cl,
	struct NetAddr *na)
{
	if (NULL == na->host) {
		return;
	}

	NetAddrFree(na);
	ClientDisconnect(cl);
}

void
commandLoadCore(
	struct Client  *cl,
	const char     *cwd,
	struct NetAddr *na,
	struct World   *world,
	const char     *worldName)
{
	FILE  *file;
	char   path[PATH_SIZE];
	size_t pathLen = 0;

	pathLen += stringCopy(path, PATH_SIZE, cwd);
	pathLen += stringCat(path, PATH_SIZE, pathLen, PATH_DELIM);
	pathLen += stringCat(path, PATH_SIZE, pathLen, worldName);
	pathLen += stringCat(path, PATH_SIZE, pathLen, WORLDNAME_TYPE);

	file = fopen(path, "r");
	if (NULL == file) {
		world->w = 0;
		world->h = 0;
		return;
	}

	commandDisconnectCore(cl, na);
	*world = WorldLoad(file);
	fclose(file);
}

void
commandNew(
#ifdef BACKEND_SDL
	SDL_Renderer       *renderer,
	const size_t        worldAreaW,
	const size_t        worldAreaH,
	SDL_FRect          *worldDst,
	const size_t        worldScale,
	SDL_Texture       **worldTx,
#else
	const int           winW,
	const int           winH,
	struct Rect        *worldDraw,
	int                *worldDrawSpaceW,
	int                *worldDrawSpaceH,
#endif
	struct ToolOptions *toolOpts,
	struct World       *world,
	char               *worldName)
{
	int newWorldW;
	int newWorldH;

	WorldFree(world);
	world->w = 0;
	world->h = 0;

#ifdef BACKEND_SDL
	newWorldW = worldAreaW / worldScale;
	newWorldH = worldAreaH / worldScale;
#else
	newWorldW = winW;
	newWorldH = winH - 2;
#endif

	stringCopy(worldName, WORLDNAME_SIZE, WORLDNAME_NEW);
	*world = WorldNew(newWorldW, newWorldH);

	handleWorldResize(
#ifdef BACKEND_SDL
		renderer,
		worldDst,
		worldScale,
		worldTx,
#else
		winW,
		winH,
		worldDraw,
		worldDrawSpaceW,
		worldDrawSpaceH,
#endif
		toolOpts,
		*world);
}

void
commandSaveCore(
	const char         *cwd,
	const struct World  world,
	const char         *worldName)
{
	FILE   *file;
	char    path[PATH_SIZE];
	size_t  pathLen = 0;

	pathLen += stringCopy(path, PATH_SIZE, cwd);
	pathLen += stringCat(path, PATH_SIZE, pathLen, PATH_DELIM);
	pathLen += stringCat(path, PATH_SIZE, pathLen, worldName);
	pathLen += stringCat(path, PATH_SIZE, pathLen, WORLDNAME_TYPE);

	file = fopen(path, "w");
	WorldSave(world, file);
	fclose(file);
}

void
commandScreenshot(
#ifdef BACKEND_SDL
	SDL_Renderer             *r,
	const size_t              worldAreaW,
	const size_t              worldAreaH,
#else
	const size_t              displaySize,
	const size_t              dotDepth,
	const bool                noColor,
	const bool                noGlowcolor,
	const struct ToolOptions  toolOpts,
	const struct World        world,
	const struct Rect         worldDraw,
#endif
	const char               *cwd,
	char                    **feedback,
	NSecs                    *feedbackExpiration,
	const NSecs               now,
	const bool                thVision)
{
	char    datetime[BUF_SIZE];
	time_t  epochNow;
	char    path[BUF_SIZE];
	size_t  pathLen = 0;

#ifdef BACKEND_SDL
	SDL_Rect     rect;
	SDL_Surface *worldSf = NULL;
#else
	FILE   *f = NULL;
	int     i;
	char   *worldPrint = NULL;

	datetime[0] = '\0';
	path[0] = '\0';
#endif

	pathLen = stringCopy(path, BUF_SIZE, cwd);
	pathLen += stringCat(path, BUF_SIZE, pathLen, PATH_DELIM);
	pathLen += stringCat(path, BUF_SIZE, pathLen, APP_NAME);
	pathLen += stringCat(
		path,
		BUF_SIZE,
		pathLen,
		(thVision ? "_thermal_" : "_normal_"));
	epochNow = time(NULL);
	strftime(datetime, BUF_SIZE, "%F_%H-%M-%S", localtime(&epochNow));
	pathLen += stringCat(path, BUF_SIZE, pathLen, datetime);

#ifdef BACKEND_SDL
	pathLen += stringCat(path, BUF_SIZE, pathLen, ".png");
#else
	pathLen += stringCat(path, BUF_SIZE, pathLen, ".txt");
#endif

#ifdef BACKEND_SDL
	rect.x = 0;
	rect.y = 0;
	rect.w = worldAreaW;
	rect.h = worldAreaH;

	worldSf = SDL_RenderReadPixels(r, &rect);

	if (!SDL_SavePNG(worldSf, path)) {
		setFeedback(
			feedback,
			feedbackExpiration,
			now,
			"Couldn't save the screenshot");
		return;
	}

	SDL_DestroySurface(worldSf);
#else
	worldPrint = malloc(displaySize);
	renderWorld(
		worldPrint,
		displaySize,
		dotDepth,
		noColor,
		noGlowcolor,
		thVision,
		toolOpts,
		world,
		worldDraw,
		0,
		0);

	f = fopen(path, "w");
	if (NULL == f) {
		setFeedback(
			feedback,
			feedbackExpiration,
			now,
			"Couldn't save the screenshot");
		return;
	}

	for (i = 0; i < worldDraw.h; i++) {
		fwrite(
			&worldPrint[i * ((dotDepth * worldDraw.w))],
			1,
			dotDepth * worldDraw.w,
			f);
		fwrite("\n", 1, 1, f);
	}

	fclose(f);
	free(worldPrint);
#endif /* BACKEND_SDL */

	setFeedback(feedback, feedbackExpiration, now, "Screenshot saved");
}

void
commandTemperature(
	const float   newTemperature,
	struct World *world)
{
	int x, y;

	for (x = 0; x < world->w; x++) {
		for (y = 0; y < world->h; y++) {
			world->thermo[x][y] = newTemperature;

			if (world->thermo[x][y] >= MAT_BOIL_P[world->dot[x][y]]) {
				if (MAT_MELT_DECOMP[world->dot[x][y]]) {
					world->dot[x][y] =
						MatMeltPrdct(world->dot[x][y]);
				}
			}
		}
	}
}

#ifdef BACKEND_SDL
void
draw(
	const char                  *cmdline,
	const char                  *feedback,
	TTF_Font                    *font,
	const size_t                 fontSize,
	const enum InputMode         inputMode,
	const char                  *netHost,
	const bool                   noGlowcolor,
	const bool                   paused,
	const size_t                 statusbarElems,
	const enum StatusbarElement *statusbarElem,
	const bool                   thVision,
	const float                  tickrate,
	const struct ToolOptions     toolOpts,
	SDL_Renderer                *r,
	const struct World           world,
	const SDL_FRect              worldDst,
	const char                  *worldName,
	SDL_Texture                 *worldTx)
{
	SDL_Color    bg;
	char         cmdl[CMDL_SIZE];
	size_t       cmdlLen = 0;
	SDL_FRect    cmdlr;
	SDL_Surface *cmdls;
	SDL_Texture *cmdlt;
	SDL_Color    fg;
	size_t       i;
	char         sb[CMDLINE_SIZE];
	size_t       sbLen = 0;
	SDL_FRect    sbr;
	SDL_Surface *sbs;
	SDL_Texture *sbt;
	SDL_Window  *win;
	int          winW;
	int          winH;

	cmdl[0] = '\0';
	sb[0] = '\0';
	win = SDL_GetRenderWindow(r);
	SDL_GetWindowSize(win, &winW, &winH);
	sbr = (SDL_FRect) {
		.x = 0,
		.y = winH - (fontSize * 2),
		.w = 0,
		.h = fontSize,
	};
	cmdlr = (SDL_FRect) {
		.x = 0,
		.y = sbr.y + sbr.h,
		.w = 0,
		.h = fontSize,
	};

	SDL_SetRenderDrawColor(r, 0, 0, 0, SDL_ALPHA_OPAQUE);
	SDL_RenderClear(r);

	if (thVision) {
		bg.r = THERMAL_VISION_R;
		bg.g = THERMAL_VISION_G;
		bg.b = THERMAL_VISION_B;
		bg.a = SDL_ALPHA_OPAQUE;
	} else {
		bg.r = 30;
		bg.g = 30;
		bg.b = 30;
		bg.a = SDL_ALPHA_OPAQUE;
	}
	fg.r = 255 - bg.r;
	fg.g = 255 - bg.g;
	fg.b = 255 - bg.b;
	fg.a = SDL_ALPHA_OPAQUE;

	SDL_SetRenderDrawColor(r, bg.r, bg.g, bg.b, bg.a);
	SDL_RenderClear(r);

	SDL_SetRenderTarget(r, worldTx);
	SDL_RenderClear(r);
	renderWorld(noGlowcolor, r, thVision, toolOpts, world);
	SDL_SetRenderTarget(r, NULL);

	SDL_RenderTexture(r, worldTx, NULL, &worldDst);

	i = 0;
	while (1) {
		sbLen += writeStatusbarElem(
			&sb[sbLen],
			CMDLINE_SIZE - sbLen,
			netHost,
			paused,
			statusbarElem[i],
			thVision,
			tickrate,
			toolOpts,
			worldName);

		i++;
		if (i >= statusbarElems) {
			break;
		}

		sbLen += stringCat(sb, CMDLINE_SIZE, sbLen, STATUSBAR_SEPARATOR);
	}
	sbs = TTF_RenderText_LCD(font, sb, sbLen, fg, bg);
	sbt = SDL_CreateTextureFromSurface(r, sbs);
	sbr.w = sbt->w;
	SDL_RenderTexture(r, sbt, NULL, &sbr);

	switch (inputMode) {
	case IM_NORMAL:
		if (feedback != NULL) {
			cmdlLen += stringCat(cmdl, CMDL_SIZE, cmdlLen, feedback);
			break;
		}

		cmdlLen += writeToolHint(
			&cmdl[cmdlLen],
			CMDL_SIZE - cmdlLen,
			toolOpts);
		break;

	case IM_COMMAND:
		cmdl[0] = CMDLINE_INDICATOR;
		cmdlLen += 1;
		cmdl[1] = '\0';

		cmdlLen += stringCat(cmdl, CMDL_SIZE, cmdlLen, cmdline);

		cmdl[cmdlLen] = CMDLINE_CURSOR;
		cmdlLen += 1;
		cmdl[cmdlLen] = '\0';
		break;
	}
	cmdls = TTF_RenderText_LCD(font, cmdl, cmdlLen, fg, bg);
	cmdlt = SDL_CreateTextureFromSurface(r, cmdls);
	cmdlr.w = cmdlt->w;
	if (cmdlr.w > winW) {
		cmdlr.x = winW - cmdlr.w;
	}
	SDL_RenderTexture(r, cmdlt, NULL, &cmdlr);

	SDL_RenderPresent(r);

	SDL_DestroySurface(cmdls);
	SDL_DestroyTexture(cmdlt);
	SDL_DestroySurface(sbs);
	SDL_DestroyTexture(sbt);
}

#else

void
draw(
	const char                  *cmdline,
	const size_t                 cmdlineLen,
	const size_t                 cmdlineShift,
	char                        *display,
	const size_t                 displaySize,
	const size_t                 dotDepth,
	const char                  *feedback,
	const enum InputMode         inputMode,
	const char                  *netHost,
	const bool                   noColor,
	const bool                   noGlowcolor,
	const bool                   paused,
	const size_t                 statusbarElems,
	const enum StatusbarElement *statusbarElem,
	const float                  tickrate,
	const bool                   thVision,
	const struct ToolOptions     toolOpts,
	const int                    winW,
	const struct World           world,
	const struct Rect            worldDraw,
	const int                    worldDrawSpaceW,
	const int                    worldDrawSpaceH,
	const char                  *worldName)
{
	char   buf[BUF_SIZE];
	size_t bufLen = 0;
	size_t displayLen = 0;
	size_t feedbackLen;
	size_t i;
	size_t spaceLen = 0;
	size_t stBarLen = 0;

	display[0] = '\0';

	if (thVision) {
		buf[0] = '\0';
		bufLen = 0;
		bufLen += CSI_colorToString(
			THERMAL_VISION_R,
			THERMAL_VISION_G,
			THERMAL_VISION_B,
			false,
			buf,
			BUF_SIZE);
		fwrite(buf, 1, bufLen, stdout);
	}

	displayLen += renderWorld(
		&display[displayLen],
		displaySize - displayLen,
		dotDepth,
		noColor,
		noGlowcolor,
		thVision,
		toolOpts,
		world,
		worldDraw,
		worldDrawSpaceW,
		worldDrawSpaceH);

	displayLen += stringCat(
		display,
		displaySize,
		displayLen,
		CSI_FG_DEFAULT);
	displayLen += stringCat(
		display,
		displaySize,
		displayLen,
		CSI_BG_DEFAULT);

	stBarLen = displayLen;

	i = 0;
	while (1) {
		displayLen += writeStatusbarElem(
			&display[displayLen],
			displaySize - displayLen,
			netHost,
			paused,
			statusbarElem[i],
			thVision,
			tickrate,
			toolOpts,
			worldName);

		i++;
		if (i >= statusbarElems) {
			break;
		}

		displayLen += stringCat(
			display,
			displaySize,
			displayLen,
			STATUSBAR_SEPARATOR);
	}

	stBarLen = displayLen - stBarLen;

	spaceLen = winW - stBarLen;
	memset(&display[displayLen], ' ', spaceLen);
	displayLen += spaceLen;

	switch (inputMode) {
	case IM_NORMAL:
		if (feedback != NULL) {
			feedbackLen = strlen(feedback);
			if (feedbackLen > (size_t) winW) {
				feedbackLen -= feedbackLen - winW;
			}
			displayLen += stringCat(
				display,
				/* hack: */
				displayLen + feedbackLen + 1,
				displayLen,
				feedback);
			spaceLen = winW - feedbackLen;
			break;
		}

		buf[0] = '\0';
		bufLen = 0;
		bufLen = writeToolHint(buf, BUF_SIZE, toolOpts);

		if (bufLen > (size_t) winW) {
			bufLen -= bufLen - winW;
			buf[bufLen] = '\0';
		}

		displayLen += stringCat(display, displaySize, displayLen, buf);

		spaceLen = winW - bufLen;
		break;

	case IM_COMMAND:
		display[displayLen] = CMDLINE_INDICATOR;
		displayLen += 1;

		displayLen += stringCat(
			display,
			displaySize,
			displayLen,
			&cmdline[cmdlineShift]);

		display[displayLen] = CMDLINE_CURSOR;
		displayLen += 1;

		spaceLen = winW - 1 - cmdlineLen + cmdlineShift - 1;
		break;
	}

	memset(&display[displayLen], ' ', spaceLen);
	displayLen += spaceLen;

	display[displayLen] = '\0';

	CSI_setCursorpos(0, 0);
	bufLen = 0;
	while (bufLen < displayLen) {
		bufLen += fwrite(
			&display[bufLen],
			1,
			displayLen - bufLen,
			stdout);
	}
}
#endif /* BACKEND_SDL */

struct Rgba
getNormalDotColor(
	const struct World world,
	const int          x,
	const int          y)
{
	struct Rgba a;
	struct Rgba b = {
		.a = 0
	};

	a = RgbaFromThermo(world.thermo[x][y]);

	b.r = MAT_R[world.dot[x][y]];
	b.g = MAT_G[world.dot[x][y]];
	b.b = MAT_B[world.dot[x][y]];

	switch (world.state[x][y]) {
	case MS_STATIC:
	case MS_GRAIN:
		b.a = 255;
		break;

	case MS_LIQUID:
		b.a = 255 - APLHA_LOSS_PER_STATE;
		break;

	case MS_GAS:
		b.a = 255 - (APLHA_LOSS_PER_STATE * 2);
		break;

	case MS_COUNT:
		break;
	}

	return RgbaBlend(a, b);
}

struct Rgba
getNormalDotColorSimple(
	const struct World world,
	const int          x,
	const int          y)
{
	struct Rgba ret;

	ret.r = MAT_R[world.dot[x][y]];
	ret.g = MAT_G[world.dot[x][y]];
	ret.b = MAT_B[world.dot[x][y]];
	ret.a = 255;

	return ret;
}

struct Rgba
getThermalDotColor(
	const struct World world,
	const int          x,
	const int          y)
{
	struct Rgba ret;
	unsigned char visT;

	if (world.thermo[x][y] > (THERMAL_VISION_MIN_T + 255)) {
		visT = 255;
	} else if (world.thermo[x][y] < THERMAL_VISION_MIN_T) {
		visT = 0;
	} else {
		visT = world.thermo[x][y] - THERMAL_VISION_MIN_T;
	}

	ret.r = visT;
	ret.g = visT;
	ret.b = visT;
	ret.a = 255;

	return ret;
}

void
handleAdvancedCommand(
	const char            *cmd,
	const char            *arg,
#ifdef BACKEND_SDL
	TTF_Font              *font,
	SDL_Renderer          *renderer,
	SDL_FRect             *worldDst,
	const size_t           worldScale,
	SDL_Texture          **worldTx,
#else
	const int              winH,
	struct Rect           *worldDraw,
	int                   *worldDrawSpaceW,
	int                   *worldDrawSpaceH,
#endif
	struct Client         *cl,
	const char            *cwd,
	char                 **feedback,
	NSecs                 *feedbackExpiration,
	float                 *framerate,
	struct NetAddr        *na,
	const NSecs            now,
	size_t                *statusbarElems,
	enum StatusbarElement *statusbarElem,
	float                 *tickrate,
	struct ToolOptions    *toolOpts,
	int                   *winW,
	struct World          *world,
	char                  *worldName)
{
	float         f = 0.0;
	FILE         *file;
	long          l;
	struct World  tempworld;
	int           x, y;

	if (strcmp(cmd, CMD_BRUSH) == 0 ||
	    strcmp(cmd, CMD_BRUSH_SHORT) == 0) {
		toolOpts->selTool = TOOL_BRUSH;
		if (MatFromString(arg, &toolOpts->brushMat)) {
			return;
		}

		setFeedback(
			feedback,
			feedbackExpiration,
			now,
			"Material not recognized.");
	} else if (strcmp(cmd, CMD_BRUSHRADIUS) == 0 ||
	           strcmp(cmd, CMD_BRUSHRADIUS_SHORT) == 0) {
		errno = 0;
		l = strtol(arg, NULL, 10);

		if (errno != 0 ||
		    l < 0) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				"Number is invalid.");
		} else {
			toolOpts->brushRadius = l;
		}
	} else if (strcmp(cmd, CMD_CONNECT) == 0 ||
	           strcmp(cmd, CMD_CONNECT_SHORT) == 0) {
		commandDisconnectCore(cl, na);

		*na = NetAddrFromStr(arg);

		commandConnect(
#ifdef BACKEND_SDL
			font,
			renderer,
			worldDst,
			worldScale,
			worldTx,
#else
			winH,
			worldDraw,
			worldDrawSpaceW,
			worldDrawSpaceH,
#endif
			cl,
			feedback,
			feedbackExpiration,
			na,
			now,
			statusbarElems,
			statusbarElem,
			toolOpts,
			*winW,
			world,
			worldName);
	} else if (strcmp(cmd, CMD_ERASERRADIUS) == 0 ||
	           strcmp(cmd, CMD_ERASERRADIUS_SHORT) == 0) {
		errno = 0;
		l = strtol(arg, NULL, 10);

		if (errno != 0 ||
		    l < 0) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				"Number is invalid.");
		} else {
			toolOpts->eraserRadius = l;
		}
	} else if (strcmp(cmd, CMD_FRAMERATE) == 0 ||
	           strcmp(cmd, CMD_FRAMERATE_SHORT) == 0) {
		errno = 0;
		f = strtof(arg, NULL);

		if (errno != 0) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				"Number is invalid.");
			return;
		}

		if (f <= 0.0) {
			setFeedback(feedback, feedbackExpiration, now, "No.");
			return;
		}

		*framerate = f;
	} else if (strcmp(cmd, CMD_LOAD) == 0 ||
	           strcmp(cmd, CMD_LOAD_SHORT) == 0) {
		if (strlen(arg) > WORLDNAME_MAXLEN) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				"World name too long.");
			return;
		}

		commandDisconnectCore(cl, na);

		commandLoadCore(cl, cwd, na, &tempworld, worldName);
		if (0 == tempworld.w ||
		    0 == tempworld.h) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				"World could not be loaded.");
			return;
		}
		WorldFree(world);
		*world = tempworld;

		stringCopy(worldName, WORLDNAME_SIZE, arg);

		handleStatusbarResize(
#ifdef BACKEND_SDL
			font,
#endif
			na->host,
			statusbarElems,
			statusbarElem,
			*winW,
			worldName);

		handleWorldResize(
#ifdef BACKEND_SDL
			renderer,
			worldDst,
			worldScale,
			worldTx,
#else
			*winW,
			winH,
			worldDraw,
			worldDrawSpaceW,
			worldDrawSpaceH,
#endif
			toolOpts,
			*world);
	} else if (strcmp(cmd, CMD_MAT) == 0 ||
	           strcmp(cmd, CMD_MAT_SHORT) == 0) {
		switch (toolOpts->selTool) {
		case TOOL_BRUSH:
			if (MatFromString(arg, &toolOpts->brushMat)) {
				return;
			}

			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				"Material not recognized.");
			break;

		case TOOL_SPAWNER:
			if (MatFromString(arg, &toolOpts->spawnerMat)) {
				return;
			}

			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				"Material not recognized.");
			break;

		case TOOL_ERASER:
		case TOOL_HEATER:
		case TOOL_COOLER:
		case TOOL_COUNT:
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				"Unsupported tool selected.");
			break;
		}
	} else if (strcmp(cmd, CMD_SAVE) == 0 ||
	           strcmp(cmd, CMD_SAVE_SHORT) == 0) {
		if (strlen(arg) > WORLDNAME_MAXLEN) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				"World name too long.");
			return;
		}

		commandSaveCore(cwd, *world, arg);
		setFeedback(feedback, feedbackExpiration, now, "World saved");

		stringCopy(worldName, WORLDNAME_SIZE, arg);
		handleStatusbarResize(
#ifdef BACKEND_SDL
			font,
#endif
			na->host,
			statusbarElems,
			statusbarElem,
			*winW,
			worldName);
	} else if (strcmp(cmd, CMD_SPAWNER) == 0 ||
	           strcmp(cmd, CMD_SPAWNER_SHORT) == 0) {
		toolOpts->selTool = TOOL_SPAWNER;
		if (MatFromString(arg, &toolOpts->spawnerMat)) {
			return;
		}

		setFeedback(
			feedback,
			feedbackExpiration,
			now,
			"Material not recognized.");
	} else if (strcmp(cmd, CMD_SPAWNTEMPERATURE) == 0 ||
	           strcmp(cmd, CMD_SPAWNTEMPERATURE_SHORT) == 0) {
		if (NULL != na->host) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				FEEDBACK_FEATURE_DISABLED_NET);
			return;
		}

		errno = 0;
		f = strtof(arg, NULL);

		if (errno != 0) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				"Number is invalid.");
		} else {
			toolOpts->spawnTemperature = f + CELSIUS_TO_KELVIN;
		}
	} else if (strcmp(cmd, CMD_SPAWNTEMPERATUREK) == 0 ||
	           strcmp(cmd, CMD_SPAWNTEMPERATUREK_SHORT) == 0) {
		if (NULL != na->host) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				FEEDBACK_FEATURE_DISABLED_NET);
			return;
		}

		errno = 0;
		f = strtof(arg, NULL);

		if (errno != 0) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				"Number is invalid.");
		} else {
			toolOpts->spawnTemperature = f;
		}
	} else if (strcmp(cmd, CMD_TEMPERATURE) == 0 ||
	           strcmp(cmd, CMD_TEMPERATURE_SHORT) == 0) {
		if (NULL != na->host) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				FEEDBACK_FEATURE_DISABLED_NET);
			return;
		}

		errno = 0;
		f = strtof(arg, NULL);

		if (errno != 0) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				"Number is invalid.");
		} else {
			commandTemperature(f + CELSIUS_TO_KELVIN, world);
		}
	} else if (strcmp(cmd, CMD_TEMPERATUREK) == 0 ||
	           strcmp(cmd, CMD_TEMPERATUREK_SHORT) == 0) {
		if (NULL != na->host) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				FEEDBACK_FEATURE_DISABLED_NET);
			return;
		}

		errno = 0;
		f = strtof(arg, NULL);

		if (errno != 0) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				"Number is invalid.");
		} else {
			commandTemperature(f, world);
		}
	} else if (strcmp(cmd, CMD_THERMORADIUS) == 0 ||
	           strcmp(cmd, CMD_THERMORADIUS_SHORT) == 0) {
		errno = 0;
		l = strtol(arg, NULL, 10);

		if (errno != 0 ||
		    l < 0) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				"Number is invalid.");
		} else {
			toolOpts->thermoRadius = l;
		}
	} else if (strcmp(cmd, CMD_THERMORATE) == 0 ||
	           strcmp(cmd, CMD_THERMORATE_SHORT) == 0) {
		errno = 0;
		f = strtof(arg, NULL);

		if (errno != 0) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				"Number is invalid.");
			return;
		}

		if (f == 0.0) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				"That's dumb, but okay.");
		}

		toolOpts->thermoRate = f;
	} else if (strcmp(cmd, CMD_TICKRATE) == 0 ||
	           strcmp(cmd, CMD_TICKRATE_SHORT) == 0) {
		if (NULL != na->host) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				FEEDBACK_FEATURE_DISABLED_NET);
			return;
		}

		errno = 0;
		f = strtof(arg, NULL);

		if (errno != 0) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				"Number is invalid.");
			return;
		}

		if (f <= 0.0) {
			setFeedback(feedback, feedbackExpiration, now, "No.");
			return;
		}

		*tickrate = f;
	} else {
		setFeedback(
			feedback,
			feedbackExpiration,
			now,
			"Command not recognized.");
	}
}

bool
handleArgs(
	int                  argc,
	char               **argv,
#ifdef BACKEND_SDL
	char               **fontPath,
	size_t              *fontSize,
	size_t              *worldScale,
#else
	bool                *noColor,
#endif
	bool                *autosaveAll,
	bool                *autosaveNone,
	float               *framerate,
	struct NetAddr      *na,
	bool                *noGlowcolor,
	float               *tickrate,
	struct ToolOptions  *toolOpts,
	char               **worldInitPath)
{
	float f;
	int   i;
	char  keyPause[8] = "Space";
	bool  ok = false;

	for (i = 1; i < argc; i++) {
		if (strcmp(argv[i], FLAG_ABOUT_SHORT) == 0 ||
		    strcmp(argv[i], FLAG_ABOUT) == 0) {
			printf(APP_ABOUT);
			return false;
		} else if (strcmp(argv[i], FLAG_AUTOSAVE_ALL) == 0 ||
		           strcmp(argv[i], FLAG_AUTOSAVE_ALL_SHORT) == 0) {
			*autosaveAll = true;
		} else if (strcmp(argv[i], FLAG_AUTOSAVE_NONE) == 0 ||
		           strcmp(argv[i], FLAG_AUTOSAVE_NONE_SHORT) == 0) {
			*autosaveNone = true;
		} else if (strcmp(argv[i], FLAG_BRUSHRADIUS) == 0 ||
		           strcmp(argv[i], FLAG_BRUSHRADIUS_SHORT) == 0) {
			ok = handleFlagNumberArg(
				argc,
				argv,
				MAX_RADIUS,
				MIN_RADIUS,
				&i,
				&f);
			if (!ok) {
				return false;
			}
			toolOpts->brushRadius = f;
		} else if (strcmp(argv[i], FLAG_CONNECT) == 0 ||
		           strcmp(argv[i], FLAG_CONNECT_SHORT) == 0) {
			if (!checkFlagArg(argc, argv, i)) {
				return false;
			}
			i++;
			*na = NetAddrFromStr(argv[i]);
		} else if (strcmp(argv[i], FLAG_ERASERRADIUS) == 0 ||
		           strcmp(argv[i], FLAG_ERASERRADIUS_SHORT) == 0) {
			ok = handleFlagNumberArg(
				argc,
				argv,
				MAX_RADIUS,
				MIN_RADIUS,
				&i,
				&f);
			if (!ok) {
				return false;
			}
			toolOpts->eraserRadius = f;
		} else if (strcmp(argv[i], FLAG_FRAMERATE) == 0 ||
		           strcmp(argv[i], FLAG_FRAMERATE_SHORT) == 0) {
			ok = handleFlagNumberArg(
				argc,
				argv,
				MAX_FRAMERATE,
				MIN_FRAMERATE,
				&i,
				&f);
			if (!ok) {
				return false;
			}
			*framerate = f;
		} else if (strcmp(argv[i], FLAG_HELP) == 0 ||
		           strcmp(argv[i], FLAG_HELP_SHORT) == 0) {
			printf(APP_HELP, argv[0]);

			printf(
				APP_HELP_FLAGS,
				STD_BRUSH_RADIUS,
				0, UINT16_MAX,
				STD_NET_PORT,
				STD_ERASER_RADIUS,
				STD_FRAMERATE,
				CELSIUS_TO_KELVIN,
				STD_SPAWN_TEMPERATURE,
				STD_THERMO_RADIUS,
				STD_THERMO_RATE,
				STD_TICKRATE);

#ifdef BACKEND_SDL
			printf(
				APP_HELP_FLAGS_SDL,
				STD_FONT_SIZE,
				MAX_FONT_SIZE,
				STD_WORLD_SCALE);
#else
			printf(APP_HELP_FLAGS_TERMINAL);
#endif

			if (KEY_PAUSE != ' ') {
				keyPause[0] = KEY_PAUSE;
				keyPause[1] = '\0';
			}
			printf(
				APP_HELP_KEYBINDS,
				KEY_QUIT,
				KEY_USE,
				KEY_SWITCH_VISION,
				THERMAL_VISION_MIN_T - CELSIUS_TO_KELVIN,
				THERMAL_VISION_MIN_T - CELSIUS_TO_KELVIN + 255,
				KEY_PREVIOUS_MAT,
				KEY_FIRST_MAT,
				KEY_NEXT_MAT,
				KEY_LAST_MAT,
				KEY_BRUSH,
				KEY_SPAWNER,
				KEY_ERASER,
				KEY_HEATER,
				KEY_COOLER,
				KEY_LEFT,
				KEY_LEFT_MAX,
				KEY_DOWN,
				KEY_DOWN_MAX,
				KEY_UP,
				KEY_UP_MAX,
				KEY_RIGHT,
				KEY_RIGHT_MAX,
				KEY_RADIUS_DOWN,
				KEY_RADIUS_MIN,
				KEY_RADIUS_UP,
				KEY_RADIUS_MAX,
				KEY_SIMSPEED_DOWN,
				KEY_SIMSPEED_MIN,
				KEY_SIMSPEED_UP,
				KEY_SIMSPEED_MAX,
				KEY_CMD,
				keyPause);

			printf(
				APP_HELP_COMMANDS,
				STD_NET_PORT,
				WORLDNAME_MAXLEN,
				WORLDNAME_MAXLEN);

			printf(APP_HELP_MATERIALS);
			for (i = 0; i < MAT_COUNT; i++) {
				printf("    %s\n", MAT_NAME[i]);
			}
			printf("\n");

			return false;
		} else if (strcmp(argv[i], FLAG_LOAD_WORLD) == 0 ||
		           strcmp(argv[i], FLAG_LOAD_WORLD_SHORT) == 0) {
			if (!checkFlagArg(argc, argv, i)) {
				return false;
			}
			i++;
			*worldInitPath = argv[i];
		} else if (strcmp(argv[i], FLAG_NOGLOWCOLOR) == 0 ||
		           strcmp(argv[i], FLAG_NOGLOWCOLOR_SHORT) == 0) {
			*noGlowcolor = true;
		} else if (strcmp(argv[i], FLAG_SPAWNTEMPERATURE) == 0 ||
		           strcmp(argv[i], FLAG_SPAWNTEMPERATURE_SHORT) == 0) {
			ok = handleFlagNumberArg(
				argc,
				argv,
				MAX_WORLD_TEMPERATURE,
				MIN_WORLD_TEMPERATURE,
				&i,
				&toolOpts->spawnTemperature);
			if (!ok) {
				return false;
			}
		} else if (strcmp(argv[i], FLAG_THERMORADIUS) == 0 ||
		           strcmp(argv[i], FLAG_THERMORADIUS_SHORT) == 0) {
			ok = handleFlagNumberArg(
				argc,
				argv,
				MAX_RADIUS,
				MIN_RADIUS,
				&i,
				&f);
			if (!ok) {
				return false;
			}
			toolOpts->thermoRadius = f;
		} else if (strcmp(argv[i], FLAG_THERMORATE) == 0 ||
		           strcmp(argv[i], FLAG_THERMORATE_SHORT) == 0) {
			ok = handleFlagNumberArg(
				argc,
				argv,
				MAX_THERMORATE,
				MIN_THERMORATE,
				&i,
				&toolOpts->thermoRate);
			if (!ok) {
				return false;
			}
		} else if (strcmp(argv[i], FLAG_TICKRATE) == 0 ||
		           strcmp(argv[i], FLAG_TICKRATE_SHORT) == 0) {
			ok = handleFlagNumberArg(
				argc,
				argv,
				MAX_TICKRATE,
				MIN_TICKRATE,
				&i,
				tickrate);
			if (!ok) {
				return false;
			}
		} else if (strcmp(argv[i], FLAG_VERSION_SHORT) == 0 ||
		           strcmp(argv[i], FLAG_VERSION) == 0) {
			printf("%s: version %s\n", APP_NAME, APP_VERSION);
			return false;
#ifdef BACKEND_SDL
		} else if (strcmp(argv[i], FLAG_FONT_PATH_SHORT) == 0 ||
		           strcmp(argv[i], FLAG_FONT_PATH) == 0) {
			if (!checkFlagArg(argc, argv, i)) {
				return false;
			}
			i++;
			*fontPath = argv[i];
		} else if (strcmp(argv[i], FLAG_FONT_SIZE_SHORT) == 0 ||
		           strcmp(argv[i], FLAG_FONT_SIZE) == 0) {
			ok = handleFlagNumberArg(
				argc,
				argv,
				FLT_MAX,
				MIN_FONT_SIZE,
				&i,
				&f);
			if (!ok) {
				return false;
			}
			if (f > MAX_FONT_SIZE) {
				printf(
					"The given font size is too high "
					"and was capped\n");
				f = MAX_FONT_SIZE;
			}
			*fontSize = f;
		} else if (strcmp(argv[i], FLAG_WORLD_SCALE_SHORT) == 0 ||
		           strcmp(argv[i], FLAG_WORLD_SCALE) == 0) {
			ok = handleFlagNumberArg(
				argc,
				argv,
				MAX_WORLD_SCALE,
				MIN_WORLD_SCALE,
				&i,
				&f);
			if (!ok) {
				return false;
			}
			*worldScale = f;
#else
		} else if (strcmp(argv[i], FLAG_NOCOLOR) == 0 ||
		           strcmp(argv[i], FLAG_NOCOLOR_SHORT) == 0) {
			*noColor = true;
#endif
		} else {
			fprintf(
				stderr,
				"Argument \"%s\" is not recognized\n",
				argv[i]);
			return false;
		}
	}

	return true;
}

void
handleAutosave(
	const bool          autosaveAll,
	const bool          autosaveNone,
	const char         *cwd,
	NSecs              *lastAutosave,
	const NSecs         now,
	const struct World  world,
	const char         *worldName)
{
	if (!autosaveNone &&
	    (autosaveAll ||
	     strcmp(worldName, WORLDNAME_NEW) == 0)) {
		*lastAutosave = now;
		commandSaveCore(cwd, world, worldName);
	}
}

void
handleCmdlineShift(
	const size_t          cmdlineLen,
	size_t               *cmdlineShift,
	const int             winW)
{
	if (1 + cmdlineLen + 1 > (size_t) winW) {
		*cmdlineShift = 1 + cmdlineLen + 1 - winW;
	} else {
		*cmdlineShift = 0;
	}
}

void
handleCommand(
	char                  *cmdline,
	const size_t           cmdlineLen,
#ifdef BACKEND_SDL
	TTF_Font              *font,
	SDL_Renderer          *renderer,
	const size_t           worldAreaW,
	const size_t           worldAreaH,
	SDL_FRect             *worldDst,
	const size_t           worldScale,
	SDL_Texture          **worldTx,
#else
	const int              winH,
	struct Rect           *worldDraw,
	int                   *worldDrawSpaceW,
	int                   *worldDrawSpaceH,
#endif
	bool                  *active,
	struct Client         *cl,
	const char            *cwd,
	char                 **feedback,
	NSecs                 *feedbackExpiration,
	float                 *framerate,
	struct NetAddr        *na,
	bool                  *noGlowcolor,
	const NSecs            now,
	bool                  *paused,
	size_t                *statusbarElems,
	enum StatusbarElement *statusbarElem,
	bool                  *thVision,
	float                 *tickrate,
	struct ToolOptions    *toolOpts,
	int                   *winW,
	struct World          *world,
	char                  *worldName)
{
	char buf1[BUF_SIZE];
	char buf2[BUF_SIZE];
	size_t i;

	buf1[0] = '\0';
	buf2[0] = '\0';

	for (i = 0; i < cmdlineLen; i++) {
		switch (cmdline[i]) {
		case ' ':
			cmdline[i] = '\0';
			stringCat(buf1, BUF_SIZE, 0, cmdline);
			cmdline[i] = ' ';
			stringCat(buf2, BUF_SIZE, 0, &cmdline[i + 1]);

			handleAdvancedCommand(
				buf1,
				buf2,
#ifdef BACKEND_SDL
				font,
				renderer,
				worldDst,
				worldScale,
				worldTx,
#else
				winH,
				worldDraw,
				worldDrawSpaceW,
				worldDrawSpaceH,
#endif
				cl,
				cwd,
				feedback,
				feedbackExpiration,
				framerate,
				na,
				now,
				statusbarElems,
				statusbarElem,
				tickrate,
				toolOpts,
				winW,
				world,
				worldName);
			return;
			break;

		case '\n':
		case '\r':
		case '\0':
			i = cmdlineLen;
			break;
		}
	}

	handleSimpleCommand(
		cmdline,
#ifdef BACKEND_SDL
		font,
		renderer,
		worldAreaW,
		worldAreaH,
		worldDst,
		worldScale,
		worldTx,
#else
		winH,
		worldDraw,
		worldDrawSpaceW,
		worldDrawSpaceH,
#endif
		active,
		cl,
		cwd,
		feedback,
		feedbackExpiration,
		framerate,
		na,
		noGlowcolor,
		now,
		paused,
		statusbarElems,
		statusbarElem,
		thVision,
		tickrate,
		toolOpts,
		winW,
		world,
		worldName);
}

#ifdef BACKEND_SDL
#else
void
handleCommandInput(
	const char            *in,
	bool                  *active,
	struct Client         *cl,
	char                  *cmdline,
	size_t                *cmdlineLen,
	size_t                *cmdlineShift,
	const char            *cwd,
	char                 **feedback,
	NSecs                 *feedbackExpiration,
	float                 *framerate,
	enum InputMode        *inputMode,
	struct NetAddr        *na,
	bool                  *noGlowcolor,
	NSecs                  now,
	bool                  *paused,
	size_t                *statusbarElems,
	enum StatusbarElement *statusbarElem,
	bool                  *thVision,
	float                 *tickrate,
	struct ToolOptions    *toolOpts,
	int                   *winW,
	const int              winH,
	struct World          *world,
	struct Rect           *worldDraw,
	int                   *worldDrawSpaceW,
	int                   *worldDrawSpaceH,
	char                  *worldName)
{
	switch (in[0]) {
	case '\b':
	case CHAR_DELETE:
		if (*cmdlineLen > 0) {
			cmdline[*cmdlineLen - 1] = '\0';
			*cmdlineLen -= 1;
			handleCmdlineShift(*cmdlineLen, cmdlineShift, *winW);
		}
		break;

	case '\n':
		handleCommand(
			cmdline,
			*cmdlineLen,
			winH,
			worldDraw,
			worldDrawSpaceW,
			worldDrawSpaceH,
			active,
			cl,
			cwd,
			feedback,
			feedbackExpiration,
			framerate,
			na,
			noGlowcolor,
			now,
			paused,
			statusbarElems,
			statusbarElem,
			thVision,
			tickrate,
			toolOpts,
			winW,
			world,
			worldName);
		/* fallthrough */
	case SIG_INT:
	case SIG_TSTP:
		cmdline[0] = '\0';
		*cmdlineLen = 0;
		*inputMode = IM_NORMAL;
		handleCmdlineShift(*cmdlineLen, cmdlineShift, *winW);
		break;

	default:
		if (*cmdlineLen < CMDLINE_SIZE - 1) {
			cmdline[*cmdlineLen] = in[0];
			cmdline[*cmdlineLen + 1] = '\0';
			*cmdlineLen += 1;
			handleCmdlineShift(*cmdlineLen, cmdlineShift, *winW);
		}
	}
}
#endif /* BACKEND_SDL */

void
handleInput(
#ifdef BACKEND_SDL
	TTF_Font              *font,
	const size_t           fontSize,
	SDL_Renderer          *renderer,
	SDL_Window            *win,
	int                   *winH,
	size_t                *worldAreaW,
	size_t                *worldAreaH,
	SDL_FRect             *worldDst,
	const size_t           worldScale,
	SDL_Texture          **worldTx,
#else
	size_t                *cmdlineShift,
	const size_t           displaySize,
	const size_t           dotDepth,
	bool                  *lmbPressed,
	const bool             noColor,
	const int              winH,
	struct Rect           *worldDraw,
	int                   *worldDrawSpaceW,
	int                   *worldDrawSpaceH,
#endif /* BACKEND_SDL */
	bool                  *active,
	struct Client         *cl,
	char                  *cmdline,
	size_t                *cmdlineLen,
	const char            *cwd,
	const float            delta,
	int                   *dragStartX,
	int                   *dragStartY,
	char                 **feedback,
	NSecs                 *feedbackExpiration,
	float                 *framerate,
	enum InputMode        *inputMode,
	NSecs                 *lastKeyUse,
	struct NetAddr        *na,
	bool                  *noGlowcolor,
	const NSecs            now,
	bool                  *paused,
	size_t                *statusbarElems,
	enum StatusbarElement *statusbarElem,
	float                 *tickrate,
	bool                  *thVision,
	struct ToolOptions    *toolOpts,
	int                   *winW,
	struct World          *world,
	char                  *worldName)
{
#ifdef BACKEND_SDL
	SDL_Event e;
	int mx, my;

	while (SDL_PollEvent(&e)) {
		switch (e.type) {
		case SDL_EVENT_MOUSE_BUTTON_DOWN:
			if (SDL_BUTTON_RIGHT == e.button.button) {
				*dragStartX = e.button.x - worldDst->x;
				*dragStartY = e.button.y - worldDst->y;
			}
			break;

		case SDL_EVENT_MOUSE_MOTION:
			mx = e.motion.x;
			my = e.motion.y;

			if (mx < 0.0) {
				mx  = 0.0;
			}
			else if (mx > *winW) {
				mx  = *winW;
			}
			if (my < 0.0) {
				my  = 0.0;
			}
			else if (my > *winH) {
				my  = *winH;
			}

			toolOpts->x = (mx - worldDst->x) / worldScale;
			toolOpts->y = (my - worldDst->y) / worldScale;
			break;

		case SDL_EVENT_MOUSE_WHEEL:
			toolRadiusAdd(e.wheel.y, toolOpts);
			break;

		case SDL_EVENT_KEY_DOWN:
			switch (e.key.key) {
			case SDLK_F5:
				commandScreenshot(
					renderer,
					*worldAreaW,
					*worldAreaH,
					cwd,
					feedback,
					feedbackExpiration,
					now,
					*thVision);
				break;

			case SDLK_F6:
				commandSaveCore(cwd, *world, worldName);
				setFeedback(
					feedback,
					feedbackExpiration,
					now,
					"World saved");
				break;

			case SDLK_F7:
				quickload(
					cl,
					cwd,
					feedback,
					feedbackExpiration,
					na,
					now,
					world,
					worldName);

				handleStatusbarResize(
					font,
					na->host,
					statusbarElems,
					statusbarElem,
					*winW,
					worldName);
				break;

			case SDLK_BACKSPACE:
				if (*cmdlineLen > 0) {
					cmdline[*cmdlineLen - 1] = '\0';
					*cmdlineLen -= 1;
				}
				break;

			case SDLK_RETURN:
				handleCommand(
					cmdline,
					*cmdlineLen,
					font,
					renderer,
					*worldAreaW,
					*worldAreaH,
					worldDst,
					worldScale,
					worldTx,
					active,
					cl,
					cwd,
					feedback,
					feedbackExpiration,
					framerate,
					na,
					noGlowcolor,
					now,
					paused,
					statusbarElems,
					statusbarElem,
					thVision,
					tickrate,
					toolOpts,
					winW,
					world,
					worldName);
				cmdline[0] = '\0';
				*cmdlineLen = 0;
				*inputMode = IM_NORMAL;
				break;
			}
			break;

		case SDL_EVENT_TEXT_INPUT:
			switch (*inputMode) {
			case IM_COMMAND:
				if (*cmdlineLen < CMDLINE_SIZE - 1) {
					cmdline[*cmdlineLen] = e.text.text[0];
					cmdline[*cmdlineLen + 1] = '\0';
					*cmdlineLen += 1;
				}
				break;

			case IM_NORMAL:
				handleNormalInput(
					e.text.text,
					*worldAreaW,
					*worldAreaH,
					worldDst,
					worldScale,
					active,
					cl,
					delta,
					feedback,
					feedbackExpiration,
					inputMode,
					lastKeyUse,
					*na,
					now,
					paused,
					tickrate,
					thVision,
					toolOpts,
					world);
				break;
			}
			break;

		case SDL_EVENT_QUIT:
			*active = false;
			break;

		case SDL_EVENT_WINDOW_RESIZED:
			handleResize(
				fontSize,
				win,
				winW,
				winH,
				worldAreaW,
				worldAreaH,
				worldDst);
			handleStatusbarResize(
				font,
				na->host,
				statusbarElems,
				statusbarElem,
				*winW,
				worldName);
			break;
		}
	}

	handleMouseState(
		cl,
		delta,
		dragStartX,
		dragStartY,
		*na,
		toolOpts,
		win,
		world,
		*worldAreaW,
		*worldAreaH,
		worldDst);

#else /* BACKEND_SDL */

	bool    done;
	ssize_t inputLen = 0;
	char    input[INPUT_SIZE];

	inputLen = read(STDIN_FILENO, &input, INPUT_SIZE);

	switch (*inputMode) {
	case IM_NORMAL:
		if (inputLen > 0 &&
		    inputLen < INPUT_SIZE) {
			input[inputLen] = '\0';
			done = handleNormalInput(
				input,
				worldDraw,
				active,
				cl,
				delta,
				feedback,
				feedbackExpiration,
				inputMode,
				lastKeyUse,
				*na,
				now,
				paused,
				tickrate,
				thVision,
				toolOpts,
				world);
			if (!done) {
				handleNormalCsiInput(
					input,
					cl,
					cwd,
					delta,
					displaySize,
					dotDepth,
					dragStartX,
					dragStartY,
					feedback,
					feedbackExpiration,
					lmbPressed,
					na,
					noColor,
					noGlowcolor,
					now,
					statusbarElems,
					statusbarElem,
					*thVision,
					toolOpts,
					*winW,
					world,
					worldDraw,
					worldName);
			}
		}
		break;

	case IM_COMMAND:
		if (inputLen == 1) {
			handleCommandInput(
				input,
				active,
				cl,
				cmdline,
				cmdlineLen,
				cmdlineShift,
				cwd,
				feedback,
				feedbackExpiration,
				framerate,
				inputMode,
				na,
				noGlowcolor,
				now,
				paused,
				statusbarElems,
				statusbarElem,
				thVision,
				tickrate,
				toolOpts,
				winW,
				winH,
				world,
				worldDraw,
				worldDrawSpaceW,
				worldDrawSpaceH,
				worldName);
		}
		break;
	}
#endif /* BACKEND_SDL */
}

#ifdef BACKEND_SDL
void
handleMouseState(
	struct Client        *cl,
	const float           delta,
	int                  *dragStartX,
	int                  *dragStartY,
	const struct NetAddr  na,
	struct ToolOptions   *toolOpts,
	SDL_Window           *win,
	struct World         *world,
	const size_t          worldAreaW,
	const size_t          worldAreaH,
	SDL_FRect            *worldDst)
{
	SDL_MouseButtonFlags mbf;
	int winW, winH;
	int dx = toolOpts->x;
	int dy = toolOpts->y;
	float x;
	float y;

	mbf = SDL_GetMouseState(&x, &y);
	SDL_GetWindowSize(win, &winW, &winH);

	switch (mbf) {
	case SDL_BUTTON_LMASK:
		useTool(cl, delta, na, *toolOpts, world);
		break;

	case SDL_BUTTON_MMASK:
		if (dx >= world->w ||
		    dy >= world->h) {
			break;
		}

		switch (toolOpts->selTool) {
		case TOOL_BRUSH:
			toolOpts->brushMat = world->dot[dx][dy];
			break;

		case TOOL_SPAWNER:
			toolOpts->spawnerMat = world->dot[dx][dy];
			break;

		case TOOL_ERASER:
		case TOOL_HEATER:
		case TOOL_COOLER:
		case TOOL_COUNT:
			break;
		}
		break;

	case SDL_BUTTON_RMASK:
		worldDst->x = x - *dragStartX;
		worldDst->y = y - *dragStartY;

		handleWorldDstClampX(worldAreaW, worldDst);
		handleWorldDstClampY(worldAreaH, worldDst);
		break;

	case SDL_BUTTON_X1MASK:
	case SDL_BUTTON_X2MASK:
		break;

	default:
		break;
	}
}

#else

void
handleMouseInput(
	const char           *in,
	struct Client        *cl,
	const float           delta,
	int                  *dragStartX,
	int                  *dragStartY,
	bool                 *lmbPressed,
	const struct NetAddr  na,
	struct ToolOptions   *toolOpts,
	struct World         *world,
	struct Rect          *worldDraw)
{
	unsigned int  b;
	size_t        i;
	size_t        lStart = 3;
	char          pressed;
	unsigned int  reportVals[3];
	unsigned int  x;
	unsigned int  y;

	for (i = 0; i < 3; i++) {
		lStart += stringToUint(&in[lStart], &reportVals[i]) + 1;
	}
	b = reportVals[0];
	x = reportVals[1];
	y = reportVals[2];
	x -= 1;
	y -= 1;

	lStart -= 1;
	pressed = in[lStart];

	switch (b) {
	case CSI_MB_LEFT:
	case CSI_MB_LEFT_DRAG:
		toolOpts->x = x + worldDraw->x;
		toolOpts->y = y + worldDraw->y;
		useTool(cl, delta, na, *toolOpts, world);

		if ('M' == pressed) {
			*lmbPressed = true;
		} else {
			*lmbPressed = false;
		}
		break;

	case CSI_MB_HOVER:
		toolOpts->x = x + worldDraw->x;
		toolOpts->y = y + worldDraw->y;
		*lmbPressed = false;
		break;

	case CSI_MB_MIDDLE:
	case CSI_MB_MIDDLE_DRAG:
		if (x >= (unsigned int) world->w ||
		    y >= (unsigned int) world->h) {
			break;
		}

		switch (toolOpts->selTool) {
		case TOOL_BRUSH:
			toolOpts->brushMat = world->dot[x][y];
			break;

		case TOOL_SPAWNER:
			toolOpts->spawnerMat = world->dot[x][y];
			break;

		case TOOL_ERASER:
		case TOOL_HEATER:
		case TOOL_COOLER:
		case TOOL_COUNT:
			break;
		}
		break;

	case CSI_MB_RIGHT:
		*dragStartX = x + worldDraw->x;
		*dragStartY = y + worldDraw->y;
		break;

	case CSI_MB_RIGHT_DRAG:
		worldDraw->x = *dragStartX - x;
		worldDraw->y = *dragStartY - y;

		if (worldDraw->x < 0) {
			worldDraw->x = 0;
		}
		if (worldDraw->y < 0) {
			worldDraw->y = 0;
		}
		if (worldDraw->x > world->w - worldDraw->w) {
			worldDraw->x = world->w - worldDraw->w;
		}
		if (worldDraw->y > world->h - worldDraw->h) {
			worldDraw->y = world->h - worldDraw->h;
		}
		break;

	case CSI_MB_WHEELUP:
		toolRadiusAdd(1, toolOpts);
		break;

	case CSI_MB_WHEELDOWN:
		toolRadiusAdd(-1, toolOpts);
		break;
	}
}
#endif /* BACKEND_SDL */

#ifdef BACKEND_SDL
#else
void
handleNormalCsiInput(
	const char            *in,
	struct Client         *cl,
	const char            *cwd,
	const float            delta,
	const size_t           displaySize,
	const size_t           dotDepth,
	int                   *dragStartX,
	int                   *dragStartY,
	char                 **feedback,
	NSecs                 *feedbackExpiration,
	bool                  *lmbPressed,
	struct NetAddr        *na,
	const bool             noColor,
	const bool             noGlowcolor,
	const NSecs            now,
	size_t                *statusbarElems,
	enum StatusbarElement *statusbarElem,
	const bool             thVision,
	struct ToolOptions    *toolOpts,
	const int              winW,
	struct World          *world,
	struct Rect           *worldDraw,
	const char            *worldName)
{
	if (strcmp(in, CSI_KEY_LEFT) == 0) {
		if (toolOpts->x > 0) {
			toolOpts->x -= 1;
			if (toolOpts->x < worldDraw->x) {
				worldDraw->x -= 1;
			}
		}
	} else if (strcmp(in, CSI_KEY_DOWN) == 0) {
		if (toolOpts->y < world->h - 1) {
			toolOpts->y += 1;
			if (toolOpts->y >= worldDraw->y + worldDraw->h) {
				worldDraw->y += 1;
			}
		}
	} else if (strcmp(in, CSI_KEY_UP) == 0) {
		if (toolOpts->y > 0) {
			toolOpts->y -= 1;
			if (toolOpts->y < worldDraw->y) {
				worldDraw->y -= 1;
			}
		}
	} else if (strcmp(in, CSI_KEY_RIGHT) == 0) {
		if (toolOpts->x < world->w - 1) {
			toolOpts->x += 1;
			if (toolOpts->x >= worldDraw->x + worldDraw->w) {
				worldDraw->x += 1;
			}
		}
	} else if (strcmp(in, CSI_KEY_F5) == 0) {
		commandScreenshot(
			displaySize,
			dotDepth,
			noColor,
			noGlowcolor,
			*toolOpts,
			*world,
			*worldDraw,
			cwd,
			feedback,
			feedbackExpiration,
			now,
			thVision);
	} else if (strcmp(in, CSI_KEY_F6) == 0) {
		commandSaveCore(cwd, *world, worldName);
		setFeedback(feedback, feedbackExpiration, now, "World saved");
	} else if (strcmp(in, CSI_KEY_F7) == 0) {
		quickload(
			cl,
			cwd,
			feedback,
			feedbackExpiration,
			na,
			now,
			world,
			worldName);

		handleStatusbarResize(
			na->host,
			statusbarElems,
			statusbarElem,
			winW,
			worldName);
	} else if (strcmp(in, CSI_KEY_HOME) == 0) {
		toolOpts->x = 0;
		worldDraw->x = 0;
	} else if (strcmp(in, CSI_KEY_END) == 0) {
		toolOpts->x = world->w - 1;
		worldDraw->x = world->w - worldDraw->w;
	} else if (strcmp(in, CSI_KEY_PGUP) == 0) {
		toolOpts->y = 0;
		worldDraw->y = 0;
	} else if (strcmp(in, CSI_KEY_PGDOWN) == 0) {
		toolOpts->y = world->h - 1;
		worldDraw->y = world->h - worldDraw->h;
	} else if (strcmp(in, CSI_KEY_CTRLHOME) == 0) {
		toolOpts->x = 0;
		toolOpts->y = 0;
		worldDraw->x = 0;
		worldDraw->y = 0;
	} else if (strcmp(in, CSI_KEY_CTRLEND) == 0) {
		toolOpts->x = world->w - 1;
		toolOpts->y = world->h - 1;
		worldDraw->x = world->w - worldDraw->w;
		worldDraw->y = world->h - worldDraw->h;
	} else if (in[1] == '[' &&
	           in[2] == '<') {
		handleMouseInput(
			in,
			cl,
			delta,
			dragStartX,
			dragStartY,
			lmbPressed,
			*na,
			toolOpts,
			world,
			worldDraw);
	}
}
#endif /* BACKEND_SDL */

bool
handleNormalInput(
	const char           *in,
#ifdef BACKEND_SDL
	const size_t          worldAreaW,
	const size_t          worldAreaH,
	SDL_FRect            *worldDst,
	const size_t          worldScale,
#else
	struct Rect          *worldDraw,
#endif
	bool                 *active,
	struct Client        *cl,
	const float           delta,
	char                **feedback,
	NSecs                *feedbackExpiration,
	enum InputMode       *inputMode,
	NSecs                *lastKeyUse,
	const struct NetAddr  na,
	const NSecs           now,
	bool                 *paused,
	float                *tickrate,
	bool                 *thVision,
	struct ToolOptions   *toolOpts,
	struct World         *world)
{
	float useToolDelta;

	switch (in[0]) {
	case KEY_QUIT:
		*active = false;
		break;

	case KEY_USE:
		useToolDelta =
			(float) (now - *lastKeyUse) /
			(float) NANOS_PER_SEC;
		if (useToolDelta > KEY_USE_THERMO_CONTINUE_LIMIT) {
			useToolDelta = delta;
		}
		useTool(cl, useToolDelta, na, *toolOpts, world);
		*lastKeyUse = now;
		break;

	case KEY_SWITCH_VISION:
		if (*thVision)
			*thVision = false;
		else
			*thVision = true;
		break;

	case KEY_PREVIOUS_MAT:
		switch (toolOpts->selTool) {
		case TOOL_BRUSH:
			if (toolOpts->brushMat > FIRST_REAL_MAT) {
				toolOpts->brushMat -= 1;
			}
			break;

		case TOOL_SPAWNER:
			if (toolOpts->spawnerMat > MAT_NONE) {
				toolOpts->spawnerMat -= 1;
			}
			break;

		case TOOL_ERASER:
		case TOOL_HEATER:
		case TOOL_COOLER:
		case TOOL_COUNT:
			break;
		}
		break;

	case KEY_FIRST_MAT:
		switch (toolOpts->selTool) {
		case TOOL_BRUSH:
			toolOpts->brushMat = FIRST_REAL_MAT;
			break;

		case TOOL_SPAWNER:
			toolOpts->spawnerMat = MAT_NONE;
			break;

		case TOOL_ERASER:
		case TOOL_HEATER:
		case TOOL_COOLER:
		case TOOL_COUNT:
			break;
		}
		break;

	case KEY_NEXT_MAT:
		switch (toolOpts->selTool) {
		case TOOL_BRUSH:
			if (toolOpts->brushMat < MAT_COUNT - 1) {
				toolOpts->brushMat += 1;
			}
			break;

		case TOOL_SPAWNER:
			if (toolOpts->spawnerMat < MAT_COUNT - 1) {
				toolOpts->spawnerMat += 1;
			}
			break;

		case TOOL_ERASER:
		case TOOL_HEATER:
		case TOOL_COOLER:
		case TOOL_COUNT:
			break;
		}
		break;

	case KEY_LAST_MAT:
		switch (toolOpts->selTool) {
		case TOOL_BRUSH:
			toolOpts->brushMat = MAT_COUNT - 1;
			break;

		case TOOL_SPAWNER:
			toolOpts->spawnerMat = MAT_COUNT - 1;
			break;

		case TOOL_ERASER:
		case TOOL_HEATER:
		case TOOL_COOLER:
		case TOOL_COUNT:
			break;
		}
		break;

	case KEY_BRUSH:
		toolOpts->selTool = TOOL_BRUSH;
		break;

	case KEY_SPAWNER:
		toolOpts->selTool = TOOL_SPAWNER;
		break;

	case KEY_ERASER:
		toolOpts->selTool = TOOL_ERASER;
		break;

	case KEY_HEATER:
		toolOpts->selTool = TOOL_HEATER;
		break;

	case KEY_COOLER:
		toolOpts->selTool = TOOL_COOLER;
		break;

	case KEY_LEFT:
		if (toolOpts->x > 0) {
			toolOpts->x -= 1;
#ifdef BACKEND_SDL
			if (toolOpts->x * -1 > worldDst->x / worldScale) {
				worldDst->x += worldScale;
			}
			handleWorldDstClampX(worldAreaW, worldDst);
#else
			if (toolOpts->x < worldDraw->x) {
				worldDraw->x -= 1;
			}
#endif
		}
		break;

	case KEY_LEFT_MAX:
		toolOpts->x = 0;

#ifdef BACKEND_SDL
		worldDst->x = 0;
#else
		worldDraw->x = 0;
#endif
		break;

	case KEY_DOWN:
		if (toolOpts->y < world->h - 1) {
			toolOpts->y += 1;
#ifdef BACKEND_SDL
			if (toolOpts->y >=
			    (int) ((worldAreaH - worldDst->y) / worldScale)) {
				worldDst->y -= worldScale;
			}
			handleWorldDstClampY(worldAreaH, worldDst);
#else
			if (toolOpts->y >= worldDraw->y + worldDraw->h) {
				worldDraw->y += 1;
			}
#endif
		}
		break;

	case KEY_DOWN_MAX:
		toolOpts->y = world->h - 1;

#ifdef BACKEND_SDL
		worldDst->y = worldAreaH - worldDst->h;
		handleWorldDstClampY(worldAreaH, worldDst);
#else
		worldDraw->y = world->h - worldDraw->h;
#endif
		break;

	case KEY_UP:
		if (toolOpts->y > 0) {
			toolOpts->y -= 1;
#ifdef BACKEND_SDL
			if (toolOpts->y * -1 > worldDst->y / worldScale) {
				worldDst->y += worldScale;
			}
			handleWorldDstClampY(worldAreaH, worldDst);
#else
			if (toolOpts->y < worldDraw->y) {
				worldDraw->y -= 1;
			}
#endif
		}
		break;

	case KEY_UP_MAX:
		toolOpts->y = 0;

#ifdef BACKEND_SDL
		worldDst->y = 0;
#else
		worldDraw->y = 0;
#endif
		break;

	case KEY_RIGHT:
		if (toolOpts->x < world->w - 1) {
			toolOpts->x += 1;
#ifdef BACKEND_SDL
			if (toolOpts->x >=
			    (int) ((worldAreaW - worldDst->x) / worldScale)) {
				worldDst->x -= worldScale;
			}
			handleWorldDstClampX(worldAreaW, worldDst);
#else
			if (toolOpts->x >= worldDraw->x + worldDraw->w) {
				worldDraw->x += 1;
			}
#endif
		}
		break;

	case KEY_RIGHT_MAX:
		toolOpts->x = world->w - 1;

#ifdef BACKEND_SDL
		worldDst->x = worldAreaW - worldDst->w;
		handleWorldDstClampX(worldAreaW, worldDst);
#else
		worldDraw->x = world->w - worldDraw->w;
#endif
		break;

	case KEY_RADIUS_DOWN:
		toolRadiusAdd(-1, toolOpts);
		break;

	case KEY_RADIUS_MIN:
		switch (toolOpts->selTool) {
		case TOOL_BRUSH:
			toolOpts->brushRadius = 0;
			break;

		case TOOL_SPAWNER:
			break;

		case TOOL_ERASER:
			toolOpts->eraserRadius = 0;
			break;

		case TOOL_HEATER:
		case TOOL_COOLER:
			toolOpts->thermoRadius = 0;
			break;

		case TOOL_COUNT:
			break;
		}
		break;

	case KEY_RADIUS_UP:
		toolRadiusAdd(1, toolOpts);
		break;

	case KEY_RADIUS_MAX:
		switch (toolOpts->selTool) {
		case TOOL_BRUSH:
			toolOpts->brushRadius = MAX_RADIUS;
			break;

		case TOOL_SPAWNER:
			break;

		case TOOL_ERASER:
			toolOpts->eraserRadius = MAX_RADIUS;
			break;

		case TOOL_HEATER:
		case TOOL_COOLER:
			toolOpts->thermoRadius = MAX_RADIUS;
			break;

		case TOOL_COUNT:
			break;
		}
		break;

	case '-':
	case KEY_SIMSPEED_DOWN:
		if (NULL != na.host) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				FEEDBACK_FEATURE_DISABLED_NET);
			break;
		}

		if (*tickrate > MIN_TICKRATE) {
			*tickrate /= 2;
		}
		break;

	case KEY_SIMSPEED_MIN:
		if (NULL != na.host) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				FEEDBACK_FEATURE_DISABLED_NET);
			break;
		}

		*tickrate = MIN_TICKRATE;
		break;

	case '+':
	case KEY_SIMSPEED_UP:
		if (NULL != na.host) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				FEEDBACK_FEATURE_DISABLED_NET);
			break;
		}

		if (*tickrate < MAX_TICKRATE) {
			*tickrate *= 2;
		}
		break;

	case KEY_SIMSPEED_MAX:
		if (NULL != na.host) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				FEEDBACK_FEATURE_DISABLED_NET);
			break;
		}

		*tickrate = MAX_TICKRATE;
		break;

	case KEY_CMD:
		*inputMode = IM_COMMAND;
		break;

	case KEY_PAUSE:
		if (NULL != na.host) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				FEEDBACK_FEATURE_DISABLED_NET);
			break;
		}

		if (*paused)
			*paused = false;
		else
			*paused = true;
		break;

	case SIG_INT:
	case SIG_TSTP:
		*active = false;
		break;

	default:
		return false;
		break;
	}

	return true;
}

#ifdef BACKEND_SDL
void
handleResize(
	const size_t        fontSize,
	SDL_Window         *win,
	int                *winW,
	int                *winH,
	size_t             *worldAreaW,
	size_t             *worldAreaH,
	SDL_FRect          *worldDst)
{
	SDL_GetWindowSize(win, winW, winH);
	*worldAreaW = *winW;
	*worldAreaH = (*winH - (fontSize * 2));
	worldDst->x = 0;
	worldDst->y = 0;
}

#else

void
handleResize(
	const size_t            cmdlineLen,
	size_t                 *cmdlineShift,
	char                  **display,
	size_t                 *displaySize,
	const size_t            dotDepth,
	const enum InputMode    inputMode,
	const char             *netHost,
	size_t                 *statusbarElems,
	enum StatusbarElement  *statusbarElem,
	struct ToolOptions     *toolOpts,
	int                    *winW,
	int                    *winH,
	const struct World      world,
	struct Rect            *worldDraw,
	int                    *worldDrawSpaceW,
	int                    *worldDrawSpaceH,
	const char             *worldName)
{
	size_t             a, b;
	char               buf[BUF_SIZE];
	size_t             bufLen;
	size_t             newDisplaySize;
	struct winsize     ws;

	ws = CSI_getSize();
	if (*winW != ws.ws_col ||
	    *winH != ws.ws_row) {
		*winW = ws.ws_col;
		*winH = ws.ws_row;

		handleWorldResize(
			*winW,
			*winH,
			worldDraw,
			worldDrawSpaceW,
			worldDrawSpaceH,
			toolOpts,
			world);

		newDisplaySize =
			(size_t) (
				(float) *winW *
				(float) *winH * (float) DISPLAY_SIZE_MODIFIER) *
			dotDepth;
		if (newDisplaySize > *displaySize) {
			*displaySize = newDisplaySize;
			*display = realloc(*display, *displaySize);
		}

		handleStatusbarResize(
			netHost,
			statusbarElems,
			statusbarElem,
			*winW,
			worldName);

		if (inputMode == IM_COMMAND) {
			handleCmdlineShift(cmdlineLen, cmdlineShift, *winW);
		}
	}
}
#endif /* BACKEND_SDL */

void
handleSimpleCommand(
	const char             *cmdline,
#ifdef BACKEND_SDL
	TTF_Font               *font,
	SDL_Renderer           *renderer,
	const size_t            worldAreaW,
	const size_t            worldAreaH,
	SDL_FRect              *worldDst,
	const size_t            worldScale,
	SDL_Texture           **worldTx,
#else
	const int               winH,
	struct Rect            *worldDraw,
	int                    *worldDrawSpaceW,
	int                    *worldDrawSpaceH,
#endif
	bool                   *active,
	struct Client          *cl,
	const char             *cwd,
	char                  **feedback,
	NSecs                  *feedbackExpiration,
	float                  *framerate,
	struct NetAddr         *na,
	bool                   *noGlowcolor,
	const NSecs             now,
	bool                   *paused,
	size_t                 *statusbarElems,
	enum StatusbarElement  *statusbarElem,
	bool                   *thVision,
	float                  *tickrate,
	struct ToolOptions     *toolOpts,
	int                    *winW,
	struct World           *world,
	char                   *worldName)
{
	int           x, y;

	*feedback = NULL;

	if (strcmp(cmdline, CMD_BRUSH) == 0 ||
	    strcmp(cmdline, CMD_BRUSH_SHORT) == 0) {
		toolOpts->selTool = TOOL_BRUSH;
	} else if (strcmp(cmdline, CMD_CLEAR) == 0 ||
	           strcmp(cmdline, CMD_CLEAR_SHORT) == 0) {
		if (NULL != na->host) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				FEEDBACK_FEATURE_DISABLED_NET);
			return;
		}

		for (x = 0; x < world->w; x++) {
			for (y = 0; y < world->h; y++) {
				WorldClearDot(world, x, y);
			}
		}
	} else if (strcmp(cmdline, CMD_CLEARALL) == 0 ||
	           strcmp(cmdline, CMD_CLEARALL_SHORT) == 0) {
		if (NULL != na->host) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				FEEDBACK_FEATURE_DISABLED_NET);
			return;
		}

		WorldClear(world);
	} else if (strcmp(cmdline, CMD_COOLER) == 0 ||
	           strcmp(cmdline, CMD_COOLER_SHORT) == 0) {
		toolOpts->selTool = TOOL_COOLER;
	} else if (strcmp(cmdline, CMD_DEFAULTS) == 0 ||
	           strcmp(cmdline, CMD_DEFAULTS_SHORT) == 0) {
		if (NULL == na->host) {
			*tickrate = STD_TICKRATE;
		}
		*framerate = STD_FRAMERATE;
		toolOpts->brushRadius = STD_BRUSH_RADIUS;
		toolOpts->eraserRadius = STD_ERASER_RADIUS;
		toolOpts->selTool = STD_SELECTED_TOOL;
		toolOpts->thermoRadius = STD_THERMO_RADIUS;
		toolOpts->thermoRate = STD_THERMO_RATE;
		toolOpts->spawnTemperature = STD_SPAWN_TEMPERATURE;
	} else if (strcmp(cmdline, CMD_DISCONNECT) == 0 ||
	           strcmp(cmdline, CMD_DISCONNECT_SHORT) == 0) {
		if (NULL == na->host) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				"You're already offline.");
			return;
		}

		commandDisconnectCore(cl, na);

		handleStatusbarResize(
#ifdef BACKEND_SDL
			font,
#endif
			na->host,
			statusbarElems,
			statusbarElem,
			*winW,
			worldName);

		setFeedback(
			feedback,
			feedbackExpiration,
			now,
			"You're now offline.");
	} else if (strcmp(cmdline, CMD_ERASER) == 0 ||
	           strcmp(cmdline, CMD_ERASER_SHORT) == 0) {
		toolOpts->selTool = TOOL_ERASER;
	} else if (strcmp(cmdline, CMD_GLOWCOLOR) == 0 ||
	           strcmp(cmdline, CMD_GLOWCOLOR_SHORT) == 0) {
		*noGlowcolor = false;
	} else if (strcmp(cmdline, CMD_HEATER) == 0 ||
	           strcmp(cmdline, CMD_HEATER_SHORT) == 0) {
		toolOpts->selTool = TOOL_HEATER;
	} else if (strcmp(cmdline, CMD_LOAD) == 0 ||
	           strcmp(cmdline, CMD_LOAD_SHORT) == 0) {
		quickload(
			cl,
			cwd,
			feedback,
			feedbackExpiration,
			na,
			now,
			world,
			worldName);
	} else if (strcmp(cmdline, CMD_NEW) == 0) {
		commandDisconnectCore(cl, na);

		commandNew(
#ifdef BACKEND_SDL
			renderer,
			worldAreaW,
			worldAreaH,
			worldDst,
			worldScale,
			worldTx,
#else
			*winW,
			winH,
			worldDraw,
			worldDrawSpaceW,
			worldDrawSpaceH,
#endif
			toolOpts,
			world,
			worldName);

		handleStatusbarResize(
#ifdef BACKEND_SDL
			font,
#endif
			na->host,
			statusbarElems,
			statusbarElem,
			*winW,
			worldName);
	} else if (strcmp(cmdline, CMD_NOGLOWCOLOR) == 0 ||
	           strcmp(cmdline, CMD_NOGLOWCOLOR_SHORT) == 0) {
		*noGlowcolor = true;
	} else if (strcmp(cmdline, CMD_NORMALVISION) == 0 ||
	           strcmp(cmdline, CMD_NORMALVISION_SHORT) == 0) {
		*thVision = false;
	} else if (strcmp(cmdline, CMD_PAUSE) == 0 ||
	           strcmp(cmdline, CMD_PAUSE_SHORT) == 0) {
		if (NULL != na->host) {
			setFeedback(
				feedback,
				feedbackExpiration,
				now,
				FEEDBACK_FEATURE_DISABLED_NET);
			return;
		}

		if (*paused) {
			*paused = false;
		} else {
			*paused = true;
		}
	} else if (strcmp(cmdline, CMD_QUIT) == 0 ||
	           strcmp(cmdline, CMD_QUIT_SHORT) == 0 ||
	           strcmp(cmdline, "exit") == 0) {
		*active = false;
	} else if (strcmp(cmdline, CMD_SAVE) == 0 ||
	           strcmp(cmdline, CMD_SAVE_SHORT) == 0) {
		commandSaveCore(cwd, *world, worldName);
		setFeedback(feedback, feedbackExpiration, now, "World saved");
	} else if (strcmp(cmdline, CMD_SPAWNER) == 0 ||
	           strcmp(cmdline, CMD_SPAWNER_SHORT) == 0) {
		toolOpts->selTool = TOOL_SPAWNER;
	} else if (strcmp(cmdline, CMD_THERMOVISION) == 0 ||
	           strcmp(cmdline, CMD_THERMOVISION_SHORT) == 0) {
		*thVision = true;
	} else {
		setFeedback(
			feedback,
			feedbackExpiration,
			now,
			"Command not recognized.");
	}
}

void
handleStatusbarResize(
#ifdef BACKEND_SDL
	TTF_Font              *font,
#endif
	const char            *netHost,
	size_t                *statusbarElems,
	enum StatusbarElement *statusbarElem,
	const size_t           winW,
	const char            *worldName)
{
	size_t             a, b;
	char               buf[BUF_SIZE];
	size_t             bufLen = 0;
	struct ToolOptions maxcoordsTo = {
		.x = 999,
		.y = 999,
	};
	size_t             sbMaxElems = 0;
	size_t             sbW = 0;

#ifdef BACKEND_SDL
	SDL_Surface *text = NULL;
#endif

	buf[0] = '\0';

	for (a = 0; a < ARRLEN(STATUSBAR_DISPLAY_PRIORITY); a++) {
		/* Here it is important to render the biggest possible
		 * thing, unless it's not expected to change.
		 * Only in that case use real data.
		 */
		bufLen += writeStatusbarElem(
			&buf[bufLen],
			BUF_SIZE - bufLen,
			netHost,
			false,
			STATUSBAR_DISPLAY_PRIORITY[a],
			true,
			120.0,
			maxcoordsTo,
			worldName);

#ifdef BACKEND_SDL
		text = TTF_RenderText_LCD(
			font,
			buf,
			bufLen,
			(SDL_Color) {0},
			(SDL_Color) {0});
		sbW = text->w;
		SDL_DestroySurface(text);
#else
		sbW = bufLen;
#endif

		if (sbW > winW) {
			break;
		}

		bufLen += stringCat(buf, BUF_SIZE, bufLen, STATUSBAR_SEPARATOR);
	}
	sbMaxElems = a;
	*statusbarElems = 0;

	for (a = 0; a < ARRLEN(STATUSBAR_DISPLAY_PRIORITY); a++) {
		for (b = 0; b < sbMaxElems; b++) {
			if (NULL == netHost) {
				if (SBE_NET_HOST ==
				    STATUSBAR_DISPLAY_PRIORITY[b]) {
					continue;
				}
			} else {
				if (SBE_WORLD_NAME ==
				    STATUSBAR_DISPLAY_PRIORITY[b]) {
					continue;
				}
			}

			if (STATUSBAR_DISPLAY_ORDER[a] ==
			    STATUSBAR_DISPLAY_PRIORITY[b]) {
				statusbarElem[*statusbarElems] =
					STATUSBAR_DISPLAY_ORDER[a];
				*statusbarElems += 1;
			}
		}
	}
}

#ifdef BACKEND_SDL
void
handleWorldDstClampX(
	const size_t  worldAreaW,
	SDL_FRect    *worldDst)
{
	if (worldDst->x > 0 ||
	    worldAreaW > worldDst->w) {
		worldDst->x = 0;
	} else if (worldDst->x < worldAreaW - worldDst->w) {
		worldDst->x = worldAreaW - worldDst->w;
	}
}
#endif /* BACKEND_SDL */

#ifdef BACKEND_SDL
void
handleWorldDstClampY(
	const size_t  worldAreaH,
	SDL_FRect    *worldDst)
{
	if (worldDst->y > 0 ||
	    worldAreaH > worldDst->h) {
		worldDst->y = 0;
	} else if (worldDst->y < worldAreaH - worldDst->h) {
		worldDst->y = worldAreaH - worldDst->h;
	}
}
#endif /* BACKEND_SDL */

void
handleWorldResize(
#ifdef BACKEND_SDL
	SDL_Renderer        *renderer,
	SDL_FRect           *worldDst,
	const size_t         worldScale,
	SDL_Texture        **worldTx,
#else
	const int            winW,
	const int            winH,
	struct Rect         *worldDraw,
	int                 *worldDrawSpaceW,
	int                 *worldDrawSpaceH,
#endif
	struct ToolOptions  *toolOpts,
	const struct World   world)
{
	toolOpts->x = 0;
	toolOpts->y = 0;

#ifdef BACKEND_SDL
	worldDst->x = 0;
	worldDst->y = 0;
	worldDst->w = world.w * worldScale;
	worldDst->h = world.h * worldScale;
	SDL_DestroyTexture(*worldTx);
	*worldTx = SDL_CreateTexture(
		renderer,
		SDL_PIXELFORMAT_RGBA8888,
		SDL_TEXTUREACCESS_TARGET,
		world.w, world.h);
	SDL_SetTextureScaleMode(*worldTx, SDL_SCALEMODE_PIXELART);
#else
	worldDraw->x = 0;
	worldDraw->y = 0;
	worldDraw->w = winW;
	worldDraw->h = winH - 2;
	*worldDrawSpaceW = 0;
	*worldDrawSpaceH = 0;

	if (world.w <= winW) {
		worldDraw->w = world.w;
		*worldDrawSpaceW = winW - world.w;
	}

	if (world.h <= winH - 2) {
		worldDraw->h = world.h;
		*worldDrawSpaceH = winH - 2 - world.h;
	}
#endif /* BACKEND_SDL */
}

void
netTick(
	struct Client          *cl,
	char                  **feedback,
	NSecs                  *feedbackExpiration,
#ifdef BACKEND_SDL
	TTF_Font               *font,
#endif
	struct NetAddr         *na,
	const NSecs             now,
	size_t                 *statusbarElems,
	enum StatusbarElement  *statusbarElem,
	float                  *tickrate,
	const int               winW,
	struct World           *world,
	const char             *worldName,
	float                  *worldTemperature)
{
	if (ClientTick(cl, now, tickrate, world, worldTemperature) != NE_OKAY) {
		NetAddrFree(na);
		handleStatusbarResize(
#ifdef BACKEND_SDL
			font,
#endif
			na->host,
			statusbarElems,
			statusbarElem,
			winW,
			worldName);

		setFeedback(
			feedback,
			feedbackExpiration,
			now,
			"Disconnected from server.");
	}
}

void
quickload(
	struct Client   *cl,
	const char      *cwd,
	char           **feedback,
	NSecs           *feedbackExpiration,
	struct NetAddr  *na,
	const NSecs      now,
	struct World    *world,
	const char      *worldName)
{
	struct World tempworld;

	commandLoadCore(cl, cwd, na, &tempworld, worldName);
	if (0 == tempworld.w ||
	    0 == tempworld.h) {
		setFeedback(
			feedback,
			feedbackExpiration,
			now,
			"World could not be loaded.");
		return;
	}
	WorldFree(world);
	*world = tempworld;
}

#ifdef BACKEND_SDL
#else
size_t
renderDot(
	char               *out,
	const size_t        outSize,
	const struct Rgba   color,
	const struct World  world,
	const int           x,
	const int           y)
{
	size_t written = 0;

	if (world.spawner[x][y] == true) {
		written += CSI_colorToString(
			SPAWNER_R,
			SPAWNER_G,
			SPAWNER_B,
			true,
			&out[written],
			outSize - written);
		out[written] = 'O';
		written += 1;
	} else if (world.dot[x][y] == MAT_NONE) {
		written += CSI_colorToString(
			255,
			255,
			255,
			true,
			&out[written],
			outSize - written);
		out[written] = ' ';
		written += 1;
	} else {
		written += CSI_colorToString(
			color.r,
			color.g,
			color.b,
			true,
			&out[written],
			outSize - written);
		out[written] = DOT_APPEARANCE[world.state[x][y]];
		written += 1;
	}

	out[written] = '\0';
	return written;
}
#endif /* BACKEND_SDL */

#ifdef BACKEND_SDL
#else
size_t
renderDotNoColor(
	char               *out,
	const struct World  world,
	const int           x,
	const int           y)
{
	size_t written = 0;

	if (world.spawner[x][y] == true) {
		out[written] = 'O';
		written += 1;
	} else if (world.dot[x][y] == MAT_NONE) {
		out[written] = ' ';
		written += 1;
	} else {
		out[written] = DOT_APPEARANCE[world.state[x][y]];
		written += 1;
	}

	out[written] = '\0';
	return written;
}
#endif /* BACKEND_SDL */

#ifdef BACKEND_SDL
void
renderWorld(
	const bool          noGlowcolor,
	SDL_Renderer       *r,
	const bool          thVision,
	struct ToolOptions  toolOpts,
	const struct World  world)
{
	int         alpha;
	struct Rgba dc;
	int         toolRadius = 0;
	SDL_FRect   tool;
	int         x, y;

	if (thVision) {
		for (x = 0; x < world.w; x++) {
			for (y = 0; y < world.h; y++) {
				/* The following hack is sponsored
				 * by optimization so that we avoid an if.
				 * World dot * 255 is always 0 for mat none,
				 * and always 255 (full alpha) for every other,
				 * due to uint8_t overflow.
				 */
				alpha = 255 * world.dot[x][y];

				dc = getThermalDotColor(world, x, y);
				dc.a = alpha;
				SDL_SetRenderDrawColor(r, dc.r, dc.g, dc.b, dc.a);
				SDL_RenderPoint(r, x, y);
			}
		}
	} else if (noGlowcolor) {
		for (x = 0; x < world.w; x++) {
			for (y = 0; y < world.h; y++) {
				dc = getNormalDotColorSimple(world, x, y);
				SDL_SetRenderDrawColor(r, dc.r, dc.g, dc.b, dc.a);
				SDL_RenderPoint(r, x, y);
			}
		}
	} else {
		for (x = 0; x < world.w; x++) {
			for (y = 0; y < world.h; y++) {
				if (MAT_NONE == world.dot[x][y]) {
					dc = (struct Rgba) {
						.r = 0,
						.g = 0,
						.b = 0,
						.a = SDL_ALPHA_OPAQUE,
					};
				} else {
					dc = getNormalDotColor(world, x, y);
				}
				SDL_SetRenderDrawColor(r, dc.r, dc.g, dc.b, dc.a);
				SDL_RenderPoint(r, x, y);
			}
		}
	}

	SDL_SetRenderDrawColor(r, SPAWNER_R, SPAWNER_G, SPAWNER_B, SPAWNER_A);
	for (x = 0; x < world.w; x++) {
		for (y = 0; y < world.h; y++) {
			if (world.spawner[x][y]) {
				SDL_RenderPoint(r, x, y);
			}
		}
	}

	switch (toolOpts.selTool) {
	case TOOL_BRUSH:
		toolRadius = toolOpts.brushRadius;
		break;
	case TOOL_SPAWNER:
		toolRadius = 0;
		break;
	case TOOL_ERASER:
		toolRadius = toolOpts.eraserRadius;
		break;
	case TOOL_HEATER:
	case TOOL_COOLER:
		toolRadius = toolOpts.thermoRadius;
		break;
	case TOOL_COUNT:
		break;
	}

	tool.x = toolOpts.x - toolRadius;
	tool.y = toolOpts.y - toolRadius;
	tool.w = toolRadius * 2 + 1;
	tool.h = toolRadius * 2 + 1;

	SDL_SetRenderDrawColor(
		r,
		TOOL_HOVER_R,
		TOOL_HOVER_G,
		TOOL_HOVER_B,
		TOOL_HOVER_A);
	SDL_RenderFillRect(r, &tool);
}

#else

size_t
renderWorld(
	char               *out,
	const size_t        outSize,
	const size_t        dotDepth,
	const bool          noColor,
	const bool          noGlowcolor,
	const bool          thVision,
	struct ToolOptions  toolOpts,
	const struct World  world,
	const struct Rect   worldDraw,
	const int           worldDrawSpaceW,
	const int           worldDrawSpaceH)
{
	int    toolRadius = 0;
	int    toolX1 = 0;
	int    toolY1 = 0;
	int    toolX2 = 0;
	int    toolY2 = 0;
	size_t written = 0;
	int    x, y;

	if (thVision) {
		if (noColor) {
			DOT_RENDER_LOOP_NO_COLOR
		} else {
			DOT_RENDER_LOOP(getThermalDotColor(world, x, y))
		}
	} else if (noGlowcolor) {
		if (noColor) {
			DOT_RENDER_LOOP_NO_COLOR
		} else {
			DOT_RENDER_LOOP(getNormalDotColorSimple(world, x, y))
		}
	} else {
		if (noColor) {
			DOT_RENDER_LOOP_NO_COLOR
		} else {
			DOT_RENDER_LOOP(getNormalDotColor(world, x, y))
		}
	}

	switch (toolOpts.selTool) {
	case TOOL_BRUSH:
		toolRadius = toolOpts.brushRadius;
		break;
	case TOOL_SPAWNER:
		toolRadius = 0;
		break;
	case TOOL_ERASER:
		toolRadius = toolOpts.eraserRadius;
		break;
	case TOOL_HEATER:
	case TOOL_COOLER:
		toolRadius = toolOpts.thermoRadius;
		break;
	case TOOL_COUNT:
		break;
	}

	toolX1 = toolOpts.x - toolRadius - worldDraw.x;
	if (toolX1 < 0)
		toolX1 = 0;

	toolY1 = toolOpts.y - toolRadius - worldDraw.y;
	if (toolY1 < 0)
		toolY1 = 0;

	toolX2 = toolOpts.x + toolRadius + 1 - worldDraw.x;
	if (toolX2 >= worldDraw.w)
		toolX2 = worldDraw.w;

	toolY2 = toolOpts.y + toolRadius + 1 - worldDraw.y;
	if (toolY2 >= worldDraw.h)
		toolY2 = worldDraw.h;

	for (x = toolX1; x < toolX2; x++) {
		for (y = toolY1; y < toolY2; y++) {
			out[
				((y * worldDraw.w) + x + 1) *
				dotDepth +
				(y * worldDrawSpaceW) -
				1] = '^';
		}
	}

	return written;
}
#endif /* BACKEND_SDL */

void
setFeedback(
	char          **feedback,
	NSecs          *feedbackExpiration,
	const NSecs     now,
	char           *str)
{
	*feedback = str;
	*feedbackExpiration = now + (NANOS_PER_SEC * FEEDBACK_LIFETIME);
}

void
toolRadiusAdd(
	const int           radiusChange,
	struct ToolOptions *toolOpts)
{
	int  *target = NULL;

	switch (toolOpts->selTool) {
	case TOOL_BRUSH:
		target = &toolOpts->brushRadius;
		break;

	case TOOL_SPAWNER:
		return;
		break;

	case TOOL_ERASER:
		target = &toolOpts->eraserRadius;
		break;

	case TOOL_HEATER:
	case TOOL_COOLER:
		target = &toolOpts->thermoRadius;
		break;

	case TOOL_COUNT:
		break;
	}

	*target += radiusChange;
	if (*target < 0) {
		*target = 0;
	} else if (*target > MAX_RADIUS) {
		*target = MAX_RADIUS;
	}
}

struct ToolOptions
ToolOptionsNew(void)
{
	struct ToolOptions ret = {
		.brushMat = FIRST_REAL_MAT,
		.brushRadius = STD_BRUSH_RADIUS,
		.eraserRadius = STD_ERASER_RADIUS,
		.selTool = STD_SELECTED_TOOL,
		.spawnTemperature = STD_SPAWN_TEMPERATURE,
		.spawnerMat = FIRST_REAL_MAT,
		.thermoRadius = STD_THERMO_RADIUS,
		.thermoRate = STD_THERMO_RATE,
		.x = 0,
		.y = 0,
	};
	return ret;
}

void
useTool(
	struct Client        *cl,
	const float           delta,
	const struct NetAddr  na,
	struct ToolOptions    toolOpts,
	struct World         *world)
{
	if (NULL != na.host) {
		switch (toolOpts.selTool) {
		case TOOL_BRUSH:
			ClientUseBrush(
				cl,
				toolOpts.brushMat,
				toolOpts.spawnTemperature,
				toolOpts.x,
				toolOpts.y,
				toolOpts.brushRadius);
			break;

		case TOOL_SPAWNER:
			ClientUseSpawner(
				cl,
				toolOpts.spawnerMat,
				toolOpts.x,
				toolOpts.y);
			break;

		case TOOL_ERASER:
			ClientUseEraser(
				cl,
				toolOpts.x,
				toolOpts.y,
				toolOpts.eraserRadius);
			break;

		case TOOL_HEATER:
			ClientUseHeater(
				cl,
				toolOpts.thermoRate * delta,
				toolOpts.x,
				toolOpts.y,
				toolOpts.thermoRadius);
			break;

		case TOOL_COOLER:
			ClientUseCooler(
				cl,
				toolOpts.thermoRate * delta,
				toolOpts.x,
				toolOpts.y,
				toolOpts.thermoRadius);
			break;

		case TOOL_COUNT:
			break;
		}
	}

	switch (toolOpts.selTool) {
	case TOOL_BRUSH:
		WorldUseBrush(
			world,
			toolOpts.brushMat,
			toolOpts.spawnTemperature,
			toolOpts.x,
			toolOpts.y,
			toolOpts.brushRadius);
		break;

	case TOOL_SPAWNER:
		if (toolOpts.x >= world->w ||
		    toolOpts.y >= world->h) {
			return;
		}
		world->spawner[toolOpts.x][toolOpts.y] = true;
		world->spawnerMat[toolOpts.x][toolOpts.y] = toolOpts.spawnerMat;
		break;

	case TOOL_ERASER:
		WorldUseEraser(
			world,
			toolOpts.x,
			toolOpts.y,
			toolOpts.eraserRadius);
		break;

	case TOOL_HEATER:
		WorldUseHeater(
			world,
			toolOpts.thermoRate * delta,
			toolOpts.x,
			toolOpts.y,
			toolOpts.thermoRadius);
		break;

	case TOOL_COOLER:
		WorldUseCooler(
			world,
			toolOpts.thermoRate * delta,
			toolOpts.x,
			toolOpts.y,
			toolOpts.thermoRadius);
		break;

	case TOOL_COUNT:
		break;
	}
}

void
worldNameFromPath(
	char         *path,
	char         *worldName,
	const size_t  worldNameSize)
{
	size_t a = 0;
	size_t b = 0;
	size_t i;
	size_t pathLen = strlen(path);
	char   temp;

	for (i = pathLen; i > 0; i--) {
		if ('.' == path[i]) {
			b = i;
			continue;
		}
		if (PATH_DELIM[0] == path[i]) {
			a = i + 1;
			break;
		}
	}

	temp = path[b];
	path[b] = '\0';
	stringCopy(worldName, worldNameSize, &path[a]);
	path[b] = temp;
}

size_t
writeStatusbarElem(
	char                        *out,
	const size_t                 outSize,
	const char                  *netHost,
	const bool                   paused,
	const enum StatusbarElement  sbe,
	const bool                   thVision,
	const float                  tickrate,
	struct ToolOptions           toolOpts,
	const char                  *worldName)
{
	char  *vision = NULL;
	size_t written = 0;

	switch (sbe) {
	case SBE_WORLD_NAME:
		written += stringCat(out, outSize, written, worldName);
		break;

	case SBE_COORDS:
		written += stringCat(
			out,
			outSize,
			written,
			NUMBERSTRING[toolOpts.x]);
		out[written] = ',';
		written += 1;
		written += stringCat(
			out,
			outSize,
			written,
			NUMBERSTRING[toolOpts.y]);
		break;

	case SBE_VIEW:
		if (thVision) {
			vision = "Thermal";
		} else {
			vision = "Normal";
		}

		written += stringCat(out, outSize, written, "View:");
		written += stringCat(out, outSize, written, vision);
		break;

	case SBE_SPEED:
		written += stringCat(out, outSize, written, "Speed:");
		if (paused) {
			written += stringCat(out, outSize, written, "None");
		} else {
			written += stringCat(
				out,
				outSize,
				written,
				NUMBERSTRING[(int) tickrate]);
			written += stringCat(out, outSize, written, "/s");
		}
		break;

	case SBE_NET_HOST:
		if (NULL != netHost) {
			written += stringCat(out, outSize, written, netHost);
		}
		break;

	case SBE_COUNT:
		break;
	}

	return written;
}

size_t
writeToolHint(
	char                     *out,
	const size_t              outSize,
	const struct ToolOptions  toolOpts)
{
	size_t written = 0;

	written += stringCat(
		out,
		outSize,
		written,
		TOOL_NAME[toolOpts.selTool]);

	if (toolOpts.selTool == TOOL_BRUSH) {
		written += stringCat(out, outSize, written, " ");
		written += stringCat(
			out,
			outSize,
			written,
			MAT_NAME[toolOpts.brushMat]);
	} else if (toolOpts.selTool == TOOL_SPAWNER) {
		written += stringCat(out, outSize, written, " ");
		written += stringCat(
			out,
			outSize,
			written,
			MAT_NAME[toolOpts.spawnerMat]);
	}

	return written;
}

bool
mainInit(
#ifdef BACKEND_SDL
              TTF_Font              **font,
              const char             *fontPath,
              const size_t            fontSize,
              SDL_Renderer          **renderer,
              SDL_Window            **win,
              size_t                 *worldAreaW,
              size_t                 *worldAreaH,
              SDL_FRect              *worldDst,
#else
              const size_t            cmdlineLen,
              size_t                 *cmdlineShift,
              char                  **display,
              size_t                 *displaySize,
              size_t                 *dotDepth,
              const enum InputMode    inputMode,
              const bool              noColor,
              struct ToolOptions     *toolOpts,
              const struct World      world,
              struct Rect            *worldDraw,
              int                    *worldDrawSpaceW,
              int                    *worldDrawSpaceH,
#endif /* BACKEND_SDL */
              struct Client          *cl,
              char                   *cwd,
              const struct NetAddr    na,
              size_t                 *statusbarElems,
              enum StatusbarElement  *statusbarElem,
              int                    *winW,
              int                    *winH,
              char                   *worldInitPath,
              char                   *worldName)
{
	size_t i;
	bool   ok = false;

	getcwd(cwd, PATH_SIZE);

	hawpsCoreInit();
	hawpsExtraInit();

	*cl = ClientNew();

	if (NULL == worldInitPath) {
		stringCopy(worldName, WORLDNAME_SIZE, WORLDNAME_NEW);
	} else {
		worldNameFromPath(worldInitPath, worldName, WORLDNAME_SIZE);
	}

#ifdef BACKEND_SDL
	// TODO add proper identifier
	SDL_SetAppMetadata(APP_NAME, APP_VERSION, "lol.69." APP_NAME);

	if (!SDL_Init(SDL_INIT_EVENTS | SDL_INIT_VIDEO)) {
		fprintf(stderr, "%s\n", SDL_GetError());
		return false;
	}

	if (!TTF_Init()) {
		fprintf(stderr, "%s\n", SDL_GetError());
		return false;
	}

	if (NULL != fontPath) {
		*font = TTF_OpenFont(fontPath, fontSize);
	} else {
		for (i = 0; i < ARRLEN(FONTPATH); i++) {
			*font = TTF_OpenFont(FONTPATH[i], fontSize);
			if (NULL != *font) {
				break;
			}
		}
	}

	if (NULL == *font) {
		fprintf(stderr, "Font couldn't be opened\n%s\n", SDL_GetError());
		return false;
	}
	TTF_SetFontDirection(*font, TTF_DIRECTION_LTR);
	TTF_SetFontLanguage(*font, "en");

	ok = SDL_CreateWindowAndRenderer(
		APP_NAME_FORMAL,
		SDL_WIN_WIDTH,
		SDL_WIN_HEIGHT,
		SDL_WINDOW_RESIZABLE,
		win, renderer);
	if (!ok) {
		fprintf(stderr, "%s\n", SDL_GetError());
		return false;
	}
	*winW = SDL_WIN_WIDTH;
	*winH = SDL_WIN_HEIGHT;

	SDL_SetRenderDrawBlendMode(*renderer, SDL_BLENDMODE_BLEND);
	SDL_StartTextInput(*win);

	handleResize(
		fontSize,
		*win,
		winW,
		winH,
		worldAreaW,
		worldAreaH,
		worldDst);
	handleStatusbarResize(
		*font,
		na.host,
		statusbarElems,
		statusbarElem,
		*winW,
		worldName);
#else
	CSI_setRaw();
	fputs(CSI_CLEAR, stdout);

	if (noColor) {
		*dotDepth = 1;
	} else {
		*dotDepth = CSI_COLORSTRING_LEN + 1;
	}

	/* we love hacks
	 * handleResize ONLY reallocs for performance */
	*display = malloc(1);
	if (NULL == *display) {
		fprintf(stderr, "Could not allocate memory\n");
		return false;
	}

	handleResize(
		cmdlineLen,
		cmdlineShift,
		display,
		displaySize,
		*dotDepth,
		inputMode,
		na.host,
		statusbarElems,
		statusbarElem,
		toolOpts,
		winW,
		winH,
		world,
		worldDraw,
		worldDrawSpaceW,
		worldDrawSpaceH,
		worldName);
#endif /* BACKEND_SDL */

	return true;
}

int
main(int    argc,
     char **argv)
{
	bool                   active = true;
	bool                   autosaveAll = false;
	bool                   autosaveNone = false;
	struct Client          cl;
	char                   cmdline[CMDLINE_SIZE];
	size_t                 cmdlineLen = 0;
	char                   cwd[PATH_SIZE];
	float                  delta = 0.0;
	int                    dragStartX = 0;
	int                    dragStartY = 0;
	char                  *feedback = NULL;
	NSecs                  feedbackExpiration = 0;
	FILE                  *file = NULL;
	float                  framerate = STD_FRAMERATE;
	enum InputMode         inputMode = IM_NORMAL;
	bool                   paused = false;
	NSecs                  lastAutosave = 0;
	NSecs                  lastInput = 0;
	NSecs                  lastFrame = 0;
	NSecs                  lastKeyUse = 0;
	NSecs                  lastTick = 0;
	struct NetAddr         na;
	bool                   noGlowcolor = false;
	NSecs                  now = 0;
	bool                   ok = false;
	size_t                 statusbarElems = 0;
	enum StatusbarElement  statusbarElem[ARRLEN(STATUSBAR_DISPLAY_PRIORITY)];
	bool                   thVision = false;
	float                  tickrate = STD_TICKRATE;
	struct ToolOptions     toolOpts;
	int                    winW = 0;
	int                    winH = 0;
	struct World           world;
	char                  *worldInitPath = NULL;
	char                   worldName[WORLDNAME_SIZE];

#ifdef BACKEND_SDL
	SDL_Renderer *renderer = NULL;
	TTF_Font     *font = NULL;
	char         *fontPath = NULL;
	size_t        fontSize = STD_FONT_SIZE;
	size_t        i;
	SDL_Window   *win = NULL;
	size_t        worldAreaW = 0; /* how much space is allocated to display the world */
	size_t        worldAreaH = 0; /* how much space is allocated to display the world */
	SDL_FRect     worldDst = {
		.x = 0, /* scroll x */
		.y = 0, /* scroll y */
		.w = 0, /* entire world, scaled up */
		.h = 0, /* entire world, scaled up */
	};
	size_t        worldScale = STD_WORLD_SCALE;
	SDL_Texture  *worldTx = NULL;
#else
	size_t       cmdlineShift = 0;
	char        *display = NULL;
	size_t       displaySize = 0;
	size_t       dotDepth = 0;
	bool         lmbPressed = false;
	bool         noColor = false;
	struct Rect  worldDraw = {
		.x = 0,
		.y = 0,
		.w = 0,
		.h = 0,
	};
	int          worldDrawSpaceW = 0; /* how much space comes after the world display */
	int          worldDrawSpaceH = 0; /* how much space comes after the world display */
#endif

	cmdline[0] = '\0';
	na = NetAddrNew();
	toolOpts = ToolOptionsNew();
	memset(&world, 0, sizeof(world));

	ok = handleArgs(
		argc,
		argv,
#ifdef BACKEND_SDL
		&fontPath,
		&fontSize,
		&worldScale,
#else
		&noColor,
#endif
		&autosaveAll,
		&autosaveNone,
		&framerate,
		&na,
		&noGlowcolor,
		&tickrate,
		&toolOpts,
		&worldInitPath);
	if (!ok) {
		return 0;
	}

	ok = mainInit(
#ifdef BACKEND_SDL
		&font,
		fontPath,
		fontSize,
		&renderer,
		&win,
		&worldAreaW,
		&worldAreaH,
		&worldDst,
#else
		cmdlineLen,
		&cmdlineShift,
		&display,
		&displaySize,
		&dotDepth,
		inputMode,
		noColor,
		&toolOpts,
		world,
		&worldDraw,
		&worldDrawSpaceW,
		&worldDrawSpaceH,
#endif /* BACKEND_SDL */
		&cl,
		cwd,
		na,
		&statusbarElems,
		statusbarElem,
		&winW,
		&winH,
		worldInitPath,
		worldName);
	if (!ok) {
		goto cleanup;
	}

	now = getNow();

	if (na.host != NULL) {
		commandConnect(
#ifdef BACKEND_SDL
			font,
			renderer,
			&worldDst,
			worldScale,
			&worldTx,
#else
			winH,
			&worldDraw,
			&worldDrawSpaceW,
			&worldDrawSpaceH,
#endif
			&cl,
			&feedback,
			&feedbackExpiration,
			&na,
			now,
			&statusbarElems,
			statusbarElem,
			&toolOpts,
			winW,
			&world,
			worldName);
	}

	if (0 == world.w ||
	    0 == world.h) {
		if (NULL != worldInitPath) {
			file = fopen(worldInitPath, "r");
			if (NULL == file) {
				fprintf(
					stderr,
					"Could not load world, "
					"given via argument\n");
				goto cleanup;
			}

			world = WorldLoad(file);
			fclose(file);
		} else {
			commandLoadCore(&cl, cwd, &na, &world, WORLDNAME_NEW);
		}

		if (0 == world.w ||
		    0 == world.h) {
			commandNew(
#ifdef BACKEND_SDL
				renderer,
				worldAreaW,
				worldAreaH,
				&worldDst,
				worldScale,
				&worldTx,
#else
				winW,
				winH,
				&worldDraw,
				&worldDrawSpaceW,
				&worldDrawSpaceH,
#endif
				&toolOpts,
				&world,
				worldName);
		}
	}

	handleWorldResize(
#ifdef BACKEND_SDL
		renderer,
		&worldDst,
		worldScale,
		&worldTx,
#else
		winW,
		winH,
		&worldDraw,
		&worldDrawSpaceW,
		&worldDrawSpaceH,
#endif
		&toolOpts,
		world);

	while (active) {
		now = getNow();
		delta = (float) (now - lastInput) / (float) NANOS_PER_SEC;

		lastInput = now;

		handleInput(
#ifdef BACKEND_SDL
			font,
			fontSize,
			renderer,
			win,
			&winH,
			&worldAreaW,
			&worldAreaH,
			&worldDst,
			worldScale,
			&worldTx,
#else
			&cmdlineShift,
			displaySize,
			dotDepth,
			&lmbPressed,
			noColor,
			winH,
			&worldDraw,
			&worldDrawSpaceW,
			&worldDrawSpaceH,
#endif
			&active,
			&cl,
			cmdline,
			&cmdlineLen,
			cwd,
			delta,
			&dragStartX,
			&dragStartY,
			&feedback,
			&feedbackExpiration,
			&framerate,
			&inputMode,
			&lastKeyUse,
			&na,
			&noGlowcolor,
			now,
			&paused,
			&statusbarElems,
			statusbarElem,
			&tickrate,
			&thVision,
			&toolOpts,
			&winW,
			&world,
			worldName);

#ifdef BACKEND_SDL
#else
		if (lmbPressed) {
			useTool(&cl, delta, na, toolOpts, &world);
		}
#endif
		if (now - lastTick >= (NSecs) (NANOS_PER_SEC / tickrate)) {
			lastTick = now;

			if (NULL != na.host) {
				netTick(
					&cl,
					&feedback,
					&feedbackExpiration,
#ifdef BACKEND_SDL
					font,
#endif
					&na,
					now,
					&statusbarElems,
					statusbarElem,
					&tickrate,
					winW,
					&world,
					worldName,
					&toolOpts.spawnTemperature);
			}

			WorldUpdate(&world, toolOpts.spawnTemperature);

			if (!paused) {
				WorldSim(&world);
			}

			if (now - lastAutosave >=
			    NANOS_PER_SEC * AUTOSAVE_INTERVAL) {
				handleAutosave(
					autosaveAll,
					autosaveNone,
					cwd,
					&lastAutosave,
					now,
					world,
					worldName);
			}
		}

		if (now - lastFrame >= (NSecs) (NANOS_PER_SEC / framerate)) {
			lastFrame = now;

			if (now > feedbackExpiration) {
				feedback = NULL;
			}

#ifdef BACKEND_SDL
			draw(
				cmdline,
				feedback,
				font,
				fontSize,
				inputMode,
				na.host,
				noGlowcolor,
				paused,
				statusbarElems,
				statusbarElem,
				thVision,
				tickrate,
				toolOpts,
				renderer,
				world,
				worldDst,
				worldName,
				worldTx);
#else
			handleResize(
				cmdlineLen,
				&cmdlineShift,
				&display,
				&displaySize,
				dotDepth,
				inputMode,
				na.host,
				&statusbarElems,
				statusbarElem,
				&toolOpts,
				&winW,
				&winH,
				world,
				&worldDraw,
				&worldDrawSpaceW,
				&worldDrawSpaceH,
				worldName);

			draw(
				cmdline,
				cmdlineLen,
				cmdlineShift,
				display,
				displaySize,
				dotDepth,
				feedback,
				inputMode,
				na.host,
				noColor,
				noGlowcolor,
				paused,
				statusbarElems,
				statusbarElem,
				tickrate,
				thVision,
				toolOpts,
				winW,
				world,
				worldDraw,
				worldDrawSpaceW,
				worldDrawSpaceH,
				worldName);
#endif /* BACKEND_SDL */
		}
	}

	handleAutosave(
		autosaveAll,
		autosaveNone,
		cwd,
		&lastAutosave,
		now,
		world,
		worldName);

cleanup:
#ifdef BACKEND_SDL
	SDL_DestroyTexture(worldTx);
	SDL_StopTextInput(win);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(win);
	TTF_CloseFont(font);
	TTF_Quit();
	SDL_Quit();
#else
	CSI_setNormal();
	fputs(CSI_CLEAR, stdout);
	fputs(CSI_FG_DEFAULT, stdout);
	fputs(CSI_BG_DEFAULT, stdout);

	if (NULL != display) {
		free(display);
	}
#endif

	WorldFree(&world);
	ClientFree(&cl);
	NetAddrFree(&na);

	return 0;
}
