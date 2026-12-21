/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2024 - 2026  Andy Frank Schoknecht
 */

#ifndef _HAWPS_NETWORK_H
#define _HAWPS_NETWORK_H

#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "hawps_runtime.h"

/* Macros
 */

/* Constant defines
 */

#define NET_CLIENT_LIFESIGNALRATE       0.33
#define NET_CLIENT_DISCONNECT_TIME      30     /* seconds */
#define NET_CONNECT_RECV_DELAY          200000 /* micro seconds */
#define NET_IPSTR_SIZE                  INET6_ADDRSTRLEN
#define NET_MAX_CONNECT_RETRIES         4
#define NET_MEDIUM_MSG_SIZE             64     /* enough for type, version info | world info */
#define NET_RETRY_SLEEP_LEN             (5000000 - NET_CONNECT_RECV_DELAY) /* micro seconds */
#define NET_SERVER_HOUSEKEEPRATE        0.2
#define NET_SERVER_SLOT_DEACTIVATE_TIME 30     /* seconds */
#define NET_SERVER_SLOT_DISCONNECT_TIME 20     /* seconds */
#define NET_WORLD_AE_BYTES              8

#define STD_NET_SENDRATE                1.0    /* seconds */

/* Types
 */

struct Client {
	bool             active;
	struct addrinfo *ai;
	struct addrinfo *aip;
	NSecs            lastUpdate;
	char            *port;
	size_t           recvbufSize;
	char            *recvbuf;
	int              sockfd;
	char            *target;
};

enum MessageType {
	MT_NULL,

	/* handshake signals
	 */
	MT_CONNECT,
	MT_CONNECTED,
	MT_INCOMPATIBLE,
	MT_NOSLOTS,

	/* runtime signals
	 */
	MT_REQ_WORLDINFO,
	MT_WORLDINFO,
	MT_SIMINFO,
	MT_THANK_YOU,
	MT_DISCONNECT,

	/* disconnect reasons
	 */
	MT_SHUTDOWN,
	MT_TIMEOUT,
	MT_KICK,
	MT_BAN,

	/* Tells which array is being sent/received.
	 * Those commented out, don't need to exist,
	 * as they can be calculated on client side. */
	MT_WLDARR_DISSOL,
	MT_WLDARR_DOT,
	MT_WLDARR_OXID,
	/* MT_WLDARR_STATE, */
	MT_WLDARR_THERMO,
	/* MT_WLDARR_WEIGHT, */
	MT_WLDARR_SPAWNER,
	MT_WLDARR_SPAWNERMAT,

	/* tool signals
	 */
	MT_TOOL_BRUSH,
	MT_TOOL_SPAWNER,
	MT_TOOL_ERASER,
	MT_TOOL_HEATER,
	MT_TOOL_COOLER,
};

struct MsgSimInfo {
	enum MessageType mt;
	float simrate;
	float worldTemperature;
};

struct MsgToolBrush {
	enum MessageType mt;
	enum Mat         mat;
	float            t;
	uint32_t         x;
	uint32_t         y;
	uint32_t         radius;
};

struct MsgToolCooler {
	enum MessageType mt;
	float            delta;
	uint32_t         x;
	uint32_t         y;
	uint32_t         radius;
};

struct MsgToolEraser {
	enum MessageType mt;
	uint32_t         x;
	uint32_t         y;
	uint32_t         radius;
};

struct MsgToolHeater {
	enum MessageType mt;
	float            delta;
	uint32_t         x;
	uint32_t         y;
	uint32_t         radius;
};

struct MsgToolSpawner {
	enum MessageType mt;
	enum Mat         mat;
	uint32_t         x;
	uint32_t         y;
};

struct MsgWorldInfo {
	enum MessageType mt;
	uint32_t         width;
	uint32_t         height;
};

struct NetAddr {
	size_t  hostSize;
	char   *host;
	size_t  portSize;
	char   *port;
};

enum NetError {
	NE_OKAY,
	NE_CLIENT_DOESNT_EXIST,
	NE_COULDNT_BIND_SOCKET,
	NE_COULDNT_CONNECT_SOCKET,
	NE_COULDNT_DISABLE_IPV6ONLY,
	NE_COULDNT_FIND_IPSTR,
	NE_COULDNT_GET_ADDRINFO,
	NE_COULDNT_GET_SOCKET,
	NE_COULDNT_OPEN_FILE,
	NE_INCOMPATIBLE_VERSIONS,
	NE_IRREGULAR_RESPONSE,
	NE_SERVER_DOESNT_RESPOND,
	NE_SERVER_IS_FULL,
	NE_SERVER_UNREACHABLE,
};

struct Server {
	struct sockaddr_storage  bannedSsRecent;
	NSecs                    lastHousekeep;
	size_t                   sendbufSize;
	char                    *sendbuf;
	float                    sendrate;
	int                      sockfd;

	size_t   bannedIps;
	size_t   bannedIpsSize;
	char   **bannedIp;

	size_t                    clSlots;
	struct sockaddr_storage  *clAddr;
	socklen_t                *clAddrLen;
	bool                     *clConnected;
	char                    **clIp;
	NSecs                    *clLastSeen;
	NSecs                    *clLastUpdate;

	size_t  activeCls;
	size_t *activeCl;
};

/* Constants
 */

/* Global variables
 */

static FILE *netLog = NULL;

/* Function declarations
 */

struct Client
ClientNew(void);

enum NetError
ClientConnect(
	struct Client *c,
	char          *restrict target,
	char          *restrict port,
	struct World  *w);

void
ClientDisconnect(struct Client *c);

void
ClientHandleMessage(
	struct Client  *c,
	float          *simrate,
	struct World   *w,
	float          *worldTemperature);

void
ClientHandleWorldinfo(
	struct Client  *c,
	struct World   *w,
	const int       wldW,
	const int       wldH);

enum NetError
ClientTick(
	struct Client *c,
	const NSecs    now,
	float         *simrate,
	struct World  *w,
	float         *worldTemperature);

void
ClientUseBrush(
	struct Client  *c,
	const enum Mat  m,
	const float     t,
	const int       x,
	const int       y,
	const int       radius);

