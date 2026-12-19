/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2024 - 2026  Andy Frank Schoknecht
 */

#ifndef _HAWPS_WORLD_H
#define _HAWPS_WORLD_H

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "hawps_mat.h"

/* Macros
 */

/* Constant defines
 */

#define WEIGHT_FACTOR_LIQUID 0.95
#define WEIGHT_FACTOR_GAS    0.90
#define WEIGHTLOSS_LIMIT_GAS 5000.0

/* Types
 */
struct World {
	int w;
	int h;

	bool      *_spawner;
	bool     **spawner;
	enum Mat  *_spawnerMat;
	enum Mat **spawnerMat;

	float          *_dissol;
	float         **dissol;
	enum Mat       *_dot;
	enum Mat      **dot;
	float          *_oxid;
	float         **oxid;
	enum MatState  *_state;
	enum MatState **state;
	float          *_thermo;
	float         **thermo;
	float          *_weight;
	float         **weight;
};

/* This struct represents the content of a world file.
 */
struct WorldFileV1 {
	uint32_t  version;
	uint32_t  width;
	uint32_t  height;
	uint32_t  spawners;
	uint32_t  unused1;
	uint32_t  unused2;
	uint32_t  unused3;
	uint32_t  unused4;
	float    *dissol;
	uint16_t *dot;
	float    *oxid;
	uint8_t  *state;
	float    *thermo;
	/* weight is calculated, omitted */
	uint32_t *spawnerX;
	uint32_t *spawnerY;
	uint16_t *spawnerMat;
};

/* Function declarations
 */

struct World
WorldNew(
	const int w,
	const int h);

bool
WorldCanDisplace(
	struct World *w,
	const int     x,
	const int     y,
	const int     dx,
	const int     dy);

void
WorldClear(struct World *w);

void
WorldClearDot(
	struct World *w,
	const int     x,
	const int     y);

static bool
WorldCollapseGasStack(
	struct World *w,
	const int     x,
	const int     y,
	const int     dx,
	const int     dy);

static bool
WorldCollapseLiquidStack(
	struct World *w,
	const int     x,
	const int     y,
	const int     dx,
	const int     dy);

static void
WorldDropGas(
	struct World *w,
	const int     x,
	const int     y);

static void
WorldDropGrain(
	struct World *w,
	const int     x,
	const int     y);

static void
WorldDropLiquid(
	struct World *w,
	const int     x,
	const int     y);

void
WorldFree(struct World *w);

struct World
WorldLoad(FILE *f);

void
WorldSave(
	const struct World  w,
	FILE               *f);

/* You SHOULD call WorldUpdate before this.
 */
void
WorldSim(struct World *w);

static void
WorldSimChemicalReaction(
	struct World *w,
	const int     x,
	const int     y,
	const int     dx,
	const int     dy);

static void
WorldSimGravity(
	struct World *w,
	const int     x,
	const int     y);

static void
WorldSimThConduction(
	struct World *w,
	const int     x,
	const int     y,
	const int     x2,
	const int     y2);

static void
WorldSimToRight(
	struct World *w,
	int          *x,
	const int     y);

static void
WorldSimToLeft(
	struct World *w,
	int          *x,
	const int     y);

/* Swaps all properties of two coordinates.
 */
static void
WorldSwapDots(
	struct World *w,
	const int     x,
	const int     y,
	const int     x2,
	const int     y2);

/* You may want to call WorldSim after this.
 */
void
WorldUpdate(
	struct World *w,
	const float   spawnerTemperature);

static void
WorldUpdateDotFromThermo(
	struct World *w,
	const int     x,
	const int     y);

void
WorldUseBrush(
	struct World   *w,
	const enum Mat  m,
	const float     t,
	const int       xC,
	const int       yC,
	const int       radius);

/* Using this to increase temperature, by giving a negative delta,
 * is inefficient. Cooling requires an additional check.
 * To heat, see WorldUseHeater
 */
void
WorldUseCooler(
	struct World *w,
	const float   delta,
	const int     xC,
	const int     yC,
	const int     radius);

void
WorldUseEraser(
	struct World *w,
	const int     xC,
	const int     yC,
	const int     radius);

/* Using this to decrease temperature, by giving a negative delta,
 * may cause issues, as soon as the temperature of a dot goes negative.
 * To cool, see WorldUseCooler
 */
void
WorldUseHeater(
	struct World *w,
	const float   delta,
	const int     xC,
	const int     yC,
	const int     radius);

struct WorldFileV1
WorldFileV1New(void);

/* @f: File pointer to read from.
 *
 * Returns a struct with invalid version number upon failure.
 */
