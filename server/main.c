/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2024 - 2026  Andy Frank Schoknecht
 */

#define HAWPS_IMPL
#include <fcntl.h>
#include <float.h>
#include <hawps_core.h>
#include <hawps_extra.h>
#include <stdint.h>

#include "config.h"

/* Macros
 */

/* Constant defines
 */

#define CMD_HELP                    "help"
#define CMD_HELP_SHORT              "h"
#define CMD_BAN                     "ban"
#define CMD_BAN_SHORT               "b"
#define CMD_BANIP                   "banip"
#define CMD_BANIP_SHORT             "bip"
#define CMD_KICK                    "kick"
#define CMD_KICK_SHORT              "k"
#define CMD_LIST                    "list"
#define CMD_LIST_SHORT              "l"
#define CMD_NET_SENDRATE            "netsendrate"
#define CMD_NET_SENDRATE_SHORT      "nsr"
#define CMD_QUIT                    "quit"
#define CMD_QUIT_SHORT              "q"
#define CMD_SAVE                    "save"
#define CMD_SAVE_SHORT              "sv"
#define CMD_TICKRATE                "tickrate"
#define CMD_TICKRATE_SHORT          "tr"
#define CMD_UNBANIP                 "unbanip"
#define CMD_UNBANIP_SHORT           "ubip"
#define CMD_WORLD_TEMPERATURE       "worldtemperature"
#define CMD_WORLD_TEMPERATURE_SHORT "wldth"

#define FLAG_ABOUT                   "-about"
#define FLAG_ABOUT_SHORT             "-a"
#define FLAG_AUTOSAVE_INTERVAL       "-autosaveinterval"
#define FLAG_AUTOSAVE_INTERVAL_SHORT "-asvi"
#define FLAG_BLACKLIST_PATH          "-blacklistpath"
#define FLAG_BLACKLIST_PATH_SHORT    "-blfp"
#define FLAG_HELP                    "-help"
#define FLAG_HELP_SHORT              "-h"
#define FLAG_LOG_PATH                "-logpath"
#define FLAG_LOG_PATH_SHORT          "-lfp"
#define FLAG_NET_PORT                "-netport"
#define FLAG_NET_PORT_SHORT          "-np"
#define FLAG_NET_SENDRATE            "-netsendrate"
#define FLAG_NET_SENDRATE_SHORT      "-nsr"
#define FLAG_NET_SLOTS               "-netslots"
#define FLAG_NET_SLOTS_SHORT         "-nsl"
#define FLAG_TICKRATE                "-tickrate"
#define FLAG_TICKRATE_SHORT          "-tr"
#define FLAG_VERSION                 "-version"
#define FLAG_VERSION_SHORT           "-v"
#define FLAG_WORLD_PATH              "-worldpath"
#define FLAG_WORLD_PATH_SHORT        "-wldfp"
#define FLAG_WORLD_TEMPERATURE       "-worldtemperature"
#define FLAG_WORLD_TEMPERATURE_SHORT "-wldth"
#define FLAG_WORLD_W                 "-worldwidth"
#define FLAG_WORLD_W_SHORT           "-wldw"
#define FLAG_WORLD_H                 "-worldheight"
#define FLAG_WORLD_H_SHORT           "-wldh"

/* Types
 */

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
"Serious program to distribute *very* convincing physics worldwide.\n"
"Together we will cause a resonance cascade!\n"
"\n"
"Currently, this program is configured at " CONFIGURED_AT ".\n"
"This means the settings' limits and defaults are static.\n"
"Consider saving your preferences as call with flags in a sh file,\n"
"and running that.\n"
"\n";