/* Negative deltas will earn you a ticket to hell.
 */
void
ClientUseCooler(
	struct Client  *c,
	const float     delta,
	const int       x,
	const int       y,
	const int       radius);

void
ClientUseEraser(
	struct Client  *c,
	const int       x,
	const int       y,
	const int       radius);

/* Negative deltas will earn you a ticket to hell.
 */
void
ClientUseHeater(
	struct Client  *c,
	const float     delta,
	const int       x,
	const int       y,
	const int       radius);

void
ClientUseSpawner(
	struct Client  *c,
	const enum Mat  m,
	const int       x,
	const int       y);

void
ClientFree(struct Client *c);

void
NET_logln(
	char *fmt,
	...);

struct NetAddr
NetAddrNew(void);

struct NetAddr
NetAddrFromStr(const char *str);

void
NetAddrFree(struct NetAddr *na);

enum NetError
ServerNew(
	struct Server *s,
	const char    *blacklistFilepath,
	size_t         maxClients,
	const uint16_t port,
	const int      wldW,
	const int      wldH);

void
ServerBanClient(
	struct Server *s,
	const size_t   cid);

void
ServerBanIp(
	struct Server *s,
	const char    *ip);

void
ServerDisconnectClient(
	struct Server          *s,
	const size_t            cid,
	const enum MessageType  reason);

bool
ServerGetClientActive(
	struct Server *s,
	const size_t   cid);

/* @s: Server
 * @addr: addr from a recv call
 * @addrLen: addr length
 *
 * Returns client id or -1 upon failure.
 * Check with if (ret > Server.clSlots).
 */
size_t
ServerGetClientId(
	struct Server                 *s,
	const struct sockaddr_storage  addr);

size_t
ServerGetClientIdByIp(
	struct Server *s,
	const char    *ip);

/* This will include the time needed to process the signals,
 * including delays caused by the tickrate.
 * So it's a real world value, rather than a raw network benchmark.
 *
 * Returns true if a result was written out.
 */
bool
ServerGetClientPing(
	struct Server *s,
	const size_t   cid,
	NSecs         *out);

bool
ServerHandleBanCheck(
	struct Server                 *s,
	const struct sockaddr_storage  ss,
	const socklen_t                ssLen);

void
ServerHandleMessage(
	struct Server                 *s,
	const NSecs                    now,
	const struct sockaddr_storage  recvAddr,
	const socklen_t                recvAddrLen,
	const char                    *recvBuf,
	struct World                  *w);

void
ServerHousekeeping(
	struct Server  *s,
	const NSecs     now);

void
ServerRemoveClient(
	struct Server *s,
	const size_t   cid);

void
ServerSendWorldarr(
	struct Server          *s,
	size_t                  clientId,
	void                   *worldArr,
	const size_t            worldArrSize,
	const enum MessageType  mtWldarr);

void
ServerSetClientActive(
	struct Server *s,
	const size_t   cid,
	const bool     active);

void
ServerShutdown(struct Server *s);

void
ServerTick(
	struct Server  *s,
	const NSecs     now,
	const float     simrate,
	struct World   *w,
	const float     worldTemperature);

enum NetError
ServerUnbanIp(
	struct Server *s,
	const char    *ip);

enum NetError
ServerWriteBlacklist(
	struct Server *s,
	const char    *blacklistFilepath);

void
ServerFree(struct Server *s);

bool
sockaddrEqual(
	const struct sockaddr_storage a,
	const struct sockaddr_storage b);

/* Function definitions
 */

#ifdef HAWPS_IMPL

struct Client
ClientNew(void)
{
	struct Client ret;

	memset(&ret, 0, sizeof(ret));
	ret.sockfd = -1;

	ret.recvbufSize = NET_MEDIUM_MSG_SIZE;
	ret.recvbuf = malloc(ret.recvbufSize);

	return ret;
}

enum NetError
ClientConnect(
	struct Client *c,
	char          *restrict target,
	char          *restrict port,
	struct World  *w)
{
	int                  e;
	struct addrinfo      hints;
	size_t               i;
	size_t               pos;
	char                 recvBuf[NET_MEDIUM_MSG_SIZE] = "\0";
	enum MessageType     recvMt = 0;
	char                 sendBuf[NET_MEDIUM_MSG_SIZE] = "\0";
	enum MessageType     sendMt;
	struct MsgWorldInfo  mwi;

	memset(&hints, 0, sizeof(hints));
	hints.ai_flags = 0;
	hints.ai_family = AF_UNSPEC;
	hints.ai_socktype = SOCK_DGRAM;
	hints.ai_protocol = 0;
	hints.ai_addrlen = 0;
	hints.ai_addr = NULL;
	hints.ai_canonname = NULL;
	hints.ai_next = NULL;

	e = getaddrinfo(target, port, &hints, &c->ai);
	if (e) {
		NET_logln("gai error: %s", gai_strerror(e));
		return NE_COULDNT_GET_ADDRINFO;
	}

	for (c->aip = c->ai; c->aip != NULL; c->aip = c->aip->ai_next) {
		c->sockfd = socket(
			c->aip->ai_family,
			c->aip->ai_socktype,
			c->aip->ai_protocol);
		if (c->sockfd == -1) {
			continue;
		}

		if (connect(c->sockfd, c->aip->ai_addr, c->aip->ai_addrlen) !=
		    0) {
			close(c->sockfd);
			NET_logln("socket connect: %i", errno);
		} else {
			break;
		}
	}

	if (c->aip == NULL) {
		NET_logln("Could not connect socket");
		return NE_COULDNT_CONNECT_SOCKET;
	}

	c->port = port;
	c->target = target;

	for (i = 0; i < NET_MAX_CONNECT_RETRIES; i++) {
		sendMt = MT_CONNECT;
		pos = 0;
		memcpy(&sendBuf[pos], &sendMt, sizeof(sendMt));
		pos += sizeof(sendMt);
		strncpy(&sendBuf[pos], APP_VERSION, NET_MEDIUM_MSG_SIZE - pos);
		send(c->sockfd, sendBuf, NET_MEDIUM_MSG_SIZE, 0);
		usleep(NET_CONNECT_RECV_DELAY);

		if (recv(c->sockfd, &recvMt, sizeof(recvMt), MSG_DONTWAIT) > 0) {
			break;
		}
		usleep(NET_RETRY_SLEEP_LEN);
	}

