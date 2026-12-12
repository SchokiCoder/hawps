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
tickWorld(void)
{
	WorldUpdate(&world, WORLD_TEMPERATURE);
	WorldSim(&world);
}

float
truncFloat(const float f)
{
	return floorf(f * 100000.0f) / 100000.0f;
}



void
testTruncFloat(void)
{
	assert(truncFloat(0.123456789f) == 0.123450000f);
}

void
testGravity(void)
{
	WorldClear(&world);
	WorldUseBrush(&world, MAT_SAND, WORLD_TEMPERATURE, 0, 0, 0);
	tickWorld();
	assert(world.dot[0][0] != MAT_SAND);
}

void
testStackCollapseGrain(void)
{
	const enum Mat mat = MAT_SAND;
	int i;

	WorldClear(&world);
	for (i = 1; i < 5; i++) {
		WorldUseBrush(
			&world,
			mat,
			WORLD_TEMPERATURE,
			WORLD_W / 2,
			WORLD_H - i,
			0);
	}
	for (i = 0; i < 100; i++) {
		tickWorld();
	}

	assert(world.dot[WORLD_W / 2 - 0][WORLD_H - 4] != mat);

	assert(mat == world.dot[WORLD_W / 2 - 0][WORLD_H - 1]);
	assert(mat == world.dot[WORLD_W / 2 - 1][WORLD_H - 1]);
	assert(mat == world.dot[WORLD_W / 2 + 1][WORLD_H - 1]);
	assert(mat == world.dot[WORLD_W / 2 - 0][WORLD_H - 2]);
}

void
testStackCollapseLiquidOrGas(const enum Mat mat)
{
	int i;

	WorldClear(&world);
	for (i = 1; i < 5; i++) {
		WorldUseBrush(
			&world,
			mat,
			WORLD_TEMPERATURE,
			WORLD_W / 2,
			WORLD_H - i,
			0);
	}
	for (i = 0; i < 4; i++) {
		tickWorld();
	}

	assert(world.dot[WORLD_W / 2][WORLD_H - 2] != mat);
	assert(world.dot[WORLD_W / 2][WORLD_H - 3] != mat);
	assert(world.dot[WORLD_W / 2][WORLD_H - 4] != mat);

	assert(mat == world.dot[WORLD_W / 2 - 0][WORLD_H - 1]);
	assert(
		mat == world.dot[WORLD_W / 2 - 1][WORLD_H - 1] ||
		mat == world.dot[WORLD_W / 2 + 1][WORLD_H - 1]);
	assert(
		mat == world.dot[WORLD_W / 2 - 2][WORLD_H - 1] ||
		mat == world.dot[WORLD_W / 2 + 2][WORLD_H - 1]);
	assert(
		mat == world.dot[WORLD_W / 2 - 3][WORLD_H - 1] ||
		mat == world.dot[WORLD_W / 2 + 3][WORLD_H - 1]);
}

void
testThermalConduction(void)
{
	const float cold = 0.0;
	const float hot = 9001.69;

	WorldClear(&world);

	WorldUseBrush(&world, MAT_IRON, cold, WORLD_W / 2, WORLD_H - 1, 0);
	WorldUseBrush(&world, MAT_IRON, hot, WORLD_W / 2, WORLD_H - 2, 0);

	assert(
		truncFloat(cold) ==
		truncFloat(world.thermo[WORLD_W / 2][WORLD_H - 1]));
	assert(
		truncFloat(hot) ==
		truncFloat(world.thermo[WORLD_W / 2][WORLD_H - 2]));

	tickWorld();

	assert(truncFloat(world.thermo[WORLD_W / 2][WORLD_H - 1]) >
		truncFloat(cold));
	assert(truncFloat(world.thermo[WORLD_W / 2][WORLD_H - 2]) <
		truncFloat(hot));
}

void
testThermalNonconduction(void)
{
	const float temp = 420.0;

	WorldClear(&world);

	WorldUseBrush(&world, MAT_IRON, temp, WORLD_W / 2, WORLD_H - 1, 0);
	WorldUseBrush(&world, MAT_IRON, temp, WORLD_W / 2, WORLD_H - 2, 0);

	assert(
		truncFloat(temp) ==
		truncFloat(world.thermo[WORLD_W / 2][WORLD_H - 1]));
	assert(
		truncFloat(temp) ==
		truncFloat(world.thermo[WORLD_W / 2][WORLD_H - 2]));

	tickWorld();

	assert(
		truncFloat(temp) ==
		truncFloat(world.thermo[WORLD_W / 2][WORLD_H - 1]));
	assert(
		truncFloat(temp) ==
		truncFloat(world.thermo[WORLD_W / 2][WORLD_H - 2]));
}