struct WorldFileV1
WorldFileV1FromFile(FILE *f);

struct WorldFileV1
WorldFileV1FromWorld(const struct World w);

void
WorldFileV1SetInvalid(struct WorldFileV1 *wf);

bool
WorldFileV1ToFile(
	const struct WorldFileV1  wf,
	FILE                     *f);

struct World
WorldFileV1ToWorld(const struct WorldFileV1 wf);

void
WorldFileV1Free(struct WorldFileV1 *wf);

/* Function definitions
 */

#ifdef HAWPS_IMPL

struct World
WorldNew(
	const int w,
	const int h)
{
	int x;
	int y;

	struct World ret = {
		.w =            w,
		.h =            h,
		.dissol =       calloc(w, sizeof(float*)),
		._dissol =      calloc(w * h, sizeof(float)),
		.dot =          calloc(w, sizeof(enum Mat*)),
		._dot =         calloc(w * h, sizeof(enum Mat)),
		.oxid =         calloc(w, sizeof(float*)),
		._oxid =        calloc(w * h, sizeof(float)),
		.spawner =      calloc(w, sizeof(int*)),
		._spawner =     calloc(w * h, sizeof(int)),
		.spawnerMat =  calloc(w, sizeof(enum Mat*)),
		._spawnerMat = calloc(w * h, sizeof(enum Mat)),
		.state =        calloc(w, sizeof(enum MatState*)),
		._state =       calloc(w * h, sizeof(enum MatState)),
		.thermo =       calloc(w, sizeof(float*)),
		._thermo =      calloc(w * h, sizeof(float)),
		.weight =       calloc(w, sizeof(float*)),
		._weight =      calloc(w * h, sizeof(float))
	};

	for (x = 0; x < w; x++) {
		ret.dissol[x] = &ret._dissol[x * h];
		ret.dot[x] = &ret._dot[x * h];
		ret.oxid[x] = &ret._oxid[x * h];
		ret.spawner[x] = &ret._spawner[x * h];
		ret.spawnerMat[x] = &ret._spawnerMat[x * h];
		ret.state[x] = &ret._state[x * h];
		ret.thermo[x] = &ret._thermo[x * h];
		ret.weight[x] = &ret._weight[x * h];
	}

	return ret;
}

bool
WorldCanDisplace(
	struct World *w,
	const int     x,
	const int     y,
	const int     dx,
	const int     dy)
{
	if (MAT_NONE == w->dot[dx][dy]) {
		return true;
	}

	switch (w->state[dx][dy]) {
	case MS_STATIC:
		return false;
		break;

	case MS_GRAIN:
		if (w->state[x][y] == MS_GRAIN) {
			return false;
		}
		break;

	case MS_LIQUID:
	case MS_GAS:
		if (w->weight[dx][dy] < w->weight[x][y]) {
			return true;
		}
		break;

	case MS_COUNT:
		break;
	}

	return false;
}

void
WorldClear(struct World *w)
{
	int x, y;

	for (x = 0; x < w->w; x++) {
		for (y = 0; y < w->h; y++) {
			w->spawner[x][y] = false;
			WorldClearDot(w, x, y);
		}
	}
}

void
WorldClearDot(
	struct World *w,
	const int     x,
	const int     y)
{
	w->dot[x][y] = MAT_NONE;
	w->state[x][y] = MS_STATIC;
	w->thermo[x][y] = 0;
}

static bool
WorldCollapseGasStack(
	struct World *w,
	const int     x,
	const int     y,
	const int     dx,
	const int     dy)
{
	if (WorldCanDisplace(w, x, y, dx, dy)) {
		WorldSwapDots(w, x, y, dx, dy);
		return false;
	}

	if (MS_STATIC == w->state[dx][dy] ||
	    MS_GRAIN == w->state[dx][dy]) {
		return true;
	}

	return false;
}

static bool
WorldCollapseLiquidStack(
	struct World *w,
	const int     x,
	const int     y,
	const int     dx,
	const int     dy)
{
	if (WorldCanDisplace(w, x, y, dx, dy)) {
		WorldSwapDots(w, x, y, dx, dy);
		return false;
	}

	if (MS_STATIC == w->state[dx][dy] ||
	    MS_GRAIN == w->state[dx][dy]) {
		return true;
	}

	return false;
}

static void
WorldDropGas(
	struct World *w,
	const int     x,
	const int     y)
{
	int dx, dy;

	dx = x;
	dy = y + 1;
	if (WorldCanDisplace(w, x, y, dx, dy)) {
		WorldSwapDots(w, x, y, dx, dy);
		return;
	}

	dy = y + 1;
	for (dx = x - 1; dx >= 0; dx--) {
		if (WorldCollapseGasStack(w, x, y, dx, dy)) {
			break;
		}
	}
	for (dx = x + 1; dx < w->w; dx++) {
		if (WorldCollapseGasStack(w, x, y, dx, dy)) {
			break;
		}
	}
}