	if (i >= NET_MAX_CONNECT_RETRIES) {
		NET_logln(
			"Connection failed after %i retries",
			NET_MAX_CONNECT_RETRIES);
		return NE_SERVER_UNREACHABLE;
	}

	switch (recvMt) {
	case MT_CONNECTED:
		NET_logln("Connected");
		sendMt = MT_CONNECTED;
		send(c->sockfd, &sendMt, sizeof(sendMt), 0);
		c->lastUpdate = getNow();
		break;

	case MT_INCOMPATIBLE:
		NET_logln("Server version doesn't match");
		return NE_INCOMPATIBLE_VERSIONS;
		break;

	case MT_NOSLOTS:
		NET_logln("Server has no slots available");
		return NE_SERVER_IS_FULL;
		break;

	default:
		NET_logln("Server did not respond properly");
		return NE_IRREGULAR_RESPONSE;
		break;
	}

	sendMt = MT_REQ_WORLDINFO;
	send(c->sockfd, &sendMt, sizeof(sendMt), 0);
	usleep(NET_CONNECT_RECV_DELAY);

	for (i = 0; i < NET_MAX_CONNECT_RETRIES; i++) {
		while (recv(c->sockfd, &recvBuf, sizeof(recvBuf), MSG_DONTWAIT) >
		       0) {

			recvMt = recvBuf[0];
			if (MT_WORLDINFO == recvMt) {
				break;
			}
		}

		if (MT_WORLDINFO == recvMt) {
			break;
		}
		usleep(NET_RETRY_SLEEP_LEN);
	}
	if (i >= NET_MAX_CONNECT_RETRIES) {
		NET_logln("Server did not respond properly");
		return NE_IRREGULAR_RESPONSE;
	}

	c->active = true;
	mwi = *(struct MsgWorldInfo*) ((void*) recvBuf);
	ClientHandleWorldinfo(c, w, mwi.width, mwi.height);

	return NE_OKAY;
}

void
ClientDisconnect(struct Client *c)
{
	enum MessageType sendMt;

	sendMt = MT_DISCONNECT;
	send(c->sockfd, &sendMt, sizeof(sendMt), 0);

	if (c->ai != NULL) {
		freeaddrinfo(c->ai);
		c->ai = NULL;
		c->aip = NULL;
	}

	if (c->sockfd > -1) {
		close(c->sockfd);
		c->sockfd = -1;
	}

	c->active = false;
}

void
ClientHandleMessage(
	struct Client  *c,
	float          *simrate,
	struct World   *w,
	float          *worldTemperature)
{
	enum MessageType     recvMt = 0;
	size_t               pos;
	size_t               ret = 0;
	struct MsgSimInfo    msi;
	struct MsgWorldInfo  mwi;
	enum MessageType     sendMt = 0;

	recvMt = c->recvbuf[0];
	pos = sizeof(recvMt);

	switch (recvMt) {
	case MT_BAN:
		NET_logln("You got banned from the server"); /* sucks to suck */
		ClientDisconnect(c);
		break;

	case MT_KICK:
		NET_logln("You got kicked from the server"); /* too bad :) */
		ClientDisconnect(c);
		break;

	case MT_SHUTDOWN:
		NET_logln("Server shutting down");
		ClientDisconnect(c);
		break;

	case MT_TIMEOUT:
		NET_logln("Your connection timed out");
		ClientDisconnect(c);
		break;

	case MT_WORLDINFO:
		mwi = *(struct MsgWorldInfo*) ((void*) c->recvbuf);
		ClientHandleWorldinfo(c, w, mwi.width, mwi.height);
		break;

	case MT_SIMINFO:
		sendMt = MT_THANK_YOU;
		send(c->sockfd, &sendMt, sizeof(sendMt), 0);

		msi = *(struct MsgSimInfo*) ((void*) c->recvbuf);
		*simrate = msi.simrate;
		*worldTemperature = msi.worldTemperature;
		break;

	case MT_WLDARR_DISSOL:
		memcpy(
			w->_dissol,
			&c->recvbuf[pos],
			w->w * w->h * sizeof(*w->_dissol));
		break;

	case MT_WLDARR_DOT:
		memcpy(
			w->_dot,
			&c->recvbuf[pos],
			w->w * w->h * sizeof(*w->_dot));
		break;

	case MT_WLDARR_OXID:
		memcpy(
			w->_oxid,
			&c->recvbuf[pos],
			w->w * w->h * sizeof(*w->_oxid));
		break;

	case MT_WLDARR_THERMO:
		memcpy(
			w->_thermo,
			&c->recvbuf[pos],
			w->w * w->h * sizeof(*w->_thermo));
		break;

	case MT_WLDARR_SPAWNER:
		memcpy(
			w->_spawner,
			&c->recvbuf[pos],
			w->w * w->h * sizeof(*w->_spawner));
		break;

	case MT_WLDARR_SPAWNERMAT:
		memcpy(
			w->_spawnerMat,
			&c->recvbuf[pos],
			w->w * w->h * sizeof(*w->_spawnerMat));
		break;

	default:
		break;
	}
}

void
ClientHandleWorldinfo(
	struct Client  *c,
	struct World   *w,
	const int       wldW,
	const int       wldH)
{
	WorldFree(w);
	*w = WorldNew(wldW, wldH);

	c->recvbufSize =
		sizeof(enum MessageType) +
		(NET_WORLD_AE_BYTES * w->w * w->h) +
		1;
	if (c->recvbufSize < NET_MEDIUM_MSG_SIZE) {
		c->recvbufSize = NET_MEDIUM_MSG_SIZE;
	}
	c->recvbuf = realloc(c->recvbuf, c->recvbufSize);
}