void
testMeltDecomposition(void)
{
	WorldClear(&world);
	WorldUseBrush(&world, MAT_SAND, 9999.9, 0, 0, 0);
	WorldUseBrush(&world, MAT_CALCIUM_CARBONATE, 9999.9, 0, 1, 0);
	/* no tick needed */

	assert(MAT_MELT_PRDCT1[MAT_SAND] == world.dot[0][0]);
	assert(
		MAT_MELT_PRDCT1[MAT_CALCIUM_CARBONATE] == world.dot[0][1] ||
		MAT_MELT_PRDCT2[MAT_CALCIUM_CARBONATE] == world.dot[0][1]);
}

void
testOxidation(void)
{
	const enum Mat mat = MAT_IRON;
	const int x = 0;
	const int y = WORLD_H - 1;
	const int ox = x + 1;
	const int oy = y;
	int i;

	WorldClear(&world);
	WorldUseBrush(&world, mat, WORLD_TEMPERATURE, x, y, 0);
	WorldUseBrush(&world, MAT_OXYGEN, WORLD_TEMPERATURE, ox, oy, 0);

	assert(mat        == world.dot[x][y]);
	assert(MAT_OXYGEN == world.dot[ox][oy]);

	for (i = 0; i < (1.0 / MAT_OXID_SPEED[mat]); i++) {
		tickWorld();
	}

	assert(MAT_OXID_PRDCT1[mat] == world.dot[x][y]);
	assert(MAT_OXID_PRDCT2[mat] == world.dot[ox][oy]);
}

void
testNonoxidation(void)
{
	const enum Mat amat = MAT_HYDROGEN;
	const int      ax = 0;
	const int      ay = WORLD_H - 1;
	const enum Mat bmat = MAT_COAL;
	const int      bx = 2;
	const int      by = ay;
	int i;

	WorldClear(&world);
	WorldUseBrush(
		&world,
		MAT_OXYGEN,
		WORLD_TEMPERATURE,
		WORLD_W / 2,
		WORLD_H / 2,
		WORLD_W * 2);

	assert(MAT_OXYGEN == world.dot[WORLD_W / 2][0]);
	assert(MAT_OXYGEN == world.dot[WORLD_W / 2][WORLD_H - 1]);

	WorldUseBrush(&world, amat, WORLD_TEMPERATURE, ax, ay, 0);
	WorldUseBrush(&world, bmat, WORLD_TEMPERATURE, bx, by, 0);

	assert(amat == world.dot[ax][ay]);
	assert(bmat == world.dot[bx][by]);

	tickWorld();

	assert(world.oxid[ax][ay] <= 0.0);
	assert(world.oxid[bx][by] <= 0.0);

	tickWorld();

	assert(world.oxid[ax][ay] <= 0.0);
	assert(world.oxid[bx][by] <= 0.0);
}

void
testRandomOxidation(void)
{
	const enum Mat mat = MAT_IRON_THERMITE;
	const int x = WORLD_W - 1;
	const int y = WORLD_H - 1;
	const int ox = x - 1;
	const int oy = y;
	int i;

	WorldClear(&world);
	WorldUseBrush(&world, mat, MAT_OXID_P[mat] + 1, x, y, 0);
	WorldUseBrush(&world, MAT_OXYGEN, MAT_OXID_P[mat] + 1, ox, oy, 0);

	assert(mat        == world.dot[x][y]);
	assert(MAT_OXYGEN == world.dot[ox][oy]);

	for (i = 0; i < (1.0 / MAT_OXID_SPEED[mat]); i++) {
		tickWorld();
	}

	assert(
		MAT_OXID_PRDCT1[mat] == world.dot[x][y] ||
		MAT_OXID_PRDCT2[mat] == world.dot[x][y]);
	assert(
		MAT_OXID_PRDCT1[mat] == world.dot[ox][oy] ||
		MAT_OXID_PRDCT2[mat] == world.dot[ox][oy]);
}

