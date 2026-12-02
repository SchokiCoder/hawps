/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2024 - 2026  Andy Frank Schoknecht
 */

#define HAWPS_IMPL
#include <assert.h>
#include <hawps_core.h>
#include <math.h>
#include <stdio.h>

#define WORLD_W           10
#define WORLD_H           10
#define WORLD_TEMPERATURE 273.15 + 20

static struct World world;

void
tick_world(void)
{
	World_update(&world, WORLD_TEMPERATURE);
	World_sim(&world);
}

float
trunc_float(const float f)
{
	return floorf(f * 100000.0f) / 100000.0f;
}



void
test_trunc_float(void)
{
	assert(trunc_float(0.123456789f) == 0.123450000f);
}

void
test_gravity(void)
{
	World_clear(&world);
	World_use_brush(&world, MAT_SAND, WORLD_TEMPERATURE, 0, 0, 0);
	tick_world();
	assert(world.dot[0][0] != MAT_SAND);
}

void
test_stack_collapse_grain(void)
{
	const enum Mat mat = MAT_SAND;
	int i;

	World_clear(&world);
	for (i = 1; i < 5; i++) {
		World_use_brush(&world, mat, WORLD_TEMPERATURE,
			        WORLD_W / 2, WORLD_H - i, 0);
	}
	for (i = 0; i < 100; i++) {
		tick_world();
	}

	assert(world.dot[WORLD_W / 2 - 0][WORLD_H - 4] != mat);

	assert(mat == world.dot[WORLD_W / 2 - 0][WORLD_H - 1]);
	assert(mat == world.dot[WORLD_W / 2 - 1][WORLD_H - 1]);
	assert(mat == world.dot[WORLD_W / 2 + 1][WORLD_H - 1]);
	assert(mat == world.dot[WORLD_W / 2 - 0][WORLD_H - 2]);
}

void
test_stack_collapse_liquid_or_gas(const enum Mat mat)
{
	int i;

	World_clear(&world);
	for (i = 1; i < 5; i++) {
		World_use_brush(&world, mat, WORLD_TEMPERATURE,
			        WORLD_W / 2, WORLD_H - i, 0);
	}
	for (i = 0; i < 4; i++) {
		tick_world();
	}

	assert(world.dot[WORLD_W / 2][WORLD_H - 2] != mat);
	assert(world.dot[WORLD_W / 2][WORLD_H - 3] != mat);
	assert(world.dot[WORLD_W / 2][WORLD_H - 4] != mat);

	assert(mat == world.dot[WORLD_W / 2 - 0][WORLD_H - 1]);
	assert(mat == world.dot[WORLD_W / 2 - 1][WORLD_H - 1] ||
	       mat == world.dot[WORLD_W / 2 + 1][WORLD_H - 1]);
	assert(mat == world.dot[WORLD_W / 2 - 2][WORLD_H - 1] ||
	       mat == world.dot[WORLD_W / 2 + 2][WORLD_H - 1]);
	assert(mat == world.dot[WORLD_W / 2 - 3][WORLD_H - 1] ||
	       mat == world.dot[WORLD_W / 2 + 3][WORLD_H - 1]);
}

void
test_thermal_conduction(void)
{
	const float cold = 0.0;
	const float hot = 9001.69;

	World_clear(&world);

	World_use_brush(&world, MAT_IRON, cold,
		        WORLD_W / 2, WORLD_H - 1, 0);
	World_use_brush(&world, MAT_IRON, hot,
		        WORLD_W / 2, WORLD_H - 2, 0);

	assert(trunc_float(cold) ==
	       trunc_float(world.thermo[WORLD_W / 2][WORLD_H - 1]));
	assert(trunc_float(hot) ==
	       trunc_float(world.thermo[WORLD_W / 2][WORLD_H - 2]));

	tick_world();

	assert(trunc_float(world.thermo[WORLD_W / 2][WORLD_H - 1]) >
	       trunc_float(cold));
	assert(trunc_float(world.thermo[WORLD_W / 2][WORLD_H - 2]) <
	       trunc_float(hot));
}

