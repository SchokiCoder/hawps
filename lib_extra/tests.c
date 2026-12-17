/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2024 - 2026  Andy Frank Schoknecht
 */

#define HAWPS_IMPL
#include <assert.h>
#include <hawps_core.h>
#include <hawps_extra.h>
#include <pthread.h>
#include <stdio.h>

#define BLACKLIST_PATH    "blacklist.txt"
#define SLOTS             8
#define TICKRATE          24.0
#define PORT              25565
#define PORT_STR          "25565"
#define WORLD_W           10
#define WORLD_H           10
#define WORLD_TEMPERATURE (273.15 + 20)

struct ThArgsServer {
	bool          *active;
	struct Server *sv;
	struct World  *w;
};

static struct World world;

void*
threadfnSv(void *arg)
{
	struct ThArgsServer *args = arg;
	NSecs                lastTick = 0;
	NSecs                now = 0;

	while (*args->active) {
		now = getNow();
		if (now - lastTick < (NSecs) (NANOS_PER_SEC / TICKRATE)) {
			continue;
		}
		lastTick = now;

		ServerTick(args->sv, now, TICKRATE, args->w, WORLD_TEMPERATURE);
		WorldUpdate(args->w, WORLD_TEMPERATURE);
		WorldSim(args->w);
	}

	return NULL;
}

void
testRgbaBlend(void)
{
	const struct Rgba src = {
		.r = 30,
		.g = 40,
		.b = 50,
		.a = 100,
	};
	const struct Rgba dest = {
		.r = 100,
		.g = 125,
		.b = 75,
		.a = 255,
	};
	const struct Rgba expected = {
		.r = 72,
		.g = 91,
		.b = 64,
		.a = 255,
	};
	struct Rgba res;

	res = RgbaBlend(src, dest);

	assert(expected.r == res.r);
	assert(expected.g == res.g);
	assert(expected.b == res.b);
	assert(expected.a == res.a);
}

void
testHeatGlow(void)
{
	struct Rgba cold;
	struct Rgba draper;
	struct Rgba hot;
	struct Rgba superHot;

	cold = RgbaFromThermo(0.0);
	draper = RgbaFromThermo(800.0);
	hot = RgbaFromThermo(3000.0);
	superHot = RgbaFromThermo(9001.0);

	assert(0 == cold.a);
	assert(draper.a > 0);
	assert(draper.a < 64);
	assert(hot.a > 128);
	assert(hot.a < 256);
	assert(0 == superHot.a);
}

void
testStrtoaddr(void)
{
	struct NetAddr na;

	na = NetAddrFromStr("192.168.0.43");
	assert(strcmp("192.168.0.43", na.host) == 0);
	assert(NULL == na.port);
	NetAddrFree(&na);

	na = NetAddrFromStr("102.16.0.200:25565");
	assert(strcmp("102.16.0.200", na.host) == 0);
	assert(strcmp("25565", na.port) == 0);
	NetAddrFree(&na);

	na = NetAddrFromStr("a00:d993::");
	assert(strcmp("a00:d993::", na.host) == 0);
	assert(NULL == na.port);
	NetAddrFree(&na);

	na = NetAddrFromStr("[a00:d993::]");
	assert(strcmp("a00:d993::", na.host) == 0);
	assert(NULL == na.port);
	NetAddrFree(&na);

	na = NetAddrFromStr("[a00:d993::]:25565");
	assert(strcmp("a00:d993::", na.host) == 0);
	assert(strcmp("25565", na.port) == 0);
	NetAddrFree(&na);

	na = NetAddrFromStr("www.youactuallyhostthis.net");
	assert(strcmp("www.youactuallyhostthis.net", na.host) == 0);
	assert(NULL == na.port);
	NetAddrFree(&na);

	na = NetAddrFromStr("www.youactuallyhostthis.net:420");
	assert(strcmp("www.youactuallyhostthis.net", na.host) == 0);
	assert(strcmp("420", na.port) == 0);
	NetAddrFree(&na);

	na = NetAddrFromStr("]a00:d993::[:25565");
	assert(NULL == na.host);
	assert(NULL == na.port);
	NetAddrFree(&na);
}