static void
WorldDropGrain(
	struct World *w,
	const int     x,
	const int     y)
{
	int dx, dy;

	dx = x;
	dy = y + 1;
	if (WorldCanDisplace(w, x, y, dx, dy)) {
		WorldSwapDots(w, x, y, dx, dy);
		return;
	}

	if (x - 1 >= 0) {
		dx = x - 1;
		dy = y + 1;

		if (WorldCanDisplace(w, x, y, dx, dy)) {
			WorldSwapDots(w, x, y, dx, dy);
			return;
		}
	}
	if (x + 1 < w->w) {
		dx = x + 1;
		dy = y + 1;

		if (WorldCanDisplace(w, x, y, dx, dy)) {
			WorldSwapDots(w, x, y, dx, dy);
			return;
		}
	}
}

static void
WorldDropLiquid(
	struct World *w,
	const int     x,
	const int     y)
{
	int dx, dy;

	dx = x;
	dy = y + 1;
	if (WorldCanDisplace(w, x, y, dx, dy)) {
		WorldSwapDots(w, x, y, dx, dy);
		return;
	}

	dy = y + 1;
	for (dx = x - 1; dx >= 0; dx--) {
		if (WorldCollapseLiquidStack(w, x, y, dx, dy)) {
			break;
		}
	}
	for (dx = x + 1; dx < w->w; dx++) {
		if (WorldCollapseLiquidStack(w, x, y, dx, dy)) {
			break;
		}
	}
}

void
WorldFree(struct World *w)
{
	if (w->dissol != NULL) {
		free(w->dissol);
		w->dissol = NULL;
	}

	if (w->_dissol != NULL) {
		free(w->_dissol);
		w->_dissol = NULL;
	}

	if (w->dot != NULL) {
		free(w->dot);
		w->dot = NULL;
	}

	if (w->_dot != NULL) {
		free(w->_dot);
		w->_dot = NULL;
	}

	if (w->oxid != NULL) {
		free(w->oxid);
		w->oxid = NULL;
	}

	if (w->_oxid != NULL) {
		free(w->_oxid);
		w->_oxid = NULL;
	}

	if (w->spawner != NULL) {
		free(w->spawner);
		w->spawner = NULL;
	}

	if (w->_spawner != NULL) {
		free(w->_spawner);
		w->_spawner = NULL;
	}

	if (w->spawnerMat != NULL) {
		free(w->spawnerMat);
		w->spawnerMat = NULL;
	}

	if (w->_spawnerMat != NULL) {
		free(w->_spawnerMat);
		w->_spawnerMat = NULL;
	}

	if (w->state != NULL) {
		free(w->state);
		w->state = NULL;
	}

	if (w->_state != NULL) {
		free(w->_state);
		w->_state = NULL;
	}

	if (w->thermo != NULL) {
		free(w->thermo);
		w->thermo = NULL;
	}

	if (w->_thermo != NULL) {
		free(w->_thermo);
		w->_thermo = NULL;
	}

	if (w->weight != NULL) {
		free(w->weight);
		w->weight = NULL;
	}

	if (w->_weight != NULL) {
		free(w->_weight);
		w->_weight = NULL;
	}
}

struct World
WorldLoad(FILE *f)
{
	struct World       ret;
	struct WorldFileV1 wf;

	wf = WorldFileV1FromFile(f);
	if (0 == wf.version) {
		ret.w = 0;
		ret.h = 0;
		return ret;
	}

	ret = WorldFileV1ToWorld(wf);

	WorldFileV1Free(&wf);

	return ret;
}

void
WorldSave(
	const struct World  w,
	FILE               *f)
{
	struct WorldFileV1 wf;

	wf = WorldFileV1FromWorld(w);
	WorldFileV1ToFile(wf, f);

	WorldFileV1Free(&wf);
}

