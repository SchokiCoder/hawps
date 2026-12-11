/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2024 - 2026  Andy Frank Schoknecht
 */

#define HAWPS_IMPL
#include <hawps_core.h>
#include <hawps_extra.h>
#include <pthread.h>

/* Macros
 */

/* Constant defines
 */

#define CMD_HELP                    "help"
#define CMD_HELP_SHORT              "h"
#define CMD_BAN                     "ban"
#define CMD_BAN_SHORT               "b"
#define CMD_KICK                    "kick"
#define CMD_KICK_SHORT              "k"
#define CMD_NET_SENDRATE            "net_sendrate"
#define CMD_NET_SENDRATE_SHORT      "nsr"
#define CMD_NET_TICKRATE            "net_tickrate"
#define CMD_NET_TICKRATE_SHORT      "ntr"
#define CMD_QUIT                    "quit"
#define CMD_QUIT_SHORT              "q"
#define CMD_SAVE                    "save"
#define CMD_SAVE_SHORT              "sv"
#define CMD_TICKRATE                "tickrate"
#define CMD_TICKRATE_SHORT          "tr"
#define CMD_UNBAN                   "unban"
#define CMD_UNBAN_SHORT             "ub"
#define CMD_WORLD_TEMPERATURE       "world_temperature"
#define CMD_WORLD_TEMPERATURE_SHORT "wldth"

#define FLAG_ABOUT                   "-about"
#define FLAG_ABOUT_SHORT             "-a"
#define FLAG_AUTOSAVE_INTERVAL       "-autosave_interval"
#define FLAG_AUTOSAVE_INTERVAL_SHORT "-asvi"
#define FLAG_HELP                    "-help"
#define FLAG_HELP_SHORT              "-h"
#define FLAG_NET_PORT                "-net_port"
#define FLAG_NET_PORT_SHORT          "-np"
#define FLAG_NET_SENDRATE            "-net_sendrate"
#define FLAG_NET_SENDRATE_SHORT      "-nsr"
#define FLAG_NET_SLOTS               "-net_slots"
#define FLAG_NET_SLOTS_SHORT         "-nsl"
#define FLAG_NET_TICKRATE            "-net_tickrate"
#define FLAG_NET_TICKRATE_SHORT      "-ntr"
#define FLAG_TICKRATE                "-tickrate"
#define FLAG_TICKRATE_SHORT          "-tr"
#define FLAG_WORLD_PATH              "-world_path"
#define FLAG_WORLD_PATH_SHORT        "-wldfp"
#define FLAG_WORLD_TEMPERATURE       "-world_temperature"
#define FLAG_WORLD_TEMPERATURE_SHORT "-wldth"
#define FLAG_WORLD_W                 "-world_w"
#define FLAG_WORLD_W_SHORT           "-wldw"
#define FLAG_WORLD_H                 "-world_h"
#define FLAG_WORLD_H_SHORT           "-wldh"

#define STD_AUTOSAVE_INTERVAL 30    /* seconds */
#define STD_NET_PORT          25565
#define STD_NET_SLOTS         16
#define STD_NET_TICKRATE      24.0
#define STD_NEW_WORLD_W       32
#define STD_NEW_WORLD_H       24
#define STD_TICKRATE          24.0
#define STD_WORLD_PATH        "server.wld"
#define STD_WORLD_TEMPERATURE (20.0 + CELSIUS_TO_KELVIN)

/* Types
 */

struct ThServerArgs {
	bool          *active;
	struct Server *sv;
	float         *tickrate;
	struct World  *w;
};