void
test_thermal_nonconduction(void)
{
	const float temp = 420.0;

	World_clear(&world);

	World_use_brush(&world, MAT_IRON, temp,
		        WORLD_W / 2, WORLD_H - 1, 0);
	World_use_brush(&world, MAT_IRON, temp,
		        WORLD_W / 2, WORLD_H - 2, 0);

	assert(trunc_float(temp) ==
	       trunc_float(world.thermo[WORLD_W / 2][WORLD_H - 1]));
	assert(trunc_float(temp) ==
	       trunc_float(world.thermo[WORLD_W / 2][WORLD_H - 2]));

	tick_world();

	assert(trunc_float(temp) ==
	       trunc_float(world.thermo[WORLD_W / 2][WORLD_H - 1]));
	assert(trunc_float(temp) ==
	       trunc_float(world.thermo[WORLD_W / 2][WORLD_H - 2]));
}

void
test_melt_decomposition(void)
{
	World_clear(&world);
	World_use_brush(&world, MAT_SAND, 9999.9, 0, 0, 0);
	World_use_brush(&world, MAT_CALCIUM_CARBONATE, 9999.9, 0, 1, 0);
	/* no tick needed */

	assert(MAT_MELT_PRDCT1[MAT_SAND] == world.dot[0][0]);
	assert(MAT_MELT_PRDCT1[MAT_CALCIUM_CARBONATE] == world.dot[0][1] ||
	       MAT_MELT_PRDCT2[MAT_CALCIUM_CARBONATE] == world.dot[0][1]);
}

void
test_oxidation(void)
{
	const enum Mat mat = MAT_IRON;
	const int x = 0;
	const int y = WORLD_H - 1;
	const int ox = x + 1;
	const int oy = y;
	int i;

	World_clear(&world);
	World_use_brush(&world, mat, WORLD_TEMPERATURE, x, y, 0);
	World_use_brush(&world, MAT_OXYGEN, WORLD_TEMPERATURE, ox, oy, 0);

	assert(mat        == world.dot[x][y]);
	assert(MAT_OXYGEN == world.dot[ox][oy]);

	for (i = 0; i < (1.0 / MAT_OXID_SPEED[mat]); i++) {
		tick_world();
	}

	assert(MAT_OXID_PRDCT1[mat] == world.dot[x][y]);
	assert(MAT_OXID_PRDCT2[mat] == world.dot[ox][oy]);
}

void
test_nonoxidation(void)
{
	const enum Mat amat = MAT_HYDROGEN;
	const int      ax = 0;
	const int      ay = WORLD_H - 1;
	const enum Mat bmat = MAT_COAL;
	const int      bx = 2;
	const int      by = ay;
	int i;

	World_clear(&world);
	World_use_brush(&world, MAT_OXYGEN, WORLD_TEMPERATURE,
	                WORLD_W / 2, WORLD_H / 2, WORLD_W * 2);

	assert(MAT_OXYGEN == world.dot[WORLD_W / 2][0]);
	assert(MAT_OXYGEN == world.dot[WORLD_W / 2][WORLD_H - 1]);

	World_use_brush(&world, amat, WORLD_TEMPERATURE, ax, ay, 0);
	World_use_brush(&world, bmat, WORLD_TEMPERATURE, bx, by, 0);

	assert(amat == world.dot[ax][ay]);
	assert(bmat == world.dot[bx][by]);

	tick_world();

	assert(world.oxid[ax][ay] <= 0.0);
	assert(world.oxid[bx][by] <= 0.0);

	tick_world();

	assert(world.oxid[ax][ay] <= 0.0);
	assert(world.oxid[bx][by] <= 0.0);
}