void
WorldSim(struct World *w)
{
	int x, y;

	y = w->h - 1;
	for (x = 1; x <= w->w - 2; x++) {
		if (MAT_NONE == w->dot[x][y]) {
			continue;
		}

		WorldSimThConduction(w, x, y, x - 1, y);
		WorldSimThConduction(w, x, y, x + 1, y);
		WorldSimChemicalReaction(w, x, y, x - 1, y);
		WorldSimChemicalReaction(w, x, y, x + 1, y);
		WorldSimChemicalReaction(w, x, y, x, y - 1);
	}

	WorldSimChemicalReaction(w, 0, w->h - 1, 1, w->h - 1);
	WorldSimChemicalReaction(w, w->w - 1, w->h - 1, w->w - 2, w->h - 1);

	y = w->h - 2;
	while (1) {
		if (y <= 0) {
			break;
		}
		WorldSimToRight(w, &x, y);
		y -= 1;

		if (y <= 0) {
			break;
		}
		WorldSimToLeft(w, &x, y);
		y -= 1;
	}

	y = 0;
	for (x = 1; x <= w->w - 2; x++) {
		if (MAT_NONE == w->dot[x][y]) {
			continue;
		}

		WorldSimThConduction(w, x, y, x, y + 1);
		WorldSimThConduction(w, x, y, x - 1, y);
		WorldSimThConduction(w, x, y, x + 1, y);
		WorldSimChemicalReaction(w, x, y, x, y + 1);
		WorldSimChemicalReaction(w, x, y, x - 1, y);
		WorldSimChemicalReaction(w, x, y, x + 1, y);
		WorldSimGravity(w, x, y);
	}

	WorldSimChemicalReaction(w, 0, 0, 1, 0);
	WorldSimChemicalReaction(w, w->w - 1, 0, w->w - 2, 0);

	x = 0;
	for (y = w->h - 2; y >= 0; y--) {
		if (MAT_NONE == w->dot[x][y]) {
			continue;
		}

		WorldSimThConduction(w, x, y, x, y + 1);
		WorldSimChemicalReaction(w, x, y, x, y + 1);
		WorldSimChemicalReaction(w, x, y, x + 1, y);
		WorldSimGravity(w, x, y);
	}

	x = w->w - 1;
	for (y = w->h - 2; y >= 0; y--) {
		if (MAT_NONE == w->dot[x][y]) {
			continue;
		}

		WorldSimThConduction(w, x, y, x, y + 1);
		WorldSimChemicalReaction(w, x, y, x, y + 1);
		WorldSimChemicalReaction(w, x, y, x - 1, y);
		WorldSimGravity(w, x, y);
	}
}

static void
WorldSimChemicalReaction(
	struct World *w,
	const int     x,
	const int     y,
	const int     dx,
	const int     dy)
{
	float acidBackfire;
	float acidDamage;
	float th;

	acidDamage = MAT_ACIDITY[w->dot[dx][dy]] * MAT_ACID_VULN[w->dot[x][y]];
	if (acidDamage > 0.0) {
		acidBackfire =
			MAT_ACIDITY[w->dot[dx][dy]] *
			(1.0 - MAT_ACID_VULN[w->dot[x][y]]) *
			0.1;

		w->dissol[x][y] += acidDamage;
		w->dissol[dx][dy] += acidBackfire;

		if (w->dissol[x][y] >= 1.0) {
			w->dissol[x][y] = 0.0;
			WorldClearDot(w, x, y);
		}
		if (w->dissol[dx][dy] >= 1.0) {
			w->dissol[dx][dy] = 0.0;
			WorldClearDot(w, dx, dy);
		}
	}

	if (MAT_OXYGEN == w->dot[dx][dy] &&
	    MAT_OXID_SPEED[w->dot[x][y]] > 0.0 &&
	    w->thermo[x][y] >= MAT_OXID_P[w->dot[x][y]]) {
		th =
			MAT_OXID_HEAT[w->dot[x][y]] *
			MAT_OXID_SPEED[w->dot[x][y]] /
			2.0;

		w->oxid[x][y] += MAT_OXID_SPEED[w->dot[x][y]];
		w->thermo[x][y] += th;
		w->thermo[dx][dy] += th;

		if (w->oxid[x][y] >= 1.0) {
			MatOxidPrdcts(
				w->dot[x][y],
				&w->dot[x][y],
				&w->dot[dx][dy]);
			w->oxid[x][y] = 0.0;
		}
	}

	if (MAT_TOUCH_REAGENT[w->dot[x][y]] != MAT_NONE &&
	    MAT_TOUCH_REAGENT[w->dot[x][y]] == w->dot[dx][dy]) {
		MatTouchPrdcts(w->dot[x][y], &w->dot[x][y], &w->dot[dx][dy]);
	}
}

static void
WorldSimGravity(
	struct World *w,
	const int     x,
	const int     y)
{
	switch (w->state[x][y]) {
	case MS_GAS:
		WorldDropGas(w, x, y);
		break;

	case MS_GRAIN:
		WorldDropGrain(w, x, y);
		break;

	case MS_LIQUID:
		WorldDropLiquid(w, x, y);
		break;

	default:
		break;
	}
}

