/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2024 - 2026  Andy Frank Schoknecht
 */

#ifndef _HAWPS_COLOR_H
#define _HAWPS_COLOR_H

/* Macros
 */

/* Constant defines
 */

#define GLOW_MAX_ALPHA 200
#define GLOW_RANGES    78  /* Kelvin / 100 */

/* Types
 */

struct GlowRangeDef {
	int i;
	int r;
	int g;
	int b;
	int a;
};

struct Rgba {
	unsigned char r;
	unsigned char g;
	unsigned char b;
	unsigned char a;
};

struct RgbaFloat {
	float r;
	float g;
	float b;
	float a;
};

/* Constants
 */

static const struct GlowRangeDef glowRange[] = {
	{.i = 0, .r = 0, .g = 0, .b = 0, .a = 0},
	{.i = 7,  .r = 255, .g = 0,   .b = 0,   .a = 0}, /* draper point */
	{.i = 40, .r = 255, .g = 0,   .b = 0,   .a = GLOW_MAX_ALPHA},
	{.i = 44, .r = 255, .g = 0,   .b = 0,   .a = GLOW_MAX_ALPHA},
	{.i = 46, .r = 255, .g = 127, .b = 0,   .a = GLOW_MAX_ALPHA},
	{.i = 48, .r = 255, .g = 190, .b = 0,   .a = GLOW_MAX_ALPHA},
	{.i = 50, .r = 255, .g = 255, .b = 0,   .a = GLOW_MAX_ALPHA},
	{.i = 52, .r = 0,   .g = 255, .b = 0,   .a = GLOW_MAX_ALPHA},
	{.i = 54, .r = 0,   .g = 255, .b = 0,   .a = GLOW_MAX_ALPHA},
	{.i = 57, .r = 0,   .g = 255, .b = 255, .a = GLOW_MAX_ALPHA},
	{.i = 58, .r = 0,   .g = 255, .b = 255, .a = GLOW_MAX_ALPHA},
	{.i = 61, .r = 0,   .g = 0,   .b = 255, .a = GLOW_MAX_ALPHA},
	{.i = 65, .r = 0,   .g = 0,   .b = 255, .a = GLOW_MAX_ALPHA},
	{.i = 72, .r = 127, .g = 0,   .b = 255, .a = GLOW_MAX_ALPHA},
	{.i = 75, .r = 127, .g = 0,   .b = 255, .a = GLOW_MAX_ALPHA},
	{.i = 78, .r = 127, .g = 0,   .b = 255, .a = 0}
};

/* Global variables
 */

struct Rgba glowColors[GLOW_RANGES];

/* Function declarations
 */

/* Instead of doing expensive HSV stuff for temperature based glowing,
 * we prepare an array of glow colors,
 * which we then iterate through based on dot temperature.
 */
void
glowcolorInit(void);

static float
glowRangeDefToGlowColorStep(
	const float i1,
	const float c1,
	const float i2,
	const float c2);

struct Rgba
RgbaBlend(
	const struct Rgba src,
	const struct Rgba dest);

struct Rgba
RgbaFromThermo(const float thermo);

/* Function definitions
 */

#ifdef HAWPS_IMPL

void
glowcolorInit(void)
{
	int a;
	int b;
	float rStep;
	float gStep;
	float bStep;
	float aStep;
	struct RgbaFloat tempGlowColors[GLOW_RANGES];

	glowColors[0].r = 0;
	glowColors[0].g = 0;
	glowColors[0].b = 0;
	glowColors[0].a = 0;

	tempGlowColors[0].r = 0.0;
	tempGlowColors[0].g = 0.0;
	tempGlowColors[0].b = 0.0;
	tempGlowColors[0].a = 0.0;

	a = 1;
	b = 0;
	for (; a < GLOW_RANGES; a++) {

		if (a > glowRange[b].i) {
			b++;
			rStep = glowRangeDefToGlowColorStep(
				glowRange[b - 1].i,
				glowRange[b - 1].r,
				glowRange[b].i,
				glowRange[b].r);
			gStep = glowRangeDefToGlowColorStep(
				glowRange[b - 1].i,
				glowRange[b - 1].g,
				glowRange[b].i,
				glowRange[b].g);
			bStep = glowRangeDefToGlowColorStep(
				glowRange[b - 1].i,
				glowRange[b - 1].b,
				glowRange[b].i,
				glowRange[b].b);
			aStep = glowRangeDefToGlowColorStep(
				glowRange[b - 1].i,
				glowRange[b - 1].a,
				glowRange[b].i,
				glowRange[b].a);
		}

		tempGlowColors[a].r = tempGlowColors[a - 1].r + rStep;
		tempGlowColors[a].g = tempGlowColors[a - 1].g + gStep;
		tempGlowColors[a].b = tempGlowColors[a - 1].b + bStep;
		tempGlowColors[a].a = tempGlowColors[a - 1].a + aStep;

		glowColors[a].r = tempGlowColors[a].r;
		glowColors[a].g = tempGlowColors[a].g;
		glowColors[a].b = tempGlowColors[a].b;
		glowColors[a].a = tempGlowColors[a].a;
	}
}

static float
glowRangeDefToGlowColorStep(
	const float i1,
	const float c1,
	const float i2,
	const float c2)
{
	return (c2 - c1) / (i2 - i1);
}

struct Rgba
RgbaBlend(
	const struct Rgba src,
	const struct Rgba dest)
{
	struct Rgba ret;

	ret.r = ((src.r * src.a) + dest.r * (255 - src.a)) >> 8;
	ret.g = ((src.g * src.a) + dest.g * (255 - src.a)) >> 8;
	ret.b = ((src.b * src.a) + dest.b * (255 - src.a)) >> 8;
	ret.a = dest.a;

	return ret;
}

struct Rgba
RgbaFromThermo(const float thermo)
{
	struct Rgba ret = {.r = 0, .g = 0, .b = 0, .a = 0};
	int glowIndex;

	glowIndex = (int)(thermo / 100.0);
	if (glowIndex < GLOW_RANGES) {
		ret = glowColors[glowIndex];
	}

	return ret;
}

#endif /* HAWPS_IMPL */

#endif /* _HAWPS_COLOR_H */