void
testTouch(void)
{
	const int ax = 1;
	const int ay = WORLD_H - 1;
	const int bx = ax - 1;
	const int by = ay;
	const enum Mat mat = MAT_CALCIUM_OXIDE;

	WorldClear(&world);
	WorldUseBrush(&world, mat, WORLD_TEMPERATURE, ax, ay, 0);
	WorldUseBrush(
		&world,
		MAT_TOUCH_REAGENT[mat],
		WORLD_TEMPERATURE,
		bx,
		by,
		0);

	assert(mat                    == world.dot[ax][ay]);
	assert(MAT_TOUCH_REAGENT[mat] == world.dot[bx][by]);

	tickWorld();

	assert(MAT_TOUCH_PRDCT1[mat] == world.dot[ax][ay]);
	assert(MAT_TOUCH_PRDCT2[mat] == world.dot[bx][by]);
}

void
testRandomTouch(void)
{
	const int ax = 1;
	const int ay = WORLD_H - 1;
	const int bx = ax - 1;
	const int by = ay;
	const enum Mat mat = MAT_CALCIUM_HYDROXIDE;

	WorldClear(&world);
	WorldUseBrush(&world, mat, WORLD_TEMPERATURE, ax, ay, 0);
	WorldUseBrush(
		&world,
		MAT_TOUCH_REAGENT[mat],
		WORLD_TEMPERATURE,
		bx,
		by,
		0);

	assert(mat                    == world.dot[ax][ay]);
	assert(MAT_TOUCH_REAGENT[mat] == world.dot[bx][by]);

	tickWorld();

	assert(MAT_TOUCH_PRDCT1[mat] == world.dot[ax][ay]);
	assert(
		MAT_TOUCH_PRDCT2[mat] == world.dot[bx][by] ||
		MAT_TOUCH_ALTPRDCT2[mat] == world.dot[bx][by]);
}

void
testMassLossUponHeatUp(void)
{
	const enum Mat mat = MAT_OXYGEN;
	const int x = 0;
	const int y = WORLD_H - 1;

	WorldClear(&world);
	WorldUseBrush(&world, mat, 0.0, x, y, 0);

	tickWorld();

	assert(
		truncFloat(MAT_FULL_WEIGHT[mat]) ==
		truncFloat(world.weight[x][y]));

	WorldUseHeater(&world, MAT_BOIL_P[mat], x, y, 0);
	tickWorld();

	assert(
		truncFloat(world.weight[x][y]) <
		truncFloat(MAT_FULL_WEIGHT[mat]));
}

void
testSpawner(void)
{
	const enum Mat mat = MAT_OXYGEN;
	const int x = 0;
	const int y = 0;

	WorldClear(&world);

	assert(MAT_NONE == world.dot[x][y]);
	assert(MAT_NONE == world.dot[x][y + 1]);

	world.spawner[x][y] = true;
	world.spawnerMat[x][y] = mat;
	tickWorld();

	assert(
		mat == world.dot[x][y] ||
		mat == world.dot[x][y + 1]);
}

void
testAcidity(void)
{
	const enum Mat acid = MAT_SULFURIC_ACID;
	const int ax = 0;
	const int ay = WORLD_H - 1;
	const int vx = ax + 1;
	const int vy = ay;

	size_t i;
	enum Mat vuln = 0;

	WorldClear(&world);
	vuln = MAT_GLASS;
	WorldUseBrush(&world, vuln, WORLD_TEMPERATURE, vx, vy, 0);
	WorldUseBrush(&world, acid, WORLD_TEMPERATURE, ax, ay, 0);

	for (i = 0; i < 9999; i++) {
		tickWorld();
	}
	assert(vuln == world.dot[vx][vy]);
	assert(acid == world.dot[ax][ay]);

	WorldClear(&world);
	vuln = MAT_IRON;
	WorldUseBrush(&world, vuln, WORLD_TEMPERATURE, vx, vy, 0);
	WorldUseBrush(&world, acid, WORLD_TEMPERATURE, ax, ay, 0);

	for (i = 0; i < (1.0 / (MAT_ACIDITY[acid] * MAT_ACID_VULN[vuln])); i++) {
		tickWorld();
	}
	assert(MAT_NONE == world.dot[vx][vy]);
	assert(acid == world.dot[ax][ay]);

	WorldClear(&world);
	vuln = MAT_SULFUR;
	WorldUseBrush(&world, vuln, WORLD_TEMPERATURE, vx, vy, 0);
	WorldUseBrush(&world, acid, WORLD_TEMPERATURE, ax, ay, 0);

	for (i = 0; i < (1.0 / (MAT_ACIDITY[acid] * MAT_ACID_VULN[vuln])); i++) {
		tickWorld();
	}
	assert(vuln == world.dot[vx][vy]);
	assert(MAT_NONE == world.dot[ax][ay]);

	WorldClear(&world);
	vuln = MAT_IRON_OXIDE;
	WorldUseBrush(&world, vuln, WORLD_TEMPERATURE, vx, vy, 0);
	WorldUseBrush(&world, acid, WORLD_TEMPERATURE, ax, ay, 0);

	for (i = 0; i < (1.0 / (MAT_ACIDITY[acid] * MAT_ACID_VULN[vuln])); i++) {
		tickWorld();
	}
	assert(MAT_NONE == world.dot[vx][vy]);
	assert(acid == world.dot[ax][ay]);
}