static void
WorldSimThConduction(
	struct World *w,
	const int     x,
	const int     y,
	const int     x2,
	const int     y2)
{
	float c1, c2, combCond;

	if (MAT_NONE == w->dot[x2][y2]) {
		return;
	}

	combCond = (MAT_TH_COND[w->dot[x][y]] + MAT_TH_COND[w->dot[x2][y2]]) / 2;
	c1 = (w->thermo[x2][y2] - w->thermo[x][y]) * combCond;
	c2 = (w->thermo[x][y] - w->thermo[x2][y2]) * combCond;

	w->thermo[x][y] += c1;
	w->thermo[x2][y2] += c2;
}

static void
WorldSimToRight(
	struct World *w,
	int          *x,
	const int     y)
{
	for (*x = 1; *x <= w->w - 2; *x += 1) {
		if (MAT_NONE == w->dot[*x][y]) {
			continue;
		}

		WorldSimThConduction(w, *x, y, *x, y + 1);
		WorldSimThConduction(w, *x, y, *x - 1, y);
		WorldSimThConduction(w, *x, y, *x + 1, y);
		WorldSimChemicalReaction(w, *x, y, *x, y + 1);
		WorldSimChemicalReaction(w, *x, y, *x, y - 1);
		WorldSimChemicalReaction(w, *x, y, *x - 1, y);
		WorldSimChemicalReaction(w, *x, y, *x + 1, y);
		WorldSimGravity(w, *x, y);
	}
}

static void
WorldSimToLeft(
	struct World *w,
	int          *x,
	const int     y)
{
	for (*x = w->w - 2; *x >= 1; *x -= 1) {
		if (MAT_NONE == w->dot[*x][y]) {
			continue;
		}

		WorldSimThConduction(w, *x, y, *x, y + 1);
		WorldSimThConduction(w, *x, y, *x - 1, y);
		WorldSimThConduction(w, *x, y, *x + 1, y);
		WorldSimChemicalReaction(w, *x, y, *x, y + 1);
		WorldSimChemicalReaction(w, *x, y, *x, y - 1);
		WorldSimChemicalReaction(w, *x, y, *x - 1, y);
		WorldSimChemicalReaction(w, *x, y, *x + 1, y);
		WorldSimGravity(w, *x, y);
	}
}

static void
WorldSwapDots(
	struct World *w,
	const int     x,
	const int     y,
	const int     x2,
	const int     y2)
{
	float         tmpD = w->dissol[x][y];
	enum Mat      tmpM = w->dot[x][y];
	float         tmpO = w->oxid[x][y];
	enum MatState tmpS = w->state[x][y];
	float         tmpT = w->thermo[x][y];

	w->dissol[x][y] = w->dissol[x2][y2];
	w->dot[x][y] = w->dot[x2][y2];
	w->oxid[x][y] = w->oxid[x2][y2];
	w->state[x][y] = w->state[x2][y2];
	w->thermo[x][y] = w->thermo[x2][y2];

	w->dissol[x2][y2] = tmpD;
	w->dot[x2][y2] = tmpM;
	w->oxid[x2][y2] = tmpO;
	w->state[x2][y2] = tmpS;
	w->thermo[x2][y2] = tmpT;
}

void
WorldUpdate(
	struct World *w,
	const float   spawnerTemperature)
{
	int x, y;

	for (x = 0; x < w->w; x++) {
		for (y = 0; y < w->h; y++) {
			if (w->spawner[x][y]) {
				w->dot[x][y] = w->spawnerMat[x][y];
				w->thermo[x][y] = spawnerTemperature;
			}

			WorldUpdateDotFromThermo(w, x, y);
		}
	}
}

static void
WorldUpdateDotFromThermo(
	struct World *w,
	const int     x,
	const int     y)
{
	if (w->thermo[x][y] < MAT_MELT_P[w->dot[x][y]]) {
		w->state[x][y] = MAT_SOLID_S[w->dot[x][y]];
		w->weight[x][y] = MAT_FULL_WEIGHT[w->dot[x][y]];
	} else if (w->thermo[x][y] < MAT_BOIL_P[w->dot[x][y]]) {
		w->state[x][y] = MS_LIQUID;

		if (MAT_MELT_DECOMP[w->dot[x][y]]) {
			w->dot[x][y] = MatMeltPrdct(w->dot[x][y]);
		}

		w->weight[x][y] =
			MAT_FULL_WEIGHT[w->dot[x][y]] *
			WEIGHT_FACTOR_LIQUID;
	} else {
		w->state[x][y] = MS_GAS;
		w->weight[x][y] =
			MAT_FULL_WEIGHT[w->dot[x][y]] *
			WEIGHT_FACTOR_GAS;
		w->weight[x][y] -=
			w->weight[x][y] *
			(w->thermo[x][y] - MAT_BOIL_P[w->dot[x][y]]) /
			WEIGHTLOSS_LIMIT_GAS;
	}
}