static const char APP_HELP_COMMANDS[] = "Commands:\n"
"\n"
"    You can enter these commands into the internal command line.\n"
"    There is a short and a long variant for most commands.\n"
"    Some accept arguments.\n"
"\n"
"    " CMD_HELP_SHORT " " CMD_HELP "\n"
"        Prints this text. Duh.\n"
"\n"
"    " CMD_BAN_SHORT " " CMD_BAN " TEXT\n"
"        Removes nasty people from your space via given IP address... forever.\n"
"\n"
"    " CMD_BANIP_SHORT " " CMD_BANIP " TEXT\n"
"        Keeps nasty people from your space via given IP address.\n"
"        You can give either a full IP address or an incomplete one,\n"
"        which acts as a subnet ban.\n"
"        Banning 'a00:' for example bans every addressing starting like this.\n"
"\n"
"    " CMD_KICK_SHORT " " CMD_KICK " TEXT\n"
"        Removes nasty people from your space via given IP address.\n"
"\n"
"    " CMD_LIST_SHORT " " CMD_LIST "\n"
"        Lists every currently connected client and some info.\n"
"\n"
"    " CMD_NET_SENDRATE_SHORT " " CMD_NET_SENDRATE " DECIMAL\n"
"        Sets the rate for updating each client's world per second.\n"
"        Consider touching this only if absolutely necessary.\n"
"\n"
"    " CMD_QUIT_SHORT " " CMD_QUIT "\n"
"        Gracefully shuts down the server.\n"
"\n"
"    " CMD_SAVE_SHORT " " CMD_SAVE "\n"
"        Saves the current world state.\n"
"\n"
"    " CMD_TICKRATE_SHORT " " CMD_TICKRATE " DECIMAL\n"
"        Sets the updaterate of the server and world simulations per second,\n"
"        affecting the visible speed of the simulation.\n"
"\n"
"    " CMD_UNBANIP_SHORT " " CMD_UNBANIP " TEXT\n"
"        Redeems people from your shitlist via given IP address.\n"
"\n"
"    " CMD_WORLD_TEMPERATURE_SHORT " " CMD_WORLD_TEMPERATURE " DECIMAL\n"
"        Sets the temperature for dots from spawners, in Kelvin.\n"
"\n";

static const char APP_HELP_FLAGS[] = "Options:\n"
"\n"
"    " FLAG_ABOUT_SHORT " " FLAG_ABOUT "\n"
"        Prints program name, version, license and other info, and exits.\n"
"\n"
"    " FLAG_AUTOSAVE_INTERVAL_SHORT " " FLAG_AUTOSAVE_INTERVAL " NUMBER\n"
"        Sets the time in between each autosave in seconds.\n"
"        If set to zero, autosave will be disabled.\n"
"        Default: %i\n"
"\n"
"    " FLAG_BLACKLIST_PATH_SHORT " " FLAG_BLACKLIST_PATH " TEXT\n"
"        Sets the filepath of the blacklist.\n"
"        This file contains all banned IPs and IP subnets,\n"
"        in a simple newline separated list.\n"
"        Default: '" STD_BLACKLIST_PATH "'\n"
"\n"
"    " FLAG_HELP_SHORT " " FLAG_HELP "\n"
"        Prints this message and exits.\n"
"\n"
"    " FLAG_LOG_PATH_SHORT " " FLAG_LOG_PATH " TEXT\n"
"        Sets the file to which log output is written to.\n"
"        Default: '" STD_LOG_PATH "'\n"
"\n"
"    " FLAG_NET_PORT_SHORT " " FLAG_NET_PORT "\n"
"        Sets the network port.\n"
"        Default: %i\n"
"\n"
"    " FLAG_NET_SENDRATE_SHORT " " FLAG_NET_SENDRATE " DECIMAL\n"
"        Sets the rate for updating each client's world per second.\n"
"        Consider touching this only if absolutely necessary.\n"
"        Default: %.2f\n"
"\n"
"    " FLAG_NET_SLOTS_SHORT " " FLAG_NET_SLOTS " NUMBER\n"
"        Sets the amount of slots to which clients can connect to.\n"
"        Default: %i\n"
"\n"
"    " FLAG_TICKRATE_SHORT " " FLAG_TICKRATE " DECIMAL\n"
"        Sets the updaterate of the server and world simulations per second,\n"
"        affecting the visible speed of the simulation.\n"
"        Default: %.2f\n"
"\n"
"    " FLAG_VERSION_SHORT " " FLAG_VERSION "\n"
"        Prints version information then exits.\n"
"\n"
"    " FLAG_WORLD_PATH_SHORT " " FLAG_WORLD_PATH " TEXT\n"
"        Sets the filepath of the world.\n"
"        If a world already exists under that path, it will be loaded.\n"
"        Default: '" STD_WORLD_PATH "'\n"
"\n"
"    " FLAG_WORLD_TEMPERATURE_SHORT " " FLAG_WORLD_TEMPERATURE " DECIMAL\n"
"        Sets the temperature for dots from spawners, in Kelvin.\n"
"        0 °C == %.2f K\n"
"        Default: %.2f\n"
"\n"
"    " FLAG_WORLD_W_SHORT " " FLAG_WORLD_W " NUMBER\n"
"        Sets the width of new worlds.\n"
"        Default: %i\n"
"\n"
"    " FLAG_WORLD_H_SHORT " " FLAG_WORLD_H " NUMBER\n"
"        Sets the height of new worlds.\n"
"        Default: %i\n"
"\n";