struct ThWorldArgs {
	bool          *active;
	int           *autosave_interval;
	float         *tickrate;
	struct World  *w;
	char         **world_path;
	float         *world_temperature;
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
"Serious program to distribute *very* convincing physics worldwide.\n"
"Together we will cause a resonance cascade!\n"
"\n";

static const char APP_HELP_COMMANDS[] = "Commands:\n"
"\n"
"    " CMD_HELP_SHORT " " CMD_HELP "\n"
"        prints this text, duh\n"
"\n"
"    " CMD_BAN_SHORT " " CMD_BAN " TEXT\n"
"        removes nasty people from your space via given IP address... forever\n"
"\n"
"    " CMD_KICK_SHORT " " CMD_KICK " TEXT\n"
"        removes nasty people from your space via given IP address\n"
"\n"
"    " CMD_NET_SENDRATE_SHORT " " CMD_NET_SENDRATE " DECIMAL\n"
"        sets the rate for updating each client's world per second\n"
"        consider touching this only if absolutely necessary\n"
"\n"
"    " CMD_NET_TICKRATE_SHORT " " CMD_NET_TICKRATE " DECIMAL\n"
"        sets the rate for net handlings per second\n"
"        consider touching this only if absolutely necessary\n"
"\n"
"    " CMD_QUIT_SHORT " " CMD_QUIT "\n"
"        gracefully shuts down the server\n"
"\n"
"    " CMD_SAVE_SHORT " " CMD_SAVE "\n"
"        saves the current world state\n"
"\n"
"    " CMD_TICKRATE_SHORT " " CMD_TICKRATE " DECIMAL\n"
"        sets the rate for world simulations per second,\n"
"        affecting the visible speed of the simulation\n"
"\n"
"    " CMD_UNBAN_SHORT " " CMD_UNBAN " TEXT\n"
"        redeems someone from your shitlist via given IP address\n"
"\n"
"    " CMD_WORLD_TEMPERATURE_SHORT " " CMD_WORLD_TEMPERATURE " DECIMAL\n"
"        sets the temperature for dots from spawners in Kelvin\n"
"\n";

static const char APP_HELP_FLAGS[] = "Options:\n"
"\n"
"    " FLAG_ABOUT_SHORT " " FLAG_ABOUT "\n"
"        prints program name, version, license and repository information then exits\n"
"\n"
"    " FLAG_AUTOSAVE_INTERVAL_SHORT " " FLAG_AUTOSAVE_INTERVAL " NUMBER\n"
"        sets the time in between each autosave\n"
"        if set to zero, autosave will be disabled\n"
"        default: %i\n"
"\n"
"    " FLAG_HELP_SHORT " " FLAG_HELP "\n"
"        prints this message then exits\n"
"\n"
"    " FLAG_NET_PORT_SHORT " " FLAG_NET_PORT "\n"
"        sets the network port\n"
"        default: %i\n"
"\n"
"    " FLAG_NET_SENDRATE_SHORT " " FLAG_NET_SENDRATE " DECIMAL\n"
"        sets the rate for updating each client's world per second\n"
"        consider touching this only if absolutely necessary\n"
"        default: %.2f\n"
"\n"
"    " FLAG_NET_SLOTS_SHORT " " FLAG_NET_SLOTS " NUMBER\n"
"        sets the amount of slots to which clients can connect\n"
"        default: %i\n"
"\n"
"    " FLAG_NET_TICKRATE_SHORT " " FLAG_NET_TICKRATE " DECIMAL\n"
"        sets the rate for net handlings per second\n"
"        consider touching this only if absolutely necessary\n"
"        default: %.2f\n"
"\n"
"    " FLAG_TICKRATE_SHORT " " FLAG_TICKRATE " DECIMAL\n"
"        sets the rate for world simulations per second,\n"
"        affecting the visible speed of the simulation\n"
"        default: %.2f\n"
"\n"
"    " FLAG_WORLD_PATH_SHORT " " FLAG_WORLD_PATH " TEXT\n"
"        sets the filepath of the world\n"
"        if a world already exists under that path, it will be loaded\n"
"        default: '" STD_WORLD_PATH "'\n"
"\n"
"    " FLAG_WORLD_TEMPERATURE_SHORT " " FLAG_WORLD_TEMPERATURE " DECIMAL\n"
"        sets the temperature for dots from spawners in Kelvin\n"
"        0 °C == %.2f K\n"
"        default: %.2f\n"
"\n"
"    " FLAG_WORLD_W_SHORT " " FLAG_WORLD_W " NUMBER\n"
"        sets the width of new worlds\n"
"        default: %i\n"
"\n"
"    " FLAG_WORLD_H_SHORT " " FLAG_WORLD_H " NUMBER\n"
"        sets the height of new worlds\n"
"        default: %i\n"
"\n";

/* Function declarations
 */

void
save_world(const struct World *w,
           const char         *world_path);

/* Function definitions
 */

bool
handle_args(int      argc,
            char   **argv,
            int      *autosave_interval,
            int      *net_port,
            float    *net_sendrate,
            size_t   *net_slots,
            float    *net_tickrate,
            int      *new_world_w,
            int      *new_world_h,
            float    *tickrate,
            char    **world_path,
            float    *world_temperature)
{
	int i;
	float f;

	for (i = 1; i < argc; i++) {
		if (strcmp(argv[i], FLAG_ABOUT_SHORT) == 0 ||
		    strcmp(argv[i], FLAG_ABOUT) == 0) {
			printf(APP_ABOUT);
			return false;
		} else if (strcmp(argv[i], FLAG_AUTOSAVE_INTERVAL_SHORT) == 0 ||
		           strcmp(argv[i], FLAG_AUTOSAVE_INTERVAL) == 0) {
			if (!handle_flag_number_arg(argc, argv,
			                            &i,
			                            &f,
			                            NR_NOT_NEGATIVE)) {
				return false;
			}
			*autosave_interval = f;
		} else if (strcmp(argv[i], FLAG_HELP_SHORT) == 0 ||
		           strcmp(argv[i], FLAG_HELP) == 0) {
			printf(APP_HELP, argv[0]);
			printf(APP_HELP_FLAGS,
			       STD_AUTOSAVE_INTERVAL,
			       STD_NET_PORT,
			       STD_NET_SENDRATE,
			       STD_NET_SLOTS,
			       STD_NET_TICKRATE,
			       STD_TICKRATE,
			       CELSIUS_TO_KELVIN,
			       STD_WORLD_TEMPERATURE,
			       STD_NEW_WORLD_W,
			       STD_NEW_WORLD_H);
			printf(APP_HELP_COMMANDS);
			return false;
		} else if (strcmp(argv[i], FLAG_NET_PORT_SHORT) == 0 ||
		           strcmp(argv[i], FLAG_NET_PORT) == 0) {
			if (!handle_flag_number_arg(argc, argv,
			                            &i,
			                            &f,
			                            NR_POSITIVE)) {
				return false;
			}
			*net_port = f;
		} else if (strcmp(argv[i], FLAG_NET_SENDRATE_SHORT) == 0 ||
		           strcmp(argv[i], FLAG_NET_SENDRATE) == 0) {
			if (!handle_flag_number_arg(argc, argv,
			                            &i,
			                            net_sendrate,
			                            NR_POSITIVE)) {
				return false;
			}
		} else if (strcmp(argv[i], FLAG_NET_SLOTS_SHORT) == 0 ||
		           strcmp(argv[i], FLAG_NET_SLOTS) == 0) {
			if (!handle_flag_number_arg(argc, argv,
			                            &i,
			                            &f,
			                            NR_POSITIVE)) {
				return false;
			}
			*net_slots = f;
		} else if (strcmp(argv[i], FLAG_NET_TICKRATE_SHORT) == 0 ||
		           strcmp(argv[i], FLAG_NET_TICKRATE) == 0) {
			if (!handle_flag_number_arg(argc, argv,
			                            &i,
			                            net_tickrate,
			                            NR_POSITIVE)) {
				return false;
			}
		} else if (strcmp(argv[i], FLAG_TICKRATE_SHORT) == 0 ||
		           strcmp(argv[i], FLAG_TICKRATE) == 0) {
			if (!handle_flag_number_arg(argc, argv,
			                            &i,
			                            tickrate,
			                            NR_POSITIVE)) {
				return false;
			}
		} else if (strcmp(argv[i], FLAG_WORLD_PATH) == 0 ||
		           strcmp(argv[i], FLAG_WORLD_PATH_SHORT) == 0) {
			if (!check_flag_arg(argc, argv, i)) {
				return false;
			}
			i++;
			*world_path = argv[i];
		} else if (strcmp(argv[i], FLAG_WORLD_TEMPERATURE_SHORT) == 0 ||
		           strcmp(argv[i], FLAG_WORLD_TEMPERATURE) == 0) {
			if (!handle_flag_number_arg(argc, argv,
			                            &i,
			                            world_temperature,
			                            NR_POSITIVE)) {
				return false;
			}
		} else if (strcmp(argv[i], FLAG_WORLD_W_SHORT) == 0 ||
		           strcmp(argv[i], FLAG_WORLD_W) == 0) {
			if (!handle_flag_number_arg(argc, argv,
			                            &i,
			                            &f,
			                            NR_POSITIVE)) {
				return false;
			}
			*new_world_w = f;
		} else if (strcmp(argv[i], FLAG_WORLD_H_SHORT) == 0 ||
		           strcmp(argv[i], FLAG_WORLD_H) == 0) {
			if (!handle_flag_number_arg(argc, argv,
			                            &i,
			                            &f,
			                            NR_POSITIVE)) {
				return false;
			}
			*new_world_h = f;
		} else {
			fprintf(stderr,
			        "Argument \"%s\" is not recognized\n",
			        argv[i]);
			return false;
		}
	}

	return true;
}

void
handle_command_input(char               *input,
                     size_t              input_len,
                     bool               *active,
                     float              *net_sendrate,
                     float              *net_tickrate,
                     struct Server      *sv,
                     float              *tickrate,
                     const struct World  wld,
                     const char         *world_path,
                     float              *world_temperature)
{
	char *arg = NULL;
	char *cmd = input;
	size_t cl_id = -1;
	size_t i;
	float f;

	for (i = 0; i < input_len; i++) {
		if (' ' == input[i]) {
			input[i] = '\0';
			i++;
			if (i < input_len) {
				arg = &input[i];
			} else {
				arg = NULL;
			}
		} else if ('\n' == input[i]) {
			input[i] = '\0';
			input_len = i + 1;
			break;
		}
	}

	if (input_len <= 1) {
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

		cl_id = Server_get_client_id_by_ip(sv, arg);
		if (cl_id > sv->cl_slots) {
			printf("Client \"%s\" not found\n", arg);
			return;
		}

		Server_ban_client(sv, cl_id);
	} else if (strcmp(cmd, CMD_KICK) == 0 ||
	           strcmp(cmd, CMD_KICK_SHORT) == 0) {
		if (NULL == arg) {
			printf("No IP address given\n");
			return;
		}

		cl_id = Server_get_client_id_by_ip(sv, arg);
		if (cl_id > sv->cl_slots) {
			printf("Client \"%s\" not found\n", arg);
			return;
		}

		Server_disconnect_client(sv, cl_id, MT_KICK);
	} else if (strcmp(cmd, CMD_NET_SENDRATE) == 0 ||
	           strcmp(cmd, CMD_NET_SENDRATE_SHORT) == 0) {
		handle_number_arg(cmd, arg, net_sendrate, NR_POSITIVE);
	} else if (strcmp(cmd, CMD_NET_TICKRATE) == 0 ||
	           strcmp(cmd, CMD_NET_TICKRATE_SHORT) == 0) {
		handle_number_arg(cmd, arg, net_tickrate, NR_POSITIVE);
	} else if (strcmp(cmd, CMD_QUIT) == 0 ||
	           strcmp(cmd, CMD_QUIT_SHORT) == 0) {
		*active = false;
		Server_shutdown(sv);
	} else if (strcmp(cmd, CMD_SAVE) == 0 ||
	           strcmp(cmd, CMD_SAVE_SHORT) == 0) {
		save_world(&wld, world_path);
	} else if (strcmp(cmd, CMD_TICKRATE) == 0 ||
	           strcmp(cmd, CMD_TICKRATE_SHORT) == 0) {
		handle_number_arg(cmd, arg, tickrate, NR_POSITIVE);
	} else if (strcmp(cmd, CMD_UNBAN) == 0 ||
	           strcmp(cmd, CMD_UNBAN_SHORT) == 0) {
		if (NULL == arg) {
			printf("No IP address given\n");
			return;
		}

		Server_unban_ip(sv, arg);
	} else if (strcmp(cmd, CMD_WORLD_TEMPERATURE) == 0 ||
	           strcmp(cmd, CMD_WORLD_TEMPERATURE_SHORT) == 0) {
		handle_number_arg(cmd, arg, world_temperature, NR_NOT_NEGATIVE);
	} else {
		printf("Command not recognized\n");
	}
}

void
save_world(const struct World *w,
           const char         *world_path)
{
	FILE *file = NULL;

	file = fopen(world_path, "w");
	if (NULL == file) {
		printf("World could not be saved\n");
		return;
	}

	World_save(*w, file);
	fclose(file);

	printf("World saved\n");
}

void*
threadfn_server(void *arg)
{
	struct ThServerArgs *args = arg;
	NSecs                last_tick = 0;
	NSecs                now = 0;

	while (*args->active) {
		now = get_now();
		if (now - last_tick < (NSecs) (NANOS_PER_SEC / *args->tickrate)) {
			continue;
		}
		last_tick = now;

		Server_tick(args->sv, now, args->w);
	}

	return NULL;
}

void*
threadfn_world(void *arg)
{
	struct ThWorldArgs *args = arg;
	NSecs               last_tick = 0;
	NSecs               last_autosave = 0;
	NSecs               now = 0;

	while (*args->active) {
		now = get_now();
		if (now - last_tick < (NSecs) (NANOS_PER_SEC / *args->tickrate)) {
			continue;
		}
		last_tick = now;

		World_update(args->w, *args->world_temperature);
		World_sim(args->w);

		if (*args->autosave_interval > 0 &&
		    now - last_autosave >=
		    NANOS_PER_SEC * *args->autosave_interval) {
			save_world(args->w, *args->world_path);
			last_autosave = now;
		}
	};

	return NULL;
}

int
main(int    argc,
     char **argv)
{
	bool                active = true;
	int                 autosave_interval = STD_AUTOSAVE_INTERVAL;
	FILE               *file = NULL;
	size_t              i;
	char               *input = NULL;
	size_t              input_len = 64;
	int                 net_port = STD_NET_PORT;
	size_t              net_slots = STD_NET_SLOTS;
	float               net_tickrate = STD_NET_TICKRATE;
	int                 new_world_w = STD_NEW_WORLD_W;
	int                 new_world_h = STD_NEW_WORLD_H;
	float               temp_net_sendrate = STD_NET_SENDRATE;
	pthread_t           th_sv = 0;
	struct ThServerArgs th_sva;
	pthread_t           th_w = 0;
	struct ThWorldArgs  th_wa;
	float               tickrate = STD_TICKRATE;
	struct Server       sv;
	struct World        w;
	char               *world_path = STD_WORLD_PATH;
	float               world_temperature = STD_WORLD_TEMPERATURE;

	if (handle_args(argc, argv,
	                &autosave_interval,
	                &net_port,
	                &temp_net_sendrate,
	                &net_slots,
	                &net_tickrate,
	                &new_world_w,
	                &new_world_h,
	                &tickrate,
	                &world_path,
	                &world_temperature) == false) {
		return 0;
	}

	hawps_core_init();
	hawps_extra_init();

	th_wa.active = &active;
	th_wa.autosave_interval = &autosave_interval;
	th_wa.tickrate = &tickrate;
	th_wa.w = &w;
	th_wa.world_path = &world_path;
	th_wa.world_temperature = &world_temperature;

	th_sva.active = &active;
	th_sva.sv = &sv;
	th_sva.tickrate = &net_tickrate;
	th_sva.w = &w;

	file = fopen(world_path, "r");
	if (NULL == file) {
		w.w = 0;
		w.h = 0;
	} else {
		w = World_load(file);
		fclose(file);
	}

	if (0 == w.w ||
	    0 == w.h) {
		w = World_new(new_world_w, new_world_h);
	} else {
		printf("World successfully loaded\n");
	}

	if (Server_new(&sv, net_slots, net_port, w.w, w.h) != NE_OKAY) {
		fprintf(stderr, "Couldn't set up server\n");
		goto cleanup;
	}
	sv.sendrate = temp_net_sendrate;

	if (pthread_create(&th_w, NULL, threadfn_world, &th_wa) != 0 ||
	    pthread_create(&th_sv, NULL, threadfn_server, &th_sva) != 0) {
		fprintf(stderr, "Couldn't create threads\n");
		goto cleanup;
	}

	printf("Welcome\n"
	       "Enter '%s' or '%s' to see all available commands\n",
	       CMD_HELP, CMD_HELP_SHORT);

	while (active) {
		printf("> ");
		getline(&input, &input_len, stdin);
		handle_command_input(input, input_len,
		                     &active,
		                     &sv.sendrate,
		                     &net_tickrate,
		                     &sv,
		                     &tickrate,
		                     w,
		                     world_path,
		                     &world_temperature);
		free(input);
		input = NULL;
	}

	pthread_join(th_sv, NULL);
	pthread_join(th_w, NULL);

cleanup:
	Server_free(&sv);
	World_free(&w);

	return 0;
}