void
WorldUseBrush(
	struct World   *w,
	const enum Mat  m,
	const float     t,
	const int       xC,
	const int       yC,
	const int       radius)
{
	int x, y;
	int x1 = xC - radius;
	int x2 = xC + radius;
	int y1 = yC - radius;
	int y2 = yC + radius;

	if (x1 < 0) {
		x1 = 0;
	}
	if (x2 >= w->w) {
		x2 = w->w - 1;
	}
	if (y1 < 0) {
		y1 = 0;
	}
	if (y2 >= w->h) {
		y2 = w->h - 1;
	}

	for (x = x1; x <= x2; x++) {
		for (y = y1; y <= y2; y++) {
			w->dissol[x][y] = 0.0;
			w->dot[x][y] = m;
			w->oxid[x][y] = 0.0;
			w->thermo[x][y] = t;

			if (w->thermo[x][y] >= MAT_BOIL_P[w->dot[x][y]]) {
				if (MAT_MELT_DECOMP[w->dot[x][y]]) {
					w->dot[x][y] =
						MatMeltPrdct(w->dot[x][y]);
				}
			}
		}
	}
}

void
WorldUseCooler(
	struct World *w,
	const float   delta,
	const int     xC,
	const int     yC,
	const int     radius)
{
	int x, y;
	int x1 = xC - radius;
	int x2 = xC + radius;
	int y1 = yC - radius;
	int y2 = yC + radius;

	if (x1 < 0) {
		x1 = 0;
	}
	if (x2 >= w->w) {
		x2 = w->w - 1;
	}
	if (y1 < 0) {
		y1 = 0;
	}
	if (y2 >= w->h) {
		y2 = w->h - 1;
	}

	for (x = x1; x <= x2; x++) {
		for (y = y1; y <= y2; y++) {
			w->thermo[x][y] -= delta;

			if (w->thermo[x][y] < 0.0) {
				w->thermo[x][y] = 0.0;
			}
		}
	}
}

void
WorldUseEraser(
	struct World *w,
	const int     xC,
	const int     yC,
	const int     radius)
{
	int x, y;
	int x1 = xC - radius;
	int x2 = xC + radius;
	int y1 = yC - radius;
	int y2 = yC + radius;

	if (x1 < 0) {
		x1 = 0;
	}
	if (x2 >= w->w) {
		x2 = w->w - 1;
	}
	if (y1 < 0) {
		y1 = 0;
	}
	if (y2 >= w->h) {
		y2 = w->h - 1;
	}

	for (x = x1; x <= x2; x++) {
		for (y = y1; y <= y2; y++) {
			WorldClearDot(w, x, y);
			w->spawner[x][y] = 0;
		}
	}
}

void
WorldUseHeater(
	struct World *w,
	const float   delta,
	const int     xC,
	const int     yC,
	const int     radius)
{
	int x, y;
	int x1 = xC - radius;
	int x2 = xC + radius;
	int y1 = yC - radius;
	int y2 = yC + radius;

	if (x1 < 0) {
		x1 = 0;
	}
	if (x2 >= w->w) {
		x2 = w->w - 1;
	}
	if (y1 < 0) {
		y1 = 0;
	}
	if (y2 >= w->h) {
		y2 = w->h - 1;
	}

	for (x = x1; x <= x2; x++) {
		for (y = y1; y <= y2; y++) {
			w->thermo[x][y] += delta;
		}
	}
}

struct WorldFileV1
WorldFileV1New(void)
{
	struct WorldFileV1 ret;

	ret.version = 1;
	ret.width = 0;
	ret.height = 0;
	ret.spawners = 0;
	ret.unused1 = 0;
	ret.unused2 = 0;
	ret.unused3 = 0;
	ret.unused4 = 0;
	ret.dissol = NULL;
	ret.dot = NULL;
	ret.oxid = NULL;
	ret.state = NULL;
	ret.thermo = NULL;
	ret.spawnerX = NULL;
	ret.spawnerY = NULL;
	ret.spawnerMat = NULL;

	return ret;
}