enum NetError
ClientTick(
	struct Client *c,
	const NSecs    now,
	float         *simrate,
	struct World  *w,
	float         *worldTemperature)
{
	enum MessageType sendMt;

	if (false == c->active) {
		return NE_SERVER_DOESNT_RESPOND;
	}

	errno = 0;
	while (recv(c->sockfd, c->recvbuf, c->recvbufSize, MSG_DONTWAIT) > 0 &&
	       0 == errno) {
		ClientHandleMessage(c, simrate, w, worldTemperature);
		c->lastUpdate = now;
	}

	if ((now - c->lastUpdate) / NANOS_PER_SEC >=
	    NET_CLIENT_DISCONNECT_TIME) {
		NET_logln("Server stopped responding, disconnecting");
		ClientDisconnect(c);
		return NE_SERVER_DOESNT_RESPOND;
	}

	return NE_OKAY;
}

void
ClientUseBrush(
	struct Client  *c,
	const enum Mat  m,
	const float     t,
	const int       x,
	const int       y,
	const int       radius)
{
	struct MsgToolBrush msg = {
		.mt = MT_TOOL_BRUSH,
		.mat = m,
		.t = t,
		.x = x,
		.y = y,
		.radius = radius,
	};

	send(c->sockfd, &msg, sizeof(msg), 0);
}

void
ClientUseCooler(
	struct Client  *c,
	const float     delta,
	const int       x,
	const int       y,
	const int       radius)
{
	struct MsgToolCooler msg = {
		.mt = MT_TOOL_COOLER,
		.delta = delta,
		.x = x,
		.y = y,
		.radius = radius,
	};

	send(c->sockfd, &msg, sizeof(msg), 0);
}

void
ClientUseEraser(
	struct Client  *c,
	const int       x,
	const int       y,
	const int       radius)
{
	struct MsgToolEraser msg = {
		.mt = MT_TOOL_ERASER,
		.x = x,
		.y = y,
		.radius = radius,
	};

	send(c->sockfd, &msg, sizeof(msg), 0);
}

void
ClientUseHeater(
	struct Client  *c,
	const float     delta,
	const int       x,
	const int       y,
	const int       radius)
{
	struct MsgToolCooler msg = {
		.mt = MT_TOOL_HEATER,
		.delta = delta,
		.x = x,
		.y = y,
		.radius = radius,
	};

	send(c->sockfd, &msg, sizeof(msg), 0);
}

void
ClientUseSpawner(
	struct Client  *c,
	const enum Mat  m,
	const int       x,
	const int       y)
{
	struct MsgToolSpawner msg = {
		.mt = MT_TOOL_SPAWNER,
		.mat = m,
		.x = x,
		.y = y,
	};

	send(c->sockfd, &msg, sizeof(msg), 0);
}

void
ClientFree(struct Client *c)
{
	ClientDisconnect(c);

	if (c->recvbuf != NULL) {
		free(c->recvbuf);
	}

	memset(c, 0, sizeof(*c));
	c->sockfd = -1;
}

void
NET_logln(
	char *fmt,
	...)
{
#ifndef HAWPS_NET_NO_PRINT
	va_list    args;
	struct tm *dt;
	time_t     s;

	s = time(NULL);
	dt = localtime(&s);
	fprintf(
		netLog,
		"[%i-%.2i-%.2i %.2i-%.2i-%.2i] ",
		dt->tm_year + 1900 + 10000,
		dt->tm_mon,
		dt->tm_mday,
		dt->tm_hour,
		dt->tm_min,
		dt->tm_sec);

	va_start(args, fmt);
	vfprintf(netLog, fmt, args);
	va_end(args);

	fputc('\n', netLog);
#endif /* HAWPS_NET_NO_PRINT */
}

struct NetAddr
NetAddrNew(void)
{
	struct NetAddr ret = {
		.hostSize = 0,
		.host = NULL,
		.portSize = 0,
		.port = NULL,
	};

	return ret;
}

struct NetAddr
NetAddrFromStr(const char *str)
{
	const size_t NONE = -1;

	size_t         i = 0;
	size_t         bracket1 = -1;
	size_t         bracket2 = -1;
	bool           dots = false;
	size_t         lastColon = -1;
	struct NetAddr ret;
	size_t         strLen = strlen(str);

	ret = NetAddrNew();

	for (i = strLen; i > 0; i--) {
		if (':' == str[i]) {
			lastColon = i;
			break;
		}
	}
	for (i = strLen; i > 0; i--) {
		if (']' == str[i]) {
			bracket2 = i;
			break;
		}
	}
	for (i = 0; i < strLen; i++) {
		if ('[' == str[i]) {
			bracket1 = i;
			break;
		}
	}
	for (i = 0; i < strLen; i++) {
		if ('.' == str[i]) {
			dots = true;
			break;
		}
	}

	if (true == dots &&
	    NONE == lastColon &&
	    NONE == bracket1 &&
	    NONE == bracket2) {
		/* ipv4 */
		ret.hostSize = strLen + 1;
		ret.host = malloc(ret.hostSize);
		strncpy(ret.host, str, ret.hostSize);
		ret.host[ret.hostSize - 1] = '\0';

		ret.port = NULL;
	} else if (true == dots &&
	           NONE != lastColon &&
	           NONE == bracket1 &&
	           NONE == bracket2) {
		/* ipv4:port */
		ret.hostSize = lastColon + 1;
		ret.host = malloc(ret.hostSize);
		strncpy(ret.host, str, ret.hostSize);
		ret.host[ret.hostSize - 1] = '\0';

		ret.portSize = strLen - lastColon + 1;
		ret.port = malloc(ret.portSize);
		strncpy(ret.port, &str[lastColon + 1], ret.portSize);
		ret.port[ret.portSize - 1] = '\0';
	} else if (false == dots &&
	           NONE == bracket1 &&
	           NONE == bracket2) {
		/* ipv6 */
		ret.hostSize = strLen + 1;
		ret.host = malloc(ret.hostSize);
		strncpy(ret.host, str, ret.hostSize);
		ret.host[ret.hostSize - 1] = '\0';

		ret.port = NULL;
	} else if (false == dots &&
	           NONE != bracket1 &&
	           NONE != bracket2 &&
	           lastColon < bracket2) {
		/* [ipv6] */
		ret.hostSize = bracket2 - bracket1;
		ret.host = malloc(ret.hostSize);
		strncpy(ret.host, &str[bracket1 + 1], ret.hostSize);
		ret.host[ret.hostSize - 1] = '\0';

		ret.port = NULL;
	} else if (false == dots &&
	           NONE != bracket1 &&
	           NONE != bracket2 &&
	           bracket2 < lastColon) {
		/* [ipv6]:port */
		ret.hostSize = bracket2 - bracket1;
		ret.host = malloc(ret.hostSize);
		strncpy(ret.host, &str[bracket1 + 1], ret.hostSize);
		ret.host[ret.hostSize - 1] = '\0';

		ret.portSize = strLen - lastColon + 1;
		ret.port = malloc(ret.portSize);
		strncpy(ret.port, &str[lastColon + 1], ret.portSize);
		ret.port[ret.portSize - 1] = '\0';
	}

	return ret;
}