void
test_random_oxidation(void)
{
	const enum Mat mat = MAT_IRON_THERMITE;
	const int x = WORLD_W - 1;
	const int y = WORLD_H - 1;
	const int ox = x - 1;
	const int oy = y;
	int i;

	World_clear(&world);
	World_use_brush(&world, mat, MAT_OXID_P[mat] + 1, x, y, 0);
	World_use_brush(&world, MAT_OXYGEN, MAT_OXID_P[mat] + 1, ox, oy, 0);

	assert(mat        == world.dot[x][y]);
	assert(MAT_OXYGEN == world.dot[ox][oy]);

	for (i = 0; i < (1.0 / MAT_OXID_SPEED[mat]); i++) {
		tick_world();
	}

	assert(MAT_OXID_PRDCT1[mat] == world.dot[x][y] ||
	       MAT_OXID_PRDCT2[mat] == world.dot[x][y]);
	assert(MAT_OXID_PRDCT1[mat] == world.dot[ox][oy] ||
	       MAT_OXID_PRDCT2[mat] == world.dot[ox][oy]);
}

void
test_touch(void)
{
	const int ax = 1;
	const int ay = WORLD_H - 1;
	const int bx = ax - 1;
	const int by = ay;
	const enum Mat mat = MAT_CALCIUM_OXIDE;

	World_clear(&world);
	World_use_brush(&world, mat, WORLD_TEMPERATURE,
	                ax, ay, 0);
	World_use_brush(&world, MAT_TOUCH_REAGENT[mat], WORLD_TEMPERATURE,
	                bx, by, 0);

	assert(mat                    == world.dot[ax][ay]);
	assert(MAT_TOUCH_REAGENT[mat] == world.dot[bx][by]);

	tick_world();

	assert(MAT_TOUCH_PRDCT1[mat] == world.dot[ax][ay]);
	assert(MAT_TOUCH_PRDCT2[mat] == world.dot[bx][by]);
}

void
test_random_touch(void)
{
	const int ax = 1;
	const int ay = WORLD_H - 1;
	const int bx = ax - 1;
	const int by = ay;
	const enum Mat mat = MAT_CALCIUM_HYDROXIDE;

	World_clear(&world);
	World_use_brush(&world, mat, WORLD_TEMPERATURE,
	                ax, ay, 0);
	World_use_brush(&world, MAT_TOUCH_REAGENT[mat], WORLD_TEMPERATURE,
	                bx, by, 0);

	assert(mat                    == world.dot[ax][ay]);
	assert(MAT_TOUCH_REAGENT[mat] == world.dot[bx][by]);

	tick_world();

	assert(MAT_TOUCH_PRDCT1[mat] == world.dot[ax][ay]);
	assert(MAT_TOUCH_PRDCT2[mat] == world.dot[bx][by] ||
	       MAT_TOUCH_ALTPRDCT2[mat] == world.dot[bx][by]);
}

void
test_mass_loss_upon_heat_up(void)
{
	const enum Mat mat = MAT_OXYGEN;
	const int x = 0;
	const int y = WORLD_H - 1;

	World_clear(&world);
	World_use_brush(&world, mat, 0.0, x, y, 0);

	tick_world();

	assert(trunc_float(MAT_FULL_WEIGHT[mat]) ==
	       trunc_float(world.weight[x][y]));

	World_use_heater(&world, MAT_BOIL_P[mat], x, y, 0);
	tick_world();

	assert(trunc_float(world.weight[x][y]) <
	       trunc_float(MAT_FULL_WEIGHT[mat]));
}

void
test_spawner(void)
{
	const enum Mat mat = MAT_OXYGEN;
	const int x = 0;
	const int y = 0;

	World_clear(&world);

	assert(MAT_NONE == world.dot[x][y]);
	assert(MAT_NONE == world.dot[x][y + 1]);

	world.spawner[x][y] = true;
	world.spawner_mat[x][y] = mat;
	tick_world();

	assert(mat == world.dot[x][y] ||
	       mat == world.dot[x][y + 1]);
}