struct WorldFileV1
WorldFileV1FromFile(FILE *f)
{
	uint32_t temp;
	struct WorldFileV1 ret;

	ret = WorldFileV1New();

	if (!f) {
		WorldFileV1SetInvalid(&ret);
		return ret;
	}

	assert(1 == fread(&temp, sizeof(temp), 1, f));

	if (temp != ret.version) {
		WorldFileV1SetInvalid(&ret);
		return ret;
	}

	assert(1 == fread(&ret.width, sizeof(ret.width), 1, f));
	assert(1 == fread(&ret.height, sizeof(ret.height), 1, f));
	assert(1 == fread(&ret.spawners, sizeof(ret.spawners), 1, f));
	assert(1 == fread(&ret.unused1, sizeof(ret.unused1), 1, f));
	assert(1 == fread(&ret.unused2, sizeof(ret.unused2), 1, f));
	assert(1 == fread(&ret.unused3, sizeof(ret.unused3), 1, f));
	assert(1 == fread(&ret.unused4, sizeof(ret.unused4), 1, f));

	ret.dissol = malloc(sizeof(float) * ret.width * ret.height);
	ret.dot    = malloc(sizeof(uint16_t) * ret.width * ret.height);
	ret.oxid   = malloc(sizeof(float) * ret.width * ret.height);
	ret.state  = malloc(sizeof(uint8_t) * ret.width * ret.height);
	ret.thermo = malloc(sizeof(float) * ret.width * ret.height);
	ret.spawnerX   = malloc(sizeof(uint32_t) * ret.spawners);
	ret.spawnerY   = malloc(sizeof(uint32_t) * ret.spawners);
	ret.spawnerMat = malloc(sizeof(uint16_t) * ret.spawners);

	assert(
		ret.width * ret.height ==
		fread(ret.dissol, sizeof(ret.dissol[0]), ret.width * ret.height, f));
	assert(
		ret.width * ret.height ==
		fread(ret.dot, sizeof(ret.dot[0]), ret.width * ret.height, f));
	assert(
		ret.width * ret.height ==
		fread(ret.oxid, sizeof(ret.oxid[0]), ret.width * ret.height, f));
	assert(
		ret.width * ret.height ==
		fread(ret.state, sizeof(ret.state[0]), ret.width * ret.height, f));
	assert(
		ret.width * ret.height ==
		fread(ret.thermo, sizeof(ret.thermo[0]), ret.width * ret.height, f));

	assert(
		ret.spawners ==
		fread(ret.spawnerX, sizeof(ret.spawnerX[0]), ret.spawners, f));
	assert(
		ret.spawners ==
		fread(ret.spawnerY, sizeof(ret.spawnerY[0]), ret.spawners, f));
	assert(
		ret.spawners ==
		fread(ret.spawnerMat, sizeof(ret.spawnerMat[0]), ret.spawners, f));

	return ret;
}

struct WorldFileV1
WorldFileV1FromWorld(const struct World w)
{
	struct WorldFileV1 ret;
	size_t spawnersAlloc = 8;
	uint32_t x, y;

	ret = WorldFileV1New();
	ret.width = w.w;
	ret.height = w.h;
	ret.dissol = malloc(sizeof(float) * ret.width * ret.height);
	ret.dot    = malloc(sizeof(uint16_t) * ret.width * ret.height);
	ret.oxid   = malloc(sizeof(float) * ret.width * ret.height);
	ret.state  = malloc(sizeof(uint8_t) * ret.width * ret.height);
	ret.thermo = malloc(sizeof(float) * ret.width * ret.height);
	ret.spawnerX   = malloc(sizeof(uint32_t) * spawnersAlloc);
	ret.spawnerY   = malloc(sizeof(uint32_t) * spawnersAlloc);
	ret.spawnerMat = malloc(sizeof(uint16_t) * spawnersAlloc);

	for (x = 0; x < (uint32_t) w.w; x++) {
		for (y = 0; y < (uint32_t) w.h; y++) {
			ret.dissol[x * w.h + y] = w.dissol[x][y];
			ret.dot[x * w.h + y] = w.dot[x][y];
			ret.oxid[x * w.h + y] = w.oxid[x][y];
			ret.state[x * w.h + y] = w.state[x][y];
			ret.thermo[x * w.h + y] = w.thermo[x][y];

			if (!w.spawner[x][y]) {
				continue;
			}

			ret.spawners++;
			if (ret.spawners > spawnersAlloc) {
				spawnersAlloc *= 2;
				ret.spawnerX = realloc(
					ret.spawnerX,
					sizeof(ret.spawnerX[0]) *
						spawnersAlloc);
				ret.spawnerY = realloc(
					ret.spawnerY,
					sizeof(ret.spawnerY[0]) *
						spawnersAlloc);
				ret.spawnerMat = realloc(
					ret.spawnerMat,
					sizeof(ret.spawnerMat[0]) *
						spawnersAlloc);
			}
			ret.spawnerX[ret.spawners - 1] = x;
			ret.spawnerY[ret.spawners - 1] = y;
			ret.spawnerMat[ret.spawners - 1] = w.spawnerMat[x][y];
		}
	}

	return ret;
}