/* Function declarations
 */

void
saveWorld(
	const struct World *w,
	const char         *worldPath);

/* Function definitions
 */

bool
handleArgs(
	int      argc,
	char   **argv,
	int      *autosaveInterval,
	char    **blacklistPath,
	char    **logPath,
	int      *netPort,
	float    *netSendrate,
	size_t   *netSlots,
	int      *newWorldW,
	int      *newWorldH,
	float    *tickrate,
	char    **worldPath,
	float    *worldTemperature)
{
	int i;
	float f;
	bool ok;

	for (i = 1; i < argc; i++) {
		if (strcmp(argv[i], FLAG_ABOUT_SHORT) == 0 ||
		    strcmp(argv[i], FLAG_ABOUT) == 0) {
			printf(APP_ABOUT);
			return false;
		} else if (strcmp(argv[i], FLAG_AUTOSAVE_INTERVAL_SHORT) == 0 ||
		           strcmp(argv[i], FLAG_AUTOSAVE_INTERVAL) == 0) {
			ok = handleFlagNumberArg(
				argc,
				argv,
				MAX_AUTOSAVE_INTERVAL,
				MIN_AUTOSAVE_INTERVAL,
				&i,
				&f);
			if (!ok) {
				return false;
			}
			*autosaveInterval = f;
		} else if (strcmp(argv[i], FLAG_BLACKLIST_PATH_SHORT) == 0 ||
		           strcmp(argv[i], FLAG_BLACKLIST_PATH) == 0) {
			if (!checkFlagArg(argc, argv, i)) {
				return false;
			}
			i++;
			*blacklistPath = argv[i];
		} else if (strcmp(argv[i], FLAG_HELP_SHORT) == 0 ||
		           strcmp(argv[i], FLAG_HELP) == 0) {
			printf(APP_HELP, argv[0]);
			printf(
				APP_HELP_FLAGS,
				STD_AUTOSAVE_INTERVAL,
				STD_NET_PORT,
				STD_NET_SENDRATE,
				STD_NET_SLOTS,
				STD_TICKRATE,
				CELSIUS_TO_KELVIN,
				STD_WORLD_TEMPERATURE,
				STD_NEW_WORLD_W,
				STD_NEW_WORLD_H);
			printf(APP_HELP_COMMANDS);
			return false;
		} else if (strcmp(argv[i], FLAG_LOG_PATH) == 0 ||
		           strcmp(argv[i], FLAG_LOG_PATH_SHORT) == 0) {
			if (!checkFlagArg(argc, argv, i)) {
				return false;
			}
			i++;
			*logPath = argv[i];
		} else if (strcmp(argv[i], FLAG_NET_PORT_SHORT) == 0 ||
		           strcmp(argv[i], FLAG_NET_PORT) == 0) {
			ok = handleFlagNumberArg(
				argc,
				argv,
				MAX_NET_PORT,
				MIN_NET_PORT,
				&i,
				&f);
			if (!ok) {
				return false;
			}
			*netPort = f;
		} else if (strcmp(argv[i], FLAG_NET_SENDRATE_SHORT) == 0 ||
		           strcmp(argv[i], FLAG_NET_SENDRATE) == 0) {
			ok = handleFlagNumberArg(
				argc,
				argv,
				MAX_NET_SENDRATE,
				MIN_NET_SENDRATE,
				&i,
				netSendrate);
			if (!ok) {
				return false;
			}
		} else if (strcmp(argv[i], FLAG_NET_SLOTS_SHORT) == 0 ||
		           strcmp(argv[i], FLAG_NET_SLOTS) == 0) {
			ok = handleFlagNumberArg(
				argc,
				argv,
				MAX_NET_SLOTS,
				MIN_NET_SLOTS,
				&i,
				&f);
			if (!ok) {
				return false;
			}
			*netSlots = f;
		} else if (strcmp(argv[i], FLAG_TICKRATE_SHORT) == 0 ||
		           strcmp(argv[i], FLAG_TICKRATE) == 0) {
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
		} else if (strcmp(argv[i], FLAG_WORLD_PATH) == 0 ||
		           strcmp(argv[i], FLAG_WORLD_PATH_SHORT) == 0) {
			if (!checkFlagArg(argc, argv, i)) {
				return false;
			}
			i++;
			*worldPath = argv[i];
		} else if (strcmp(argv[i], FLAG_WORLD_TEMPERATURE_SHORT) == 0 ||
		           strcmp(argv[i], FLAG_WORLD_TEMPERATURE) == 0) {
			ok = handleFlagNumberArg(
				argc,
				argv,
				MAX_WORLD_TEMPERATURE,
				MIN_WORLD_TEMPERATURE,
				&i,
				worldTemperature);
			if (!ok) {
				return false;
			}
		} else if (strcmp(argv[i], FLAG_WORLD_W_SHORT) == 0 ||
		           strcmp(argv[i], FLAG_WORLD_W) == 0) {
			ok = handleFlagNumberArg(
				argc,
				argv,
				MAX_NEW_WORLD_W,
				MIN_NEW_WORLD_W,
				&i,
				&f);
			if (!ok) {
				return false;
			}
			*newWorldW = f;
		} else if (strcmp(argv[i], FLAG_WORLD_H_SHORT) == 0 ||
		           strcmp(argv[i], FLAG_WORLD_H) == 0) {
			ok = handleFlagNumberArg(
				argc,
				argv,
				MAX_NEW_WORLD_H,
				MIN_NEW_WORLD_H,
				&i,
				&f);
			if (!ok) {
				return false;
			}
			*newWorldH = f;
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
handleCommandInput(
	char               *input,
	size_t              inputLen,
	bool               *active,
	const char         *blacklistPath,
	float              *netSendrate,
	struct Server      *sv,
	float              *tickrate,
	const struct World  wld,
	const char         *worldPath,
	float              *worldTemperature)
{
	const size_t pingstrSize = 5;

	char *arg = NULL;
	char *cmd = input;
	size_t clId = -1;
	size_t i;
	float f;
	NSecs ping = 0;
	char  pingstr[5] = "";

	for (i = 0; i < inputLen; i++) {
		if (' ' == input[i]) {
			input[i] = '\0';
			i++;
			if (i < inputLen) {
				arg = &input[i];
			} else {
				arg = NULL;
			}
		} else if ('\n' == input[i]) {
			input[i] = '\0';
			inputLen = i + 1;
			break;
		}
	}

	if (inputLen <= 1) {
		/* empty, do nothing */
	} else if (strcmp(cmd, CMD_HELP) == 0 ||
	           strcmp(cmd, CMD_HELP_SHORT) == 0) {
		printf(APP_HELP_COMMANDS);
	} else if (strcmp(cmd, CMD_BAN) == 0 ||
	           strcmp(cmd, CMD_BAN_SHORT) == 0) {
		if (NULL == arg) {
			printf("No IP address given\n");
			return;
		}

		clId = ServerGetClientIdByIp(sv, arg);
		if (clId > sv->clSlots) {
			printf("Client \"%s\" not found\n", arg);
			return;
		}

		ServerBanClient(sv, clId);
	} else if (strcmp(cmd, CMD_BANIP) == 0 ||
	           strcmp(cmd, CMD_BANIP_SHORT) == 0) {
		if (NULL == arg) {
			printf("No IP address given\n");
			return;
		}

		ServerBanIp(sv, arg);
		ServerWriteBlacklist(sv, blacklistPath);
	} else if (strcmp(cmd, CMD_KICK) == 0 ||
	           strcmp(cmd, CMD_KICK_SHORT) == 0) {
		if (NULL == arg) {
			printf("No IP address given\n");
			return;
		}

		clId = ServerGetClientIdByIp(sv, arg);
		if (clId > sv->clSlots) {
			printf("Client \"%s\" not found\n", arg);
			return;
		}

		ServerDisconnectClient(sv, clId, MT_KICK);
	} else if (strcmp(cmd, CMD_LIST) == 0 ||
	           strcmp(cmd, CMD_LIST_SHORT) == 0) {
		printf(
			"%lu/%lu active clients present.\n",
			sv->activeCls,
			sv->clSlots);

		printf(
			"ping   | IP address\n"
			"-------|-----------\n");
		for (i = 0; i < sv->clSlots; i++) {
			if (false == sv->clConnected[i]) {
				continue;
			}

			if (ServerGetClientPing(sv, i, &ping)) {
				ping /= 1000000;
				if (ping > 999) {
					snprintf(pingstr, pingstrSize, "+999");
				} else {
					snprintf(
						pingstr,
						pingstrSize,
						"%li",
						ping);
				}
			} else {
				snprintf(pingstr, pingstrSize, "NA");
			}

			printf(
				"%-4sms | %s\n",
				pingstr,
				sv->clIp[i]);
		}
	} else if (strcmp(cmd, CMD_NET_SENDRATE) == 0 ||
	           strcmp(cmd, CMD_NET_SENDRATE_SHORT) == 0) {
		handleNumberArg(
			cmd,
			arg,
			MAX_NET_SENDRATE,
			MIN_NET_SENDRATE,
			netSendrate);
	} else if (strcmp(cmd, CMD_QUIT) == 0 ||
	           strcmp(cmd, CMD_QUIT_SHORT) == 0) {
		*active = false;
		ServerShutdown(sv);
	} else if (strcmp(cmd, CMD_SAVE) == 0 ||
	           strcmp(cmd, CMD_SAVE_SHORT) == 0) {
		saveWorld(&wld, worldPath);
	} else if (strcmp(cmd, CMD_TICKRATE) == 0 ||
	           strcmp(cmd, CMD_TICKRATE_SHORT) == 0) {
		handleNumberArg(cmd, arg, MAX_TICKRATE, MIN_TICKRATE, tickrate);
	} else if (strcmp(cmd, CMD_UNBANIP) == 0 ||
	           strcmp(cmd, CMD_UNBANIP_SHORT) == 0) {
		if (NULL == arg) {
			printf("No IP address given\n");
			return;
		}

		ServerUnbanIp(sv, arg);
		ServerWriteBlacklist(sv, blacklistPath);
	} else if (strcmp(cmd, CMD_WORLD_TEMPERATURE) == 0 ||
	           strcmp(cmd, CMD_WORLD_TEMPERATURE_SHORT) == 0) {
		handleNumberArg(
			cmd,
			arg,
			MAX_WORLD_TEMPERATURE,
			MIN_WORLD_TEMPERATURE,
			worldTemperature);
	} else {
		printf("Command not recognized\n");
	}
}

void
saveWorld(
	const struct World *w,
	const char         *worldPath)
{
	FILE *file = NULL;

	file = fopen(worldPath, "w");
	if (NULL == file) {
		NET_logln("World could not be saved");
		return;
	}

	WorldSave(*w, file);
	fclose(file);
}

int
main(
	int    argc,
	char **argv)
{
	bool                active = true;
	int                 autosaveInterval = STD_AUTOSAVE_INTERVAL;
	char               *blacklistPath = STD_BLACKLIST_PATH;
	enum NetError       err;
	FILE               *file = NULL;
	size_t              i;
	char               *input = NULL;
	size_t              inputLen = 64;
	NSecs               lastTick = 0;
	NSecs               lastAutosave = 0;
	char               *logPath = STD_LOG_PATH;
	int                 netPort = STD_NET_PORT;
	size_t              netSlots = STD_NET_SLOTS;
	int                 newWorldW = STD_NEW_WORLD_W;
	int                 newWorldH = STD_NEW_WORLD_H;
	NSecs               now = 0;
	bool                ok;
	float               tempNetSendrate = STD_NET_SENDRATE;
	ssize_t             readLen = 0;
	int                 stdinFlags = 0;
	struct Server       sv;
	float               tickrate = STD_TICKRATE;
	struct World        w;
	char               *worldPath = STD_WORLD_PATH;
	float               worldTemperature = STD_WORLD_TEMPERATURE;

	ok = handleArgs(
		argc,
		argv,
		&autosaveInterval,
		&blacklistPath,
		&logPath,
		&netPort,
		&tempNetSendrate,
		&netSlots,
		&newWorldW,
		&newWorldH,
		&tickrate,
		&worldPath,
		&worldTemperature);
	if (!ok) {
		return 0;
	}

	hawpsCoreInit();
	hawpsExtraInit();

	netLog = fopen(logPath, "a");
	if (NULL == netLog) {
		fprintf(stderr, "Couldn't open log file\n");
		goto cleanup;
	}

	file = fopen(worldPath, "r");
	if (NULL == file) {
		w.w = 0;
		w.h = 0;
	} else {
		w = WorldLoad(file);
		fclose(file);
	}

	if (0 == w.w ||
	    0 == w.h) {
		w = WorldNew(newWorldW, newWorldH);
	} else {
		NET_logln("World successfully loaded");
	}

	err = ServerNew(&sv, blacklistPath, netSlots, netPort, w.w, w.h);
	if (err) {
		fprintf(stderr, "Couldn't set up server\n");
		goto cleanup;
	}
	sv.sendrate = tempNetSendrate;

	stdinFlags = fcntl(STDIN_FILENO, F_GETFL);
	fcntl(STDIN_FILENO, F_SETFL, stdinFlags | O_NONBLOCK);

	printf(
		"Welcome\n"
		"Enter '%s' or '%s' to see all available commands\n"
		"> ",
		CMD_HELP,
		CMD_HELP_SHORT);

	while (active) {
		now = getNow();
		if (now - lastTick < (NSecs) (NANOS_PER_SEC / tickrate)) {
			continue;
		}
		lastTick = now;

		WorldUpdate(&w, worldTemperature);
		WorldSim(&w);

		if (autosaveInterval > 0 &&
		    now - lastAutosave >= NANOS_PER_SEC * autosaveInterval) {
			saveWorld(&w, worldPath);
			lastAutosave = now;
		}

		ServerTick(&sv, now, tickrate, &w, worldTemperature);

		errno = 0;
		readLen = getline(&input, &inputLen, stdin);
		if (readLen >= 0) {
			handleCommandInput(
				input,
				inputLen,
				&active,
				blacklistPath,
				&sv.sendrate,
				&sv,
				&tickrate,
				w,
				worldPath,
				&worldTemperature);
			printf("> ");
		} else if (EAGAIN == errno || EWOULDBLOCK == errno) {
			clearerr(stdin);
		}
		free(input);
		input = NULL;
	}

cleanup:
	fcntl(STDIN_FILENO, F_SETFL, stdinFlags);
	ServerFree(&sv);
	WorldFree(&w);
	if (NULL != netLog) {
		fclose(netLog);
	}

	return 0;
}