void
NetAddrFree(struct NetAddr *na)
{
	if (NULL != na->host &&
	    na->hostSize > 0) {
		free(na->host);
	}
	na->hostSize = 0;
	na->host = NULL;

	if (NULL != na->port &&
	    na->portSize > 0) {
		free(na->port);
	}
	na->portSize = 0;
	na->port = NULL;
}

enum NetError
ServerNew(
	struct Server *s,
	const char    *blacklistFilepath,
	size_t         maxClients,
	const uint16_t port,
	const int      wldW,
	const int      wldH)
{
	struct sockaddr_in6 addr = {
		.sin6_family = AF_INET6,
		.sin6_port = htons(port),
		.sin6_addr = in6addr_any,
	};
	char   *blIp = NULL;
	size_t  blIpLen = 0;
	FILE   *f;
	size_t  i;
	char   *iHateYou = NULL;
	int     val = 0;

	memset(s, 0, sizeof(*s));

	errno = 0;
	s->sockfd = socket(AF_INET6, SOCK_DGRAM, 0);
	if (s->sockfd == -1) {
		NET_logln("Couldn't get socket: %i", errno);
		return NE_COULDNT_GET_SOCKET;
	}
	errno = 0;
	if (setsockopt(s->sockfd, IPPROTO_IPV6, IPV6_V6ONLY, &val, sizeof(val))) {
		NET_logln("Couldn't set IPv& only: %i", errno);
		return NE_COULDNT_DISABLE_IPV6ONLY;
	}
	errno = 0;
	if (bind(s->sockfd, (struct sockaddr*) &addr, sizeof(addr))) {
		NET_logln("Couldn't bind: %i", errno);
		return NE_COULDNT_BIND_SOCKET;
	}

	s->bannedIpsSize = 8;
	s->bannedIp = calloc(s->bannedIpsSize, sizeof(char*));

	errno = 0;
	if (NULL != blacklistFilepath) {
		f = fopen(blacklistFilepath, "r");
		if (NULL == f) {
			f = fopen(blacklistFilepath, "w");
			if (NULL == f) {
				close(s->sockfd);
				NET_logln(
					"Couldn't create blacklist: %i",
					errno);
				return NE_COULDNT_OPEN_FILE;
			}
		} else {
			while (getline(&blIp, &blIpLen, f) > -1) {
				iHateYou = strstr(blIp, "\n");
				if (iHateYou) {
					*iHateYou ='\0';
				}

				ServerBanIp(s, blIp);

				free(blIp);
				blIp = NULL;
				blIpLen = 0;
			}
			free(blIp);
		}
		fclose(f);
	}

	s->bannedSsRecent.ss_family = AF_UNSPEC;
	s->sendrate = STD_NET_SENDRATE;
	s->sendbufSize =
		sizeof(enum MessageType) +
		(NET_WORLD_AE_BYTES * wldW * wldH) +
		1;
	if (s->sendbufSize < sizeof(enum MessageType)) {
		s->sendbufSize = sizeof(enum MessageType);
	}
	s->sendbuf = malloc(s->sendbufSize);

	s->clSlots = maxClients;
	s->clAddr = calloc(s->clSlots, sizeof(struct sockaddr_storage));
	s->clAddrLen = calloc(s->clSlots, sizeof(socklen_t));
	s->clConnected = calloc(s->clSlots, sizeof(bool));
	s->clIp = calloc(s->clSlots, sizeof(char*));
	s->clLastSeen = calloc(s->clSlots, sizeof(NSecs));
	s->clLastUpdate = calloc(s->clSlots, sizeof(NSecs));

	for (i = 0; i < s->clSlots; i++) {
		s->clIp[i] = calloc(NET_IPSTR_SIZE, sizeof(char));
	}

	s->activeCl = calloc(s->clSlots, sizeof(size_t));

	return NE_OKAY;
}

void
ServerBanClient(
	struct Server *s,
	const size_t   cid)
{
	if (cid > s->clSlots) {
		return;
	}

	ServerDisconnectClient(s, cid, MT_BAN);
	ServerBanIp(s, s->clIp[cid]);
}

void
ServerBanIp(
	struct Server *s,
	const char    *ip)
{
	size_t i;
	size_t ipLen;

	ipLen = strlen(ip);
	if (0 == ipLen) {
		return;
	}

	if (s->bannedIps + 1 > s->bannedIpsSize) {
		s->bannedIpsSize *= 2;
		s->bannedIp = realloc(
			s->bannedIp,
			s->bannedIpsSize * sizeof(char*));

		for (i = s->bannedIps; i < s->bannedIpsSize; i++) {
			s->bannedIp[i] = NULL;
		}
	}

	s->bannedIp[s->bannedIps] = malloc(ipLen + 1);
	strcpy(s->bannedIp[s->bannedIps], ip);
	s->bannedIp[s->bannedIps][ipLen] = '\0';
	s->bannedIps += 1;
}

void
ServerDisconnectClient(
	struct Server          *s,
	const size_t            cid,
	const enum MessageType  reason)
{
	if (cid > s->clSlots) {
		return;
	}

	sendto(
		s->sockfd,
		&reason,
		sizeof(reason),
		0,
		(struct sockaddr*) &s->clAddr[cid],
		s->clAddrLen[cid]);

	ServerRemoveClient(s, cid);
}

bool
ServerGetClientActive(
	struct Server *s,
	const size_t   cid)
{
	size_t i;

	for (i = 0; i < s->activeCls; i++) {
		if (cid == s->activeCl[i]) {
			return true;
		}
	}

	return false;
}