void
testNetwork(void)
{
	const enum Mat      bmat = MAT_COAL;
	const enum Mat      smat = MAT_WATER;

	bool                active = true;
	struct Client       cl;
	struct Server       sv;
	pthread_t           thSv = 0;
	struct ThArgsServer thaSv;
	struct World        wCl;
	struct World        wSv;

	memset(&wCl, 0, sizeof(wCl));
	wSv = WorldNew(WORLD_W, WORLD_H);

	assert(
		ServerNew(&sv, BLACKLIST_PATH, SLOTS, PORT, WORLD_W, WORLD_H) ==
		NE_OKAY);

	thaSv.active = &active;
	thaSv.sv = &sv;
	thaSv.w = &wSv;

	assert(pthread_create(&thSv, NULL, threadfnSv, &thaSv) == 0);

	assert(ClientConnect(&cl, "localhost", PORT_STR, &wCl) == NE_OKAY);
	assert(wCl.w == WORLD_W);
	assert(wCl.h == WORLD_H);

	assert(MAT_NONE == wSv.dot[0][WORLD_H - 1]);
	assert(MAT_NONE == wSv.dot[WORLD_W - 1][WORLD_H - 1]);
	assert(MAT_NONE == wSv.dot[WORLD_W / 2 - 2][WORLD_H / 2 - 2]);

	ClientUseBrush(&cl, bmat, WORLD_TEMPERATURE, WORLD_W / 2, WORLD_H / 2, 2);
	ClientUseEraser(&cl, WORLD_W / 2, WORLD_H / 2, 1);
	ClientUseSpawner(&cl, smat, 0, WORLD_H - 2);
	sleep(1);

	assert(MAT_NONE == wSv.dot[WORLD_W / 2][WORLD_H / 2]);
	assert(bmat == wSv.dot[WORLD_W / 2 - 2][WORLD_H / 2 - 2]);
	assert(bmat == wSv.dot[WORLD_W / 2 + 2][WORLD_H / 2 + 2]);
	assert(MAT_NONE == wSv.dot[WORLD_W / 2 - 3][WORLD_H / 2 - 3]);
	assert(MAT_NONE == wSv.dot[WORLD_W / 2 + 3][WORLD_H / 2 + 3]);

	assert(smat == wSv.spawnerMat[0][WORLD_H - 2]);
	assert(smat == wSv.dot[0][WORLD_H - 1]);
	assert(smat == wSv.dot[WORLD_W - 1][WORLD_H - 1]);

	assert(
		WORLD_TEMPERATURE + 1.0 >
		wSv.thermo[WORLD_W / 2 - 2][WORLD_H / 2 - 2]);
	assert(
		WORLD_TEMPERATURE - 1.0 <
		wSv.thermo[WORLD_W / 2 - 2][WORLD_H / 2 - 2]);
	assert(
		WORLD_TEMPERATURE + 1.0 >
		wSv.thermo[WORLD_W / 2 + 2][WORLD_H / 2 + 2]);
	assert(
		WORLD_TEMPERATURE - 1.0 <
		wSv.thermo[WORLD_W / 2 + 2][WORLD_H / 2 + 2]);
	assert(WORLD_TEMPERATURE + 1.0 > wSv.thermo[0][WORLD_H - 1]);
	assert(WORLD_TEMPERATURE - 1.0 < wSv.thermo[0][WORLD_H - 1]);
	assert(WORLD_TEMPERATURE + 1.0 > wSv.thermo[WORLD_W - 1][WORLD_H - 1]);
	assert(WORLD_TEMPERATURE - 1.0 < wSv.thermo[WORLD_W - 1][WORLD_H - 1]);

	ClientUseHeater(&cl, WORLD_TEMPERATURE, WORLD_W / 2, WORLD_H / 2, 2);
	ClientUseCooler(
		&cl,
		WORLD_TEMPERATURE * 2,
		WORLD_W / 2,
		WORLD_H * 1.495,
		WORLD_W / 2);
	sleep(1);

	assert(
		WORLD_TEMPERATURE * 2 + 1.0 >
		wSv.thermo[WORLD_W / 2 - 2][WORLD_H / 2 - 2]);
	assert(
		WORLD_TEMPERATURE * 2 - 1.0 <
		wSv.thermo[WORLD_W / 2 - 2][WORLD_H / 2 - 2]);
	assert(
		WORLD_TEMPERATURE * 2 + 1.0 >
		wSv.thermo[WORLD_W / 2 + 2][WORLD_H / 2 + 2]);
	assert(
		WORLD_TEMPERATURE * 2 - 1.0 <
		wSv.thermo[WORLD_W / 2 + 2][WORLD_H / 2 + 2]);

	assert(WORLD_TEMPERATURE > wSv.thermo[0][WORLD_H - 1]);
	assert(-1.0 < wSv.thermo[0][WORLD_H - 1]);
	assert(1.0 > wSv.thermo[WORLD_W - 1][WORLD_H - 1]);
	assert(-1.0 < wSv.thermo[WORLD_W - 1][WORLD_H - 1]);

	active = false;
	pthread_join(thSv, NULL);

	ClientFree(&cl);
	ServerFree(&sv);
	WorldFree(&wCl);
	WorldFree(&wSv);
}