void
testMatPropertyTableLen(void)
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
testWorldFileV1(void)
{
	struct WorldFileV1 wf;

	WorldClear(&world);

	wf = WorldFileV1FromWorld(world);

	assert(1 == wf.version);
	assert(WORLD_W == wf.width);
	assert(WORLD_H == wf.height);
	assert(0 == wf.spawners);
	assert(0 == wf.unused1);
	assert(0 == wf.unused2);
	assert(0 == wf.unused3);
	assert(0 == wf.unused4);

	WorldFileV1Free(&wf);

	assert(0 == wf.version);
	assert(0 == wf.width);
	assert(0 == wf.height);
	assert(0 == wf.spawners);
}

void
testWorldFileV1Save(const char *path)
{
	FILE *f;
	struct WorldFileV1 wf;

	WorldClear(&world);
	WorldUseBrush(&world, MAT_IRON, WORLD_TEMPERATURE, 0, 0, 0);
	WorldUseBrush(&world, MAT_OXYGEN, WORLD_TEMPERATURE, WORLD_W - 1, WORLD_H - 1, 0);
	world.spawner[WORLD_W - 1][0] = true;
	world.spawnerMat[WORLD_W - 1][0] = MAT_WATER;

	f = fopen(path, "w");
	assert(f);

	wf = WorldFileV1FromWorld(world);

	/* it has its own asserts */
	assert(WorldFileV1ToFile(wf, f));

	fclose(f);
	WorldFileV1Free(&wf);
}

void
testWorldFileV1Load(const char *path)
{
	FILE *f;
	struct World tw;
	struct WorldFileV1 wf;

	f = fopen(path, "r");
	assert(f);

	/* it has its own asserts */
	wf = WorldFileV1FromFile(f);

	assert(1 == wf.version);
	assert(WORLD_W == wf.width);
	assert(WORLD_H == wf.height);
	assert(1 == wf.spawners);
	assert(0 == wf.unused1);
	assert(0 == wf.unused2);
	assert(0 == wf.unused3);
	assert(0 == wf.unused4);

	tw = WorldFileV1ToWorld(wf);

	assert(WORLD_W == tw.w);
	assert(WORLD_H == tw.h);
	assert(MAT_IRON == tw.dot[0][0]);
	assert(MAT_OXYGEN == tw.dot[WORLD_W - 1][WORLD_H - 1]);

	fclose(f);
	WorldFree(&tw);
	WorldFileV1Free(&wf);
}

int
main(
	int    argc,
	char **argv)
{
	hawpsCoreInit();
	world = WorldNew(WORLD_W, WORLD_H);

	assert(2 <= argc);
	testTruncFloat();

	testGravity();
	testStackCollapseGrain();
	testStackCollapseLiquidOrGas(MAT_WATER);
	testStackCollapseLiquidOrGas(MAT_OXYGEN);
	testThermalConduction();
	testThermalNonconduction();
	testMeltDecomposition();
	testOxidation();
	testNonoxidation();
	testRandomOxidation();
	testTouch();
	testRandomTouch();
	testMassLossUponHeatUp();
	testSpawner();
	testAcidity();
	testMatPropertyTableLen();
	testWorldFileV1();
	testWorldFileV1Save(argv[1]);
	testWorldFileV1Load(argv[1]);

	WorldFree(&world); /* goodbye, cruel world */
	printf("All tests passed :)\n");
	return 0;
}