size_t
ServerGetClientId(
	struct Server                 *s,
	const struct sockaddr_storage  addr)
{
	bool eq;
	size_t i;

	for (i = 0; i < s->clSlots; i++) {
		eq = sockaddrEqual(addr, s->clAddr[i]);
		if (eq == true) {
			return i;
		}
	}

	return -1;
}

size_t
ServerGetClientIdByIp(
	struct Server *s,
	const char    *ip)
{
	size_t i;

	for (i = 0; i < s->clSlots; i++) {
		if (NULL == s->clIp[i]) {
			continue;
		}

		if (strcmp(s->clIp[i], ip) == 0) {
			return i;
		}
	}

	return -1;
}

bool
ServerGetClientPing(
	struct Server *s,
	const size_t   cid,
	NSecs         *out)
{
	if (s->clLastUpdate[cid] > s->clLastSeen[cid]) {
		return false;
	}

	*out = s->clLastSeen[cid] - s->clLastUpdate[cid];
	return true;
}

bool
ServerHandleBanCheck(
	struct Server                 *s,
	const struct sockaddr_storage  ss,
	const socklen_t                ssLen)
{
	size_t            bipLen = 0;
	size_t            i;
	enum MessageType  sendMt;
	char              ssIp[NET_IPSTR_SIZE] = "";
	size_t            ssIpLen = 0;
	size_t            temp;

	if (sockaddrEqual(ss, s->bannedSsRecent)) {
		return true;
	}

	inet_ntop(ss.ss_family, &ss, ssIp, NET_IPSTR_SIZE);
	ssIpLen = strlen(ssIp);

	for (i = 0; i < s->bannedIps; i++) {
		bipLen = strlen(s->bannedIp[i]);
		if (bipLen < ssIpLen) {
			temp = bipLen;
		} else {
			temp = ssIpLen;
		}
		if (strncmp(s->bannedIp[i], ssIp, temp) == 0) {
			sendMt = MT_BAN;
			sendto(
				s->sockfd,
				&sendMt,
				sizeof(sendMt),
				0,
				(struct sockaddr*) &ss,
				ssLen);
			NET_logln("Denied to connect with %s", ssIp);
			return true;
		}
	}

	return false;
}

void
ServerHandleMessage(
	struct Server                 *s,
	const NSecs                    now,
	const struct sockaddr_storage  recvAddr,
	const socklen_t                recvAddrLen,
	const char                    *recvBuf,
	struct World                  *w)
{
	size_t                i;
	char                  ip[NET_IPSTR_SIZE] = "";
	enum MessageType      recvMt = 0;
	char                  sendBuf[NET_MEDIUM_MSG_SIZE];
	enum MessageType      sendMt;
	size_t                temp;
	struct MsgToolBrush   mtb;
	struct MsgToolCooler  mtc;
	struct MsgToolEraser  mte;
	struct MsgToolHeater  mth;
	struct MsgToolSpawner mts;
	struct MsgWorldInfo   mwi;

	if (recvAddr.ss_family != AF_INET &&
	    recvAddr.ss_family != AF_INET6) {
		return;
	}

	recvMt = recvBuf[0];
	switch (recvMt) {
	case MT_CONNECT:
		i = ServerGetClientId(s, recvAddr);

		if (i < s->clSlots) {
			inet_ntop(
				recvAddr.ss_family,
				&recvAddr,
				ip,
				NET_IPSTR_SIZE);
			NET_logln("Invalid signal %i from %s", recvMt, ip);
			return;
		}

		if (ServerHandleBanCheck(s, recvAddr, recvAddrLen)) {
			return;
		}

		if (strcmp(&recvBuf[sizeof(recvMt)], APP_VERSION) != 0) {
			sendMt = MT_INCOMPATIBLE;
			sendto(
				s->sockfd,
				&sendMt,
				sizeof(sendMt),
				0,
				(struct sockaddr*) &recvAddr,
				recvAddrLen);
			NET_logln("Client version doesn't match");
			break;
		}

		for (i = 0; i < s->clSlots; i++) {
			if (s->clConnected[i] == true) {
				continue;
			}

			break;
		}

		if (i >= s->clSlots) {
			sendMt = MT_NOSLOTS;
			sendto(
				s->sockfd,
				&sendMt,
				sizeof(sendMt),
				0,
				(struct sockaddr*) &recvAddr,
				recvAddrLen);
			NET_logln("No more slots for %s", ip);
			return;
		}

		s->clAddr[i] = recvAddr;
		s->clAddrLen[i] = recvAddrLen;
		s->clConnected[i] = true;
		inet_ntop(
			recvAddr.ss_family,
			&recvAddr,
			s->clIp[i],
			NET_IPSTR_SIZE);
		s->clLastSeen[i] = now;

		sendMt = MT_CONNECTED;
		sendto(
			s->sockfd,
			&sendMt,
			sizeof(sendMt),
			0,
			(struct sockaddr*) &recvAddr,
			recvAddrLen);

		break;

	case MT_CONNECTED:
		i = ServerGetClientId(s, recvAddr);
		if (i >= s->clSlots) {
			inet_ntop(
				recvAddr.ss_family,
				&recvAddr,
				ip,
				NET_IPSTR_SIZE);
			NET_logln("Invalid signal %i from %s", recvMt, ip);
			return;
		}

		if (true == ServerGetClientActive(s, i)) {
			return;
		}

		NET_logln("Connection established with %s", s->clIp[i]);

		ServerSetClientActive(s, i, true);
		s->clLastSeen[i] = now;
		break;

	case MT_DISCONNECT:
		i = ServerGetClientId(s, recvAddr);
		if (i >= s->clSlots) {
			inet_ntop(
				recvAddr.ss_family,
				&recvAddr,
				ip,
				NET_IPSTR_SIZE);
			NET_logln("Invalid signal %i from %s", recvMt, ip);
			return;
		}

		NET_logln("Client %s disconnected", s->clIp[i]);
		ServerRemoveClient(s, i);
		break;

	case MT_REQ_WORLDINFO:
		mwi.mt = MT_WORLDINFO;
		mwi.width = w->w;
		mwi.height = w->h;
		sendto(
			s->sockfd,
			&mwi,
			sizeof(mwi),
			0,
			(struct sockaddr*) &recvAddr,
			recvAddrLen);
		break;

	case MT_THANK_YOU:
		i = ServerGetClientId(s, recvAddr);
		if (i >= s->clSlots) {
			inet_ntop(
				recvAddr.ss_family,
				&recvAddr,
				ip,
				NET_IPSTR_SIZE);
			NET_logln("Invalid signal %i from %s", recvMt, ip);
			return;
		}

		s->clLastSeen[i] = now;
		ServerSetClientActive(s, i, true);
		break;

	case MT_TOOL_BRUSH:
		i = ServerGetClientId(s, recvAddr);
		if (i >= s->clSlots) {
			NET_logln("Invalid signal %i from %s", recvMt, ip);
			return;
		}

		mtb = *(struct MsgToolBrush*) ((void*) recvBuf);
		WorldUseBrush(w, mtb.mat, mtb.t, mtb.x, mtb.y, mtb.radius);
		break;

	case MT_TOOL_SPAWNER:
		i = ServerGetClientId(s, recvAddr);
		if (i >= s->clSlots) {
			NET_logln("Invalid signal %i from %s", recvMt, ip);
			return;
		}

		mts = *(struct MsgToolSpawner*) ((void*) recvBuf);
		if ((int) mts.x >= w->w || (int) mts.y >= w->h) {
			return;
		}

		w->spawner[mts.x][mts.y] = true;
		w->spawnerMat[mts.x][mts.y] = mts.mat;
		break;

	case MT_TOOL_ERASER:
		i = ServerGetClientId(s, recvAddr);
		if (i >= s->clSlots) {
			NET_logln("Invalid signal %i from %s", recvMt, ip);
			return;
		}

		mte = *(struct MsgToolEraser*) ((void*) recvBuf);
		WorldUseEraser(w, mte.x, mte.y, mte.radius);
		break;

	case MT_TOOL_HEATER:
		i = ServerGetClientId(s, recvAddr);
		if (i >= s->clSlots) {
			NET_logln("Invalid signal %i from %s", recvMt, ip);
			return;
		}

		mth = *(struct MsgToolHeater*) ((void*) recvBuf);
		WorldUseHeater(w, mth.delta, mth.x, mth.y, mth.radius);
		break;

	case MT_TOOL_COOLER:
		i = ServerGetClientId(s, recvAddr);
		if (i >= s->clSlots) {
			NET_logln("Invalid signal %i from %s", recvMt, ip);
			return;
		}

		mtc = *(struct MsgToolCooler*) ((void*) recvBuf);
		WorldUseCooler(w, mtc.delta, mtc.x, mtc.y, mtc.radius);
		break;

	default:
		// TODO add counter for invalid messages,
		// and disconnect clients that keep sending them
		break;
	}
}