void
test_acidity(void)
{
	const enum Mat acid = MAT_SULFURIC_ACID;
	const int ax = 0;
	const int ay = WORLD_H - 1;
	const int vx = ax + 1;
	const int vy = ay;

	size_t i;
	enum Mat vuln = 0;

	World_clear(&world);
	vuln = MAT_GLASS;
	World_use_brush(&world, vuln, WORLD_TEMPERATURE, vx, vy, 0);
	World_use_brush(&world, acid, WORLD_TEMPERATURE, ax, ay, 0);

	for (i = 0; i < 9999; i++) {
		tick_world();
	}
	assert(vuln == world.dot[vx][vy]);
	assert(acid == world.dot[ax][ay]);

	World_clear(&world);
	vuln = MAT_IRON;
	World_use_brush(&world, vuln, WORLD_TEMPERATURE, vx, vy, 0);
	World_use_brush(&world, acid, WORLD_TEMPERATURE, ax, ay, 0);

	for (i = 0; i < (1.0 / (MAT_ACIDITY[acid] * MAT_ACID_VULN[vuln])); i++) {
		tick_world();
	}
	assert(MAT_NONE == world.dot[vx][vy]);
	assert(acid == world.dot[ax][ay]);

	World_clear(&world);
	vuln = MAT_SULFUR;
	World_use_brush(&world, vuln, WORLD_TEMPERATURE, vx, vy, 0);
	World_use_brush(&world, acid, WORLD_TEMPERATURE, ax, ay, 0);

	for (i = 0; i < (1.0 / (MAT_ACIDITY[acid] * MAT_ACID_VULN[vuln])); i++) {
		tick_world();
	}
	assert(vuln == world.dot[vx][vy]);
	assert(MAT_NONE == world.dot[ax][ay]);

	World_clear(&world);
	vuln = MAT_IRON_OXIDE;
	World_use_brush(&world, vuln, WORLD_TEMPERATURE, vx, vy, 0);
	World_use_brush(&world, acid, WORLD_TEMPERATURE, ax, ay, 0);

	for (i = 0; i < (1.0 / (MAT_ACIDITY[acid] * MAT_ACID_VULN[vuln])); i++) {
		tick_world();
	}
	assert(MAT_NONE == world.dot[vx][vy]);
	assert(acid == world.dot[ax][ay]);
}

void
test_mat_property_table_len(void)
{
	assert(MAT_COUNT == ARRLEN(MAT_NAME));
	assert(MAT_COUNT == ARRLEN(MAT_ACIDITY));
	assert(MAT_COUNT == ARRLEN(MAT_ACID_VULN));
	assert(MAT_COUNT == ARRLEN(MAT_FULL_WEIGHT));
	assert(MAT_COUNT == ARRLEN(MAT_BOIL_P));
	assert(MAT_COUNT == ARRLEN(MAT_MELT_P));
	assert(MAT_COUNT == ARRLEN(MAT_MELT_DECOMP));
	assert(MAT_COUNT == ARRLEN(MAT_MELT_PRDCT1_CHANCE));
	assert(MAT_COUNT == ARRLEN(MAT_MELT_PRDCT1));
	assert(MAT_COUNT == ARRLEN(MAT_MELT_PRDCT2));
	assert(MAT_COUNT == ARRLEN(MAT_OXID_P));
	assert(MAT_COUNT == ARRLEN(MAT_OXID_RANDOM));
	assert(MAT_COUNT == ARRLEN(MAT_OXID_PRDCT1_CHANCE));
	assert(MAT_COUNT == ARRLEN(MAT_OXID_PRDCT1));
	assert(MAT_COUNT == ARRLEN(MAT_OXID_PRDCT2));
	assert(MAT_COUNT == ARRLEN(MAT_OXID_HEAT));
	assert(MAT_COUNT == ARRLEN(MAT_OXID_SPEED));
	assert(MAT_COUNT == ARRLEN(MAT_SOLID_S));
	assert(MAT_COUNT == ARRLEN(MAT_TH_COND));
	assert(MAT_COUNT == ARRLEN(MAT_TOUCH_REAGENT));
	assert(MAT_COUNT == ARRLEN(MAT_TOUCH_ALTPRDCT2_CHANCE));
	assert(MAT_COUNT == ARRLEN(MAT_TOUCH_PRDCT1));
	assert(MAT_COUNT == ARRLEN(MAT_TOUCH_PRDCT2));
	assert(MAT_COUNT == ARRLEN(MAT_TOUCH_ALTPRDCT2));
	assert(MAT_COUNT == ARRLEN(MAT_R));
	assert(MAT_COUNT == ARRLEN(MAT_G));
	assert(MAT_COUNT == ARRLEN(MAT_B));
}