void
WorldFileV1SetInvalid(struct WorldFileV1 *wf)
{
	*wf = WorldFileV1New();
	wf->version = 0;
	wf->width = -1;
	wf->height = -1;
	wf->spawners = -1;
}

bool
WorldFileV1ToFile(
	const struct WorldFileV1  wf,
	FILE                     *f)
{
	if (NULL == f) {
		return false;
	}

	assert(1 == fwrite(&wf.version, sizeof(wf.version), 1, f));
	assert(1 == fwrite(&wf.width, sizeof(wf.width), 1, f));
	assert(1 == fwrite(&wf.height, sizeof(wf.height), 1, f));
	assert(1 == fwrite(&wf.spawners, sizeof(wf.spawners), 1, f));
	assert(1 == fwrite(&wf.unused1, sizeof(wf.unused1), 1, f));
	assert(1 == fwrite(&wf.unused2, sizeof(wf.unused2), 1, f));
	assert(1 == fwrite(&wf.unused3, sizeof(wf.unused3), 1, f));
	assert(1 == fwrite(&wf.unused4, sizeof(wf.unused4), 1, f));

	assert(
		wf.width * wf.height ==
		fwrite(wf.dissol, sizeof(wf.dissol[0]), wf.width * wf.height, f));
	assert(
		wf.width * wf.height ==
		fwrite(wf.dot, sizeof(wf.dot[0]), wf.width * wf.height, f));
	assert(
		wf.width * wf.height ==
		fwrite(wf.oxid, sizeof(wf.oxid[0]), wf.width * wf.height, f));
	assert(
		wf.width * wf.height ==
		fwrite(wf.state, sizeof(wf.state[0]), wf.width * wf.height, f));
	assert(
		wf.width * wf.height ==
		fwrite(wf.thermo, sizeof(wf.thermo[0]), wf.width * wf.height, f));

	assert(
		wf.spawners ==
		fwrite(wf.spawnerX, sizeof(wf.spawnerX[0]), wf.spawners, f));
	assert(
		wf.spawners ==
		fwrite(wf.spawnerY, sizeof(wf.spawnerY[0]), wf.spawners, f));
	assert(
		wf.spawners ==
		fwrite(wf.spawnerMat, sizeof(wf.spawnerMat[0]), wf.spawners, f));

	return true;
}

struct World
WorldFileV1ToWorld(const struct WorldFileV1 wf)
{
	struct World ret;
	uint32_t i, x, y;

	ret = WorldNew(wf.width, wf.height);

	for (x = 0; x < wf.width; x++) {
		for (y = 0; y < wf.height; y++) {
			ret.dissol[x][y] = wf.dissol[x * wf.height + y];
			ret.dot[x][y] = wf.dot[x * wf.height + y];
			ret.oxid[x][y] = wf.oxid[x * wf.height + y];
			ret.state[x][y] = wf.state[x * wf.height + y];
			ret.thermo[x][y] = wf.thermo[x * wf.height + y];
		}
	}

	for (i = 0; i < wf.spawners; i++) {
		ret.spawner[wf.spawnerX[i]][wf.spawnerY[i]] = true;
		ret.spawnerMat[wf.spawnerX[i]][wf.spawnerY[i]] =
			wf.spawnerMat[i];
	}

	return ret;
}

void
WorldFileV1Free(struct WorldFileV1 *wf)
{
	if (NULL != wf->dissol) {
		free(wf->dissol);
		wf->dissol = NULL;
	}
	if (NULL != wf->dot) {
		free(wf->dot);
		wf->dot = NULL;
	}
	if (NULL != wf->oxid) {
		free(wf->oxid);
		wf->oxid = NULL;
	}
	if (NULL != wf->state) {
		free(wf->state);
		wf->state = NULL;
	}
	if (NULL != wf->thermo) {
		free(wf->thermo);
		wf->thermo = NULL;
	}
	if (NULL != wf->spawnerX) {
		free(wf->spawnerX);
		wf->spawnerX = NULL;
	}
	if (NULL != wf->spawnerY) {
		free(wf->spawnerY);
		wf->spawnerY = NULL;
	}
	if (NULL != wf->spawnerMat) {
		free(wf->spawnerMat);
		wf->spawnerMat = NULL;
	}
	wf->version = 0;
	wf->width = 0;
	wf->height = 0;
	wf->spawners = 0;
}

#endif /* HAWPS_IMPL */

#endif /* _HAWPS_WORLD_H */