void
ServerHousekeeping(
	struct Server  *s,
	const NSecs     now)
{
	size_t i;

	for (i = 0; i < s->clSlots; i++) {
		if (false == s->clConnected[i]) {
			continue;
		}

		if (true == ServerGetClientActive(s, i)) {
			if ((now - s->clLastSeen[i]) / NANOS_PER_SEC >
			     NET_SERVER_SLOT_DEACTIVATE_TIME) {
				ServerSetClientActive(s, i, false);
				NET_logln(
					"No lifesignal from %s, disconnecting",
					s->clIp[i]);
			}
		} else {
			if ((now - s->clLastSeen[i]) / NANOS_PER_SEC >
			     NET_SERVER_SLOT_DISCONNECT_TIME) {
				ServerDisconnectClient(s, i, MT_TIMEOUT);
			}
		}
	}
}

void
ServerRemoveClient(
	struct Server *s,
	const size_t   cid)
{
	if (cid > s->clSlots) {
		return;
	}

	ServerSetClientActive(s, cid, false);
	memset(&s->clAddr[cid], 0, sizeof(s->clAddr[cid]));
	s->clAddrLen[cid] = 0;
	s->clConnected[cid] = false;
	s->clLastSeen[cid] = 0;
	s->clLastUpdate[cid] = 0;
}

void
ServerSendWorldarr(
	struct Server          *s,
	size_t                  clientId,
	void                   *worldArr,
	const size_t            worldArrSize,
	const enum MessageType  mtWldarr)
{
	size_t len;
	size_t pos;

	pos = 0;
	len = sizeof(mtWldarr);
	memset(s->sendbuf, mtWldarr, len);
	pos += len;
	len = worldArrSize;
	memcpy(&s->sendbuf[pos], worldArr, len);
	pos += len;
	s->sendbuf[pos] = '\0';
	sendto(
		s->sockfd,
		s->sendbuf,
		s->sendbufSize,
		0,
		(struct sockaddr*) &s->clAddr[clientId],
		s->clAddrLen[clientId]);
}

void
ServerSetClientActive(
	struct Server *s,
	const size_t   cid,
	const bool     active)
{
	size_t i;
	bool isActive;

	isActive = ServerGetClientActive(s, cid);

	if (active == isActive) {
		return;
	}

	if (active == true) {
		/* no bounds check needed */
		s->activeCl[s->activeCls] = cid;
		s->activeCls++;
	} else {
		for (i = 0; i < s->activeCls; i++) {
			if (cid != s->activeCl[i]) {
				continue;
			}

			break;
		}

		for ( ; i < s->activeCls - 1; i++) {
			s->activeCl[i] = s->activeCl[i + 1];
		}
		s->activeCls--;
	}
}

void
ServerShutdown(struct Server *s)
{
	const enum MessageType dcReason = MT_SHUTDOWN;

	size_t i;

	for (i = 0; i < s->clSlots; i++) {
		ServerDisconnectClient(s, i, dcReason);
	}
}