void
testSockaddrEqual(void)
{
	const char *ip[] = {
		"127.0.0.1",
		"192.168.0.42",
		"192.168.0.49",
	};
	const char *ip6[] = {
		"::1",
		"a00:cd85::",
		"a00:b1e3::",
	};

	struct addrinfo hints;
	size_t i;
	struct addrinfo *res;
	struct sockaddr_storage ss[3];
	struct sockaddr_storage ss6[3];

	memset(&hints, 0, sizeof(hints));
	hints.ai_flags = 0;
	hints.ai_family = AF_UNSPEC;
	hints.ai_socktype = SOCK_DGRAM;
	hints.ai_protocol = 0;
	hints.ai_addrlen = 0;
	hints.ai_addr = NULL;
	hints.ai_canonname = NULL;
	hints.ai_next = NULL;

	for (i = 0; i < ARRLEN(ip); i++) {
		getaddrinfo(ip[i], NULL, &hints, &res);
		memcpy(&ss[i], res->ai_addr, res->ai_addrlen);
		freeaddrinfo(res);
	}
	for (i = 0; i < ARRLEN(ip6); i++) {
		getaddrinfo(ip6[i], NULL, &hints, &res);
		memcpy(&ss6[i], res->ai_addr, res->ai_addrlen);
		freeaddrinfo(res);
	}

	assert(sockaddrEqual(ss[0], ss[0]) == true);
	assert(sockaddrEqual(ss[0], ss[1]) == false);
	assert(sockaddrEqual(ss[0], ss[2]) == false);
	assert(sockaddrEqual(ss[1], ss[2]) == false);

	assert(sockaddrEqual(ss6[0], ss6[0]) == true);
	assert(sockaddrEqual(ss6[0], ss6[1]) == false);
	assert(sockaddrEqual(ss6[0], ss6[2]) == false);
	assert(sockaddrEqual(ss6[1], ss6[2]) == false);

	assert(sockaddrEqual(ss[0], ss6[0]) == false);
	assert(sockaddrEqual(ss[0], ss6[1]) == false);
	assert(sockaddrEqual(ss[0], ss6[2]) == false);
	assert(sockaddrEqual(ss[1], ss6[0]) == false);
	assert(sockaddrEqual(ss[1], ss6[1]) == false);
	assert(sockaddrEqual(ss[1], ss6[2]) == false);
	assert(sockaddrEqual(ss[2], ss6[0]) == false);
	assert(sockaddrEqual(ss[2], ss6[1]) == false);
	assert(sockaddrEqual(ss[2], ss6[2]) == false);
}

int
main(void)
{
	hawpsCoreInit();
	hawpsExtraInit();

	testRgbaBlend();
	testHeatGlow();
	testStrtoaddr();
	testNetwork();
	testSockaddrEqual();

	printf("All tests passed :)\n");
	return 0;
}