void
test_world_file_v1(void)
{
	struct WorldFileV1 wf;

	World_clear(&world);

	wf = WorldFileV1_from_world(world);

	assert(1 == wf.version);
	assert(WORLD_W == wf.width);
	assert(WORLD_H == wf.height);
	assert(0 == wf.spawners);
	assert(0 == wf.unused1);
	assert(0 == wf.unused2);
	assert(0 == wf.unused3);
	assert(0 == wf.unused4);

	WorldFileV1_free(&wf);

	assert(0 == wf.version);
	assert(0 == wf.width);
	assert(0 == wf.height);
	assert(0 == wf.spawners);
}

void
test_world_file_v1_save(const char *path)
{
	FILE *f;
	struct WorldFileV1 wf;

	World_clear(&world);
	World_use_brush(&world, MAT_IRON, WORLD_TEMPERATURE, 0, 0, 0);
	World_use_brush(&world, MAT_OXYGEN, WORLD_TEMPERATURE, WORLD_W - 1, WORLD_H - 1, 0);
	world.spawner[WORLD_W - 1][0] = true;
	world.spawner_mat[WORLD_W - 1][0] = MAT_WATER;

	f = fopen(path, "w");
	assert(f);

	wf = WorldFileV1_from_world(world);

	/* it has its own asserts */
	assert(WorldFileV1_to_file(wf, f));

	fclose(f);
	WorldFileV1_free(&wf);
}

void
test_world_file_v1_load(const char *path)
{
	FILE *f;
	struct World tw;
	struct WorldFileV1 wf;

	f = fopen(path, "r");
	assert(f);

	/* it has its own asserts */
	wf = WorldFileV1_from_file(f);

	assert(1 == wf.version);
	assert(WORLD_W == wf.width);
	assert(WORLD_H == wf.height);
	assert(1 == wf.spawners);
	assert(0 == wf.unused1);
	assert(0 == wf.unused2);
	assert(0 == wf.unused3);
	assert(0 == wf.unused4);

	tw = WorldFileV1_to_world(wf);

	assert(WORLD_W == tw.w);
	assert(WORLD_H == tw.h);
	assert(MAT_IRON == tw.dot[0][0]);
	assert(MAT_OXYGEN == tw.dot[WORLD_W - 1][WORLD_H - 1]);

	fclose(f);
	World_free(&tw);
	WorldFileV1_free(&wf);
}

int
main(int    argc,
     char **argv)
{
	hawps_core_init();
	world = World_new(WORLD_W, WORLD_H);

	assert(2 <= argc);
	test_trunc_float();

	test_gravity();
	test_stack_collapse_grain();
	test_stack_collapse_liquid_or_gas(MAT_WATER);
	test_stack_collapse_liquid_or_gas(MAT_OXYGEN);
	test_thermal_conduction();
	test_thermal_nonconduction();
	test_melt_decomposition();
	test_oxidation();
	test_nonoxidation();
	test_random_oxidation();
	test_touch();
	test_random_touch();
	test_mass_loss_upon_heat_up();
	test_spawner();
	test_acidity();
	test_mat_property_table_len();
	test_world_file_v1();
	test_world_file_v1_save(argv[1]);
	test_world_file_v1_load(argv[1]);

	World_free(&world); /* goodbye, cruel world */
	printf("All tests passed :)\n");
	return 0;
}