void
ServerTick(
	struct Server  *s,
	const NSecs     now,
	const float     simrate,
	struct World   *w,
	const float     worldTemperature)
{
	size_t                  i;
	struct MsgSimInfo       msi = {
		.mt = MT_SIMINFO,
		.simrate = simrate,
		.worldTemperature = worldTemperature,
	};
	struct sockaddr_storage recvAddr;
	socklen_t               recvAddrLen = sizeof(recvAddr);
	char                    recvBuf[NET_MEDIUM_MSG_SIZE];

	for (i = 0; i < s->activeCls; i++) {
		if (now - s->clLastUpdate[s->activeCl[i]] <
		    (NSecs) (NANOS_PER_SEC / s->sendrate)) {
			continue;
		}

		s->clLastUpdate[s->activeCl[i]] = now;

		sendto(
			s->sockfd,
			&msi,
			sizeof(msi),
			0,
			(struct sockaddr*) &s->clAddr[i],
			s->clAddrLen[i]);
		ServerSendWorldarr(
			s,
			s->activeCl[i],
			w->_dissol,
			w->w * w->h * sizeof(*w->_dissol),
			MT_WLDARR_DISSOL);
		ServerSendWorldarr(
			s,
			s->activeCl[i],
			w->_dot,
			w->w * w->h * sizeof(*w->_dot),
			MT_WLDARR_DOT);
		ServerSendWorldarr(
			s,
			s->activeCl[i],
			w->_oxid,
			w->w * w->h * sizeof(*w->_oxid),
			MT_WLDARR_OXID);
		ServerSendWorldarr(
			s,
			s->activeCl[i],
			w->_thermo,
			w->w * w->h * sizeof(*w->_thermo),
			MT_WLDARR_THERMO);
		ServerSendWorldarr(
			s,
			s->activeCl[i],
			w->_spawner,
			w->w * w->h * sizeof(*w->_spawner),
			MT_WLDARR_SPAWNER);
		ServerSendWorldarr(
			s,
			s->activeCl[i],
			w->_spawnerMat,
			w->w * w->h * sizeof(*w->_spawnerMat),
			MT_WLDARR_SPAWNERMAT);
	}

	errno = 0;
	while (recvfrom(s->sockfd, &recvBuf, NET_MEDIUM_MSG_SIZE, MSG_DONTWAIT,
	                (struct sockaddr*) &recvAddr, &recvAddrLen) > 0 &&
	       0 == errno) {
		ServerHandleMessage(s, now, recvAddr, recvAddrLen, recvBuf, w);
	}

	if (now - s->lastHousekeep >=
	    (NSecs) (NANOS_PER_SEC / NET_SERVER_HOUSEKEEPRATE)) {
		s->lastHousekeep = now;
		ServerHousekeeping(s, now);
	}
}

enum NetError
ServerUnbanIp(
	struct Server *s,
	const char    *ip)
{
	size_t i;

	s->bannedSsRecent.ss_family = AF_UNSPEC;

	for (i = 0; i < s->bannedIps; i++) {
		if (strcmp(s->bannedIp[i], ip) != 0) {
			continue;
		}

		free(s->bannedIp[i]);
		break;
	}
	if (i >= s->bannedIps) {
		return NE_COULDNT_FIND_IPSTR;
	}

	for ( ; i < s->bannedIps - 1; i++) {
		s->bannedIp[i] = s->bannedIp[i + 1];
	}
	s->bannedIps -= 1;
	return NE_OKAY;
}

enum NetError
ServerWriteBlacklist(
	struct Server *s,
	const char    *blacklistFilepath)
{
	FILE *f;
	size_t i;

	f = fopen(blacklistFilepath, "w");
	if (NULL == f) {
		NET_logln("Couldn't write blacklist: %i", errno);
		return NE_COULDNT_OPEN_FILE;
	}

	for (i = 0; i < s->bannedIps; i++) {
		fprintf(f, "%s\n", s->bannedIp[i]);
	}
	fclose(f);

	return NE_OKAY;
}

void
ServerFree(struct Server *s)
{
	size_t i;

	if (s->sendbuf != NULL) {
		free(s->sendbuf);
		s->sendbuf = NULL;
	}
	if (s->bannedIp != NULL) {
		for (i = 0; i < s->bannedIps; i++) {
			free(s->bannedIp[i]);
		}
		free(s->bannedIp);
		s->bannedIp = NULL;
	}

	if (s->clAddr != NULL) {
		free(s->clAddr);
		s->clAddr = NULL;
	}
	if (s->clAddrLen != NULL) {
		free(s->clAddrLen);
		s->clAddrLen = NULL;
	}
	if (s->clConnected != NULL) {
		free(s->clConnected);
		s->clConnected = NULL;
	}
	if (s->clIp != NULL) {
		for (i = 0; i < s->clSlots; i++) {
			free(s->clIp[i]);
		}
		free(s->clIp);
		s->clIp = NULL;
	}
	if (s->clLastSeen != NULL) {
		free(s->clLastSeen);
		s->clLastSeen = NULL;
	}
	if (s->clLastUpdate != NULL) {
		free(s->clLastUpdate);
		s->clLastUpdate = NULL;
	}

	if (s->activeCl != NULL) {
		free(s->activeCl);
		s->activeCl = NULL;
	}

	close(s->sockfd);
	s->sockfd = -1;

	memset(s, 0, sizeof(*s));
}

bool
sockaddrEqual(
	const struct sockaddr_storage a,
	const struct sockaddr_storage b)
{
	const struct sockaddr_in *asi;
	const struct sockaddr_in *bsi;
	const struct sockaddr_in6 *asi6;
	const struct sockaddr_in6 *bsi6;

	int cmp = 0;

	if (a.ss_family != b.ss_family) {
		return false;
	}

	switch (a.ss_family) {
	case AF_INET:
		asi = (struct sockaddr_in*) &a;
		bsi = (struct sockaddr_in*) &b;
		if (asi->sin_addr.s_addr == bsi->sin_addr.s_addr) {
			return true;
		}
		break;

	case AF_INET6:
		asi6 = (struct sockaddr_in6*) &a;
		bsi6 = (struct sockaddr_in6*) &b;
		cmp = memcmp(
			&asi6->sin6_addr,
			&bsi6->sin6_addr,
			sizeof(asi6->sin6_addr));
		if (0 == cmp) {
			return true;
		}
		break;
	}
	return false;
}

#endif /* HAWPS_IMPL */

#endif /* _HAWPS_NETWORK_H */
