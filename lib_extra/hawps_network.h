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
#define NET_CLIENT_DISCONNECT_TIME      30   /* seconds */
#define NET_CONNECT_RECV_DELAY          1    /* seconds */
#define NET_IPSTR_LEN                   INET6_ADDRSTRLEN
#define NET_MAX_CONNECT_RETRIES         4
#define NET_MEDIUM_MSG_SIZE             64   /* enough for type, version info | world info */
#define NET_RETRY_SLEEP_LEN             5    /* seconds */
#define NET_SERVER_HOUSEKEEPRATE        0.2
#define NET_SERVER_SLOT_DEACTIVATE_TIME 30   /* seconds */
#define NET_SERVER_SLOT_DISCONNECT_TIME 20   /* seconds */
#define NET_WORLD_AE_BYTES              8

#define STD_NET_SENDRATE                1.0  /* seconds */

/* Types
 */

struct Client {
	bool             active;
	struct addrinfo *ai;
	struct addrinfo *aip;
	NSecs            last_lifesignal;
	NSecs            last_update;
	char            *port;
	size_t           recvbuf_size;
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
	MT_STILL_ALIVE,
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

	/* tool signals
	 */
	MT_TOOL_BRUSH,
	MT_TOOL_SPAWNER,
	MT_TOOL_ERASER,
	MT_TOOL_HEATER,
	MT_TOOL_COOLER,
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
	size_t  host_size;
	char   *host;
	size_t  port_size;
	char   *port;
};

enum NetError {
	NE_OKAY,
	NE_CLIENT_DOESNT_EXIST,
	NE_COULDNT_BIND_SOCKET,
	NE_COULDNT_CONNECT_SOCKET,
	NE_COULDNT_DISABLE_IPV6ONLY,
	NE_COULDNT_GET_ADDRINFO,
	NE_COULDNT_GET_SOCKET,
	NE_INCOMPATIBLE_VERSIONS,
	NE_IRREGULAR_RESPONSE,
	NE_SERVER_DOESNT_RESPOND,
	NE_SERVER_IS_FULL,
	NE_SERVER_UNREACHABLE,
};

struct Server {
	NSecs            last_housekeep;
	size_t           sendbuf_size;
	char            *sendbuf;
	float            sendrate;
	int              sockfd;

	size_t   banned_ips;
	size_t   banned_ipssize;
	char   **banned_ip;

	size_t           cl_slots;
	struct sockaddr *cl_addr;
	socklen_t       *cl_addr_len;
	bool            *cl_connected;
	char           **cl_ip;
	NSecs           *cl_last_seen;
	NSecs           *cl_last_update;

	size_t           active_cls;
	size_t          *active_cl;
};

/* Constants
 */

/* Global variables
 */

static FILE *net_log = NULL;

/* Function declarations
 */

struct Client
Client_new(void);

enum NetError
Client_connect(struct Client *c,
               char          *restrict target,
               char          *restrict port,
               struct World  *w);

void
Client_disconnect(struct Client *c);

void
Client_handle_message(struct Client  *c,
                      struct World   *w);

void
Client_handle_worldinfo(struct Client  *c,
                        struct World   *w,
                        const int       wld_w,
                        const int       wld_h);

enum NetError
Client_tick(struct Client *c,
            const NSecs    now,
            struct World  *w);

void
Client_use_brush(struct Client  *c,
                 const enum Mat  m,
                 const float     t,
                 const int       x,
                 const int       y,
                 const int       radius);

/* Negative deltas will earn you a ticket to hell.
 */
void
Client_use_cooler(struct Client  *c,
                  const float     delta,
                  const int       x,
                  const int       y,
                  const int       radius);

void
Client_use_eraser(struct Client  *c,
                  const int       x,
                  const int       y,
                  const int       radius);

/* Negative deltas will earn you a ticket to hell.
 */
void
Client_use_heater(struct Client  *c,
                  const float     delta,
                  const int       x,
                  const int       y,
                  const int       radius);

void
Client_use_spawner(struct Client  *c,
                   const enum Mat  m,
                   const int       x,
                   const int       y);

void
Client_free(struct Client *c);

void
NET_logln(char *fmt,
          ...);

struct NetAddr
NetAddr_new(void);

struct NetAddr
NetAddr_from_str(const char *str);

void
NetAddr_free(struct NetAddr *na);

enum NetError
Server_new(struct Server *s,
           size_t         max_clients,
           const uint16_t port,
           const int      wld_w,
           const int      wld_h);

void
Server_ban_client(struct Server *s,
                  const size_t   cid);

void
Server_ban_ip(struct Server *s,
              const char    *ip);

void
Server_disconnect_client(struct Server          *s,
                         const size_t            cid,
                         const enum MessageType  reason);

bool
Server_get_client_active(struct Server *s,
                         const size_t   cid);

/* @s: Server
 * @addr: addr from a recv call
 * @addr_len: addr length
 *
 * Returns client id or -1 upon failure.
 * Check with if (ret > Server.cl_slots).
 */
size_t
Server_get_client_id(struct Server         *s,
                     const struct sockaddr  addr,
                     const socklen_t        addr_len);

size_t
Server_get_client_id_by_ip(struct Server *s,
                           const char    *ip);

void
Server_handle_message(struct Server         *s,
                      const NSecs            now,
                      const struct sockaddr  recv_addr,
                      const socklen_t        recv_addr_len,
                      const char            *recv_buf,
                      struct World          *w);

void
Server_housekeeping(struct Server  *s,
                    const NSecs     now);

void
Server_remove_client(struct Server *s,
                     const size_t   cid);

void
Server_send_worldarr(struct Server          *s,
                     size_t                  client_id,
                     void                   *world_arr,
                     const size_t            world_arr_size,
                     const enum MessageType  mt_wldarr);

void
Server_set_client_active(struct Server *s,
                         const size_t   cid,
                         const bool     active);

void
Server_tick(struct Server  *s,
            const NSecs     now,
            struct World   *w);

void
Server_unban_ip(struct Server *s,
                const char    *ip);

void
Server_free(struct Server *s);

bool
sockaddr_equal(const struct sockaddr a,
               const socklen_t       a_len,
               const struct sockaddr b,
               const socklen_t       b_len);

/* Function definitions
 */

#ifdef HAWPS_IMPL

struct Client
Client_new(void)
{
	struct Client ret;

	memset(&ret, 0, sizeof(ret));
	ret.sockfd = -1;

	ret.recvbuf_size = NET_MEDIUM_MSG_SIZE;
	ret.recvbuf = malloc(ret.recvbuf_size);

	return ret;
}

enum NetError
Client_connect(struct Client *c,
               char          *restrict target,
               char          *restrict port,
               struct World  *w)
{
	int                  e;
	struct addrinfo      hints;
	size_t               i;
	size_t               pos;
	char                 recv_buf[NET_MEDIUM_MSG_SIZE] = "\0";
	enum MessageType     recv_mt = 0;
	char                 send_buf[NET_MEDIUM_MSG_SIZE] = "\0";
	enum MessageType     send_mt;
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
		NET_logln("%s", gai_strerror(e));
		return NE_COULDNT_GET_ADDRINFO;
	}

	for (c->aip = c->ai; c->aip != NULL; c->aip = c->aip->ai_next) {
		c->sockfd = socket(c->aip->ai_family,
		                   c->aip->ai_socktype,
		                   c->aip->ai_protocol);
		if (c->sockfd == -1) {
			continue;
		}

		if (connect(c->sockfd,
		            c->aip->ai_addr,
		            c->aip->ai_addrlen) != 0) {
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
		send_mt = MT_CONNECT;
		pos = 0;
		memcpy(&send_buf[pos], &send_mt, sizeof(send_mt));
		pos += sizeof(send_mt);
		strncpy(&send_buf[pos], APP_VERSION, NET_MEDIUM_MSG_SIZE - pos);
		send(c->sockfd, send_buf, NET_MEDIUM_MSG_SIZE, 0);
		sleep(NET_CONNECT_RECV_DELAY);

		if (recv(c->sockfd, &recv_mt, sizeof(recv_mt), MSG_DONTWAIT) > 0) {
			break;
		}
		sleep(NET_RETRY_SLEEP_LEN);
	}

	if (i >= NET_MAX_CONNECT_RETRIES) {
		NET_logln("Connection failed after %i retries",
		          NET_MAX_CONNECT_RETRIES);
		return NE_SERVER_UNREACHABLE;
	}

	switch (recv_mt) {
	case MT_CONNECTED:
		NET_logln("Connected");
		send_mt = MT_CONNECTED;
		send(c->sockfd, &send_mt, sizeof(send_mt), 0);
		c->last_update = get_now();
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

	send_mt = MT_REQ_WORLDINFO;
	send(c->sockfd, &send_mt, sizeof(send_mt), 0);
	sleep(NET_CONNECT_RECV_DELAY);

	for (i = 0; i < NET_MAX_CONNECT_RETRIES; i++) {
		while (recv(c->sockfd,
		            &recv_buf,
		            sizeof(recv_buf),
		            MSG_DONTWAIT) > 0) {

			recv_mt = recv_buf[0];
			if (MT_WORLDINFO == recv_mt) {
				break;
			}
		}

		if (MT_WORLDINFO == recv_mt) {
			break;
		}
		sleep(NET_RETRY_SLEEP_LEN);
	}
	if (i >= NET_MAX_CONNECT_RETRIES) {
		NET_logln("Server did not respond properly");
		return NE_IRREGULAR_RESPONSE;
	}

	c->active = true;
	mwi = *(struct MsgWorldInfo*) ((void*) recv_buf);
	Client_handle_worldinfo(c, w, mwi.width, mwi.height);

	return NE_OKAY;
}

void
Client_disconnect(struct Client *c)
{
	enum MessageType send_mt;

	send_mt = MT_DISCONNECT;
	send(c->sockfd, &send_mt, sizeof(send_mt), 0);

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
Client_handle_message(struct Client  *c,
                      struct World   *w)
{
	enum MessageType     recv_mt = 0;
	size_t               pos;
	size_t               ret = 0;
	struct MsgWorldInfo  mwi;

	recv_mt = c->recvbuf[0];
	pos = sizeof(recv_mt);

	switch (recv_mt) {
	case MT_BAN:
		NET_logln("You got banned from the server"); /* sucks to suck */
		Client_disconnect(c);
		break;

	case MT_KICK:
		NET_logln("You got kicked from the server"); /* too bad :) */
		Client_disconnect(c);
		break;

	case MT_SHUTDOWN:
		NET_logln("Server shutting down");
		Client_disconnect(c);
		break;

	case MT_TIMEOUT:
		NET_logln("Your connection timed out");
		Client_disconnect(c);
		break;

	case MT_WORLDINFO:
		mwi = *(struct MsgWorldInfo*) ((void*) c->recvbuf);
		Client_handle_worldinfo(c, w, mwi.width, mwi.height);
		break;

	case MT_WLDARR_DISSOL:
		memcpy(w->_dissol,
		       &c->recvbuf[pos],
		       w->w * w->h * sizeof(*w->_dissol));
		break;

	case MT_WLDARR_DOT:
		memcpy(w->_dot,
		       &c->recvbuf[pos],
		       w->w * w->h * sizeof(*w->_dot));
		break;

	case MT_WLDARR_OXID:
		memcpy(w->_oxid,
		       &c->recvbuf[pos],
		       w->w * w->h * sizeof(*w->_oxid));
		break;

	case MT_WLDARR_THERMO:
		memcpy(w->_thermo,
		       &c->recvbuf[pos],
		       w->w * w->h * sizeof(*w->_thermo));
		break;

	default:
		break;
	}
}

void
Client_handle_worldinfo(struct Client  *c,
                        struct World   *w,
                        const int       wld_w,
                        const int       wld_h)
{
	World_free(w);
	*w = World_new(wld_w, wld_h);

	c->recvbuf_size = sizeof(enum MessageType) +
		          (NET_WORLD_AE_BYTES * w->w * w->h) +
		          1;
	if (c->recvbuf_size < NET_MEDIUM_MSG_SIZE) {
		c->recvbuf_size = NET_MEDIUM_MSG_SIZE;
	}
	c->recvbuf = realloc(c->recvbuf, c->recvbuf_size);
}

enum NetError
Client_tick(struct Client *c,
            const NSecs    now,
            struct World  *w)
{
	enum MessageType send_mt;

	if (false == c->active) {
		return NE_SERVER_DOESNT_RESPOND;
	}

	errno = 0;
	while (recv(c->sockfd, c->recvbuf, c->recvbuf_size, MSG_DONTWAIT) > 0 &&
	       0 == errno) {
		Client_handle_message(c, w);
		c->last_update = now;
	}

	if (now - c->last_lifesignal >=
	    (NSecs) (NANOS_PER_SEC / NET_CLIENT_LIFESIGNALRATE)) {
		c->last_lifesignal = now;

		send_mt = MT_STILL_ALIVE;
		send(c->sockfd, &send_mt, sizeof(send_mt), 0);
	}

	if ((now - c->last_update) / NANOS_PER_SEC >=
	    NET_CLIENT_DISCONNECT_TIME) {
		NET_logln("Server stopped responding, disconnecting");
		Client_disconnect(c);
		return NE_SERVER_DOESNT_RESPOND;
	}

	return NE_OKAY;
}

void
Client_use_brush(struct Client  *c,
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
Client_use_cooler(struct Client  *c,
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
Client_use_eraser(struct Client  *c,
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
Client_use_heater(struct Client  *c,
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
Client_use_spawner(struct Client  *c,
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
Client_free(struct Client *c)
{
	Client_disconnect(c);

	if (c->recvbuf != NULL) {
		free(c->recvbuf);
	}

	memset(c, 0, sizeof(*c));
	c->sockfd = -1;
}

void
NET_logln(char *fmt,
          ...)
{
#ifndef HAWPS_NET_NO_PRINT
	va_list    args;
	struct tm *dt;
	time_t     s;

	s = time(NULL);
	dt = localtime(&s);
	fprintf(net_log,
	        "[%i-%.2i-%.2i %.2i-%.2i-%.2i] ",
	        dt->tm_year + 1900 + 10000,
	        dt->tm_mon,
	        dt->tm_mday,
	        dt->tm_hour,
	        dt->tm_min,
	        dt->tm_sec);

	va_start(args, fmt);
	vfprintf(net_log, fmt, args);
	va_end(args);

	fputc('\n', net_log);
#endif /* HAWPS_NET_NO_PRINT */
}

struct NetAddr
NetAddr_new(void)
{
	struct NetAddr ret = {
		.host_size = 0,
		.host = NULL,
		.port_size = 0,
		.port = NULL,
	};

	return ret;
}

struct NetAddr
NetAddr_from_str(const char *str)
{
	const size_t NONE = -1;

	size_t         i = 0;
	size_t         bracket1 = -1;
	size_t         bracket2 = -1;
	bool           dots = false;
	size_t         last_colon = -1;
	struct NetAddr ret;
	size_t         str_len = strlen(str);

	ret = NetAddr_new();

	for (i = str_len; i > 0; i--) {
		if (':' == str[i]) {
			last_colon = i;
			break;
		}
	}
	for (i = str_len; i > 0; i--) {
		if (']' == str[i]) {
			bracket2 = i;
			break;
		}
	}
	for (i = 0; i < str_len; i++) {
		if ('[' == str[i]) {
			bracket1 = i;
			break;
		}
	}
	for (i = 0; i < str_len; i++) {
		if ('.' == str[i]) {
			dots = true;
			break;
		}
	}

	if (true == dots &&
	    NONE == last_colon &&
	    NONE == bracket1 &&
	    NONE == bracket2) {
		/* ipv4 */
		ret.host_size = str_len + 1;
		ret.host = malloc(ret.host_size);
		strncpy(ret.host, str, ret.host_size);
		ret.host[ret.host_size - 1] = '\0';

		ret.port = NULL;
	} else if (true == dots &&
	           NONE != last_colon &&
	           NONE == bracket1 &&
	           NONE == bracket2) {
		/* ipv4:port */
		ret.host_size = last_colon + 1;
		ret.host = malloc(ret.host_size);
		strncpy(ret.host, str, ret.host_size);
		ret.host[ret.host_size - 1] = '\0';

		ret.port_size = str_len - last_colon + 1;
		ret.port = malloc(ret.port_size);
		strncpy(ret.port, &str[last_colon + 1], ret.port_size);
		ret.port[ret.port_size - 1] = '\0';
	} else if (false == dots &&
	           NONE == bracket1 &&
	           NONE == bracket2) {
		/* ipv6 */
		ret.host_size = str_len + 1;
		ret.host = malloc(ret.host_size);
		strncpy(ret.host, str, ret.host_size);
		ret.host[ret.host_size - 1] = '\0';

		ret.port = NULL;
	} else if (false == dots &&
	           NONE != bracket1 &&
	           NONE != bracket2 &&
	           last_colon < bracket2) {
		/* [ipv6] */
		ret.host_size = bracket2 - bracket1;
		ret.host = malloc(ret.host_size);
		strncpy(ret.host, &str[bracket1 + 1], ret.host_size);
		ret.host[ret.host_size - 1] = '\0';

		ret.port = NULL;
	} else if (false == dots &&
	           NONE != bracket1 &&
	           NONE != bracket2 &&
	           bracket2 < last_colon) {
		/* [ipv6]:port */
		ret.host_size = bracket2 - bracket1;
		ret.host = malloc(ret.host_size);
		strncpy(ret.host, &str[bracket1 + 1], ret.host_size);
		ret.host[ret.host_size - 1] = '\0';

		ret.port_size = str_len - last_colon + 1;
		ret.port = malloc(ret.port_size);
		strncpy(ret.port, &str[last_colon + 1], ret.port_size);
		ret.port[ret.port_size - 1] = '\0';
	}

	return ret;
}

void
NetAddr_free(struct NetAddr *na)
{
	if (NULL != na->host &&
	    na->host_size > 0) {
		free(na->host);
	}
	na->host_size = 0;
	na->host = NULL;

	if (NULL != na->port &&
	    na->port_size > 0) {
		free(na->port);
	}
	na->port_size = 0;
	na->port = NULL;
}

enum NetError
Server_new(struct Server *s,
           size_t         max_clients,
           const uint16_t port,
           const int      wld_w,
           const int      wld_h)
{
	struct sockaddr_in6 addr = {
		.sin6_family = AF_INET6,
		.sin6_port = htons(port),
		.sin6_addr = in6addr_any,
	};
	size_t i;
	int val = 0;

	memset(s, 0, sizeof(*s));

	s->sockfd = socket(AF_INET6, SOCK_DGRAM, 0);
	if (s->sockfd == -1) {
		NET_logln("Couldn't get socket: %i", errno);
		return NE_COULDNT_GET_SOCKET;
	}
	if (setsockopt(s->sockfd, IPPROTO_IPV6, IPV6_V6ONLY, &val, sizeof(val))) {
		NET_logln("Couldn't set IPv& only: %i", errno);
		return NE_COULDNT_DISABLE_IPV6ONLY;
	}
	if (bind(s->sockfd, (struct sockaddr*) &addr, sizeof(addr))) {
		NET_logln("Couldn't bind: %i", errno);
		return NE_COULDNT_BIND_SOCKET;
	}

	s->sendrate = STD_NET_SENDRATE;
	s->sendbuf_size = sizeof(enum MessageType) +
	                  (NET_WORLD_AE_BYTES * wld_w * wld_h) +
	                  1;
	if (s->sendbuf_size < sizeof(enum MessageType)) {
		s->sendbuf_size = sizeof(enum MessageType);
	}
	s->sendbuf = malloc(s->sendbuf_size);

	s->banned_ipssize = 8;
	s->banned_ip = calloc(s->banned_ipssize, sizeof(char*));

	s->cl_slots = max_clients;
	s->cl_addr = calloc(s->cl_slots, sizeof(struct sockaddr));
	s->cl_addr_len = calloc(s->cl_slots, sizeof(socklen_t));
	s->cl_connected = calloc(s->cl_slots, sizeof(bool));
	s->cl_ip = calloc(s->cl_slots, sizeof(char*));
	s->cl_last_seen = calloc(s->cl_slots, sizeof(NSecs));
	s->cl_last_update = calloc(s->cl_slots, sizeof(NSecs));

	for (i = 0; i < s->cl_slots; i++) {
		s->cl_ip[i] = calloc(NET_IPSTR_LEN, sizeof(char));
	}

	s->active_cl = calloc(s->cl_slots, sizeof(size_t));

	return NE_OKAY;
}

void
Server_ban_client(struct Server *s,
                  const size_t   cid)
{
	if (cid > s->cl_slots) {
		return;
	}

	Server_disconnect_client(s, cid, MT_BAN);
	Server_ban_ip(s, s->cl_ip[cid]);
}

void
Server_ban_ip(struct Server *s,
              const char    *ip)
{
	size_t i;
	size_t ip_len;

	if (s->banned_ips + 1 > s->banned_ipssize) {
		s->banned_ipssize *= 2;
		s->banned_ip = realloc(s->banned_ip,
		                       s->banned_ipssize * sizeof(char*));

		for (i = s->banned_ips; i < s->banned_ipssize; i++) {
			s->banned_ip[i] = NULL;
		}
	}

	ip_len = strlen(ip);
	s->banned_ip[s->banned_ips] = malloc(ip_len + 1);
	strcpy(s->banned_ip[s->banned_ips], ip);
	s->banned_ip[s->banned_ips][ip_len] = '\0';
	s->banned_ips += 1;
}

void
Server_disconnect_client(struct Server          *s,
                         const size_t            cid,
                         const enum MessageType  reason)
{
	if (cid > s->cl_slots) {
		return;
	}

	sendto(s->sockfd, &reason, sizeof(reason), 0,
	       &s->cl_addr[cid], s->cl_addr_len[cid]);

	Server_remove_client(s, cid);
}

bool
Server_get_client_active(struct Server *s,
                         const size_t   cid)
{
	size_t i;

	for (i = 0; i < s->active_cls; i++) {
		if (cid == s->active_cl[i]) {
			return true;
		}
	}

	return false;
}

size_t
Server_get_client_id(struct Server         *s,
                     const struct sockaddr  addr,
                     const socklen_t        addr_len)
{
	size_t i;

	for (i = 0; i < s->cl_slots; i++) {
		if (sockaddr_equal(addr, addr_len,
		                   s->cl_addr[i], s->cl_addr_len[i]) == true) {
			return i;
		}
	}

	return -1;
}

size_t
Server_get_client_id_by_ip(struct Server *s,
                           const char    *ip)
{
	size_t i;

	for (i = 0; i < s->cl_slots; i++) {
		if (NULL == s->cl_ip[i]) {
			continue;
		}

		if (strcmp(s->cl_ip[i], ip) == 0) {
			return i;
		}
	}

	return -1;
}

void
Server_handle_message(struct Server         *s,
                      const NSecs            now,
                      const struct sockaddr  recv_addr,
                      const socklen_t        recv_addr_len,
                      const char            *recv_buf,
                      struct World          *w)
{
	size_t                i;
	char                  ip[NET_IPSTR_LEN];
	enum MessageType      recv_mt = 0;
	char                  send_buf[NET_MEDIUM_MSG_SIZE];
	enum MessageType      send_mt;
	struct MsgToolBrush   mtb;
	struct MsgToolCooler  mtc;
	struct MsgToolEraser  mte;
	struct MsgToolHeater  mth;
	struct MsgToolSpawner mts;
	struct MsgWorldInfo   mwi;

	if (recv_addr.sa_family != AF_INET &&
	    recv_addr.sa_family != AF_INET6) {
		return;
	}

	recv_mt = recv_buf[0];
	switch (recv_mt) {
	case MT_CONNECT:
		i = Server_get_client_id(s, recv_addr, recv_addr_len);
		inet_ntop(recv_addr.sa_family,
		          &recv_addr,
		          ip,
		          NET_IPSTR_LEN);

		if (i < s->cl_slots) {
			NET_logln("Invalid signal %i from %s\n", recv_mt, ip);
			return;
		}

		for (i = 0; i < s->banned_ips; i++) {
			if (strcmp(s->banned_ip[i], ip) == 0) {
				send_mt = MT_BAN;
				sendto(s->sockfd, &send_mt, sizeof(send_mt), 0,
				       &recv_addr, recv_addr_len);
				return;
			}
		}

		if (strcmp(&recv_buf[sizeof(recv_mt)], APP_VERSION) != 0) {
			send_mt = MT_INCOMPATIBLE;
			sendto(s->sockfd, &send_mt, sizeof(send_mt), 0,
			       &recv_addr, recv_addr_len);
			NET_logln("Client version doesn't match");
			break;
		}

		for (i = 0; i < s->cl_slots; i++) {
			if (s->cl_connected[i] == true) {
				continue;
			}

			break;
		}

		if (i >= s->cl_slots) {
			send_mt = MT_NOSLOTS;
			sendto(s->sockfd, &send_mt, sizeof(send_mt), 0,
			       &recv_addr, recv_addr_len);
			return;
		}

		s->cl_addr[i] = recv_addr;
		s->cl_addr_len[i] = recv_addr_len;
		s->cl_connected[i] = true;
		inet_ntop(recv_addr.sa_family,
		          &recv_addr,
		          s->cl_ip[i],
		          NET_IPSTR_LEN);
		s->cl_last_seen[i] = now;

		send_mt = MT_CONNECTED;
		sendto(s->sockfd, &send_mt, sizeof(send_mt), 0,
		       &recv_addr, recv_addr_len);
		break;

	case MT_CONNECTED:
		i = Server_get_client_id(s, recv_addr, recv_addr_len);
		if (i >= s->cl_slots) {
			inet_ntop(recv_addr.sa_family,
			          &recv_addr,
			          ip,
			          NET_IPSTR_LEN);
			NET_logln("Invalid signal %i from %s\n", recv_mt, ip);
			return;
		}

		if (true == Server_get_client_active(s, i)) {
			return;
		}

		NET_logln("Connection established with %s", s->cl_ip[i]);

		Server_set_client_active(s, i, true);
		s->cl_last_seen[i] = now;
		break;

	case MT_DISCONNECT:
		i = Server_get_client_id(s, recv_addr, recv_addr_len);
		if (i >= s->cl_slots) {
			inet_ntop(recv_addr.sa_family,
			          &recv_addr,
			          ip,
			          NET_IPSTR_LEN);
			NET_logln("Invalid signal %i from %s\n", recv_mt, ip);
			return;
		}

		NET_logln("Client %s disconnected", s->cl_ip[i]);
		Server_remove_client(s, i);
		break;

	case MT_REQ_WORLDINFO:
		mwi.mt = MT_WORLDINFO;
		mwi.width = w->w;
		mwi.height = w->h;
		sendto(s->sockfd, &mwi, sizeof(mwi), 0,
		       &recv_addr, recv_addr_len);
		break;

	case MT_STILL_ALIVE:
		i = Server_get_client_id(s, recv_addr, recv_addr_len);
		if (i >= s->cl_slots) {
			inet_ntop(recv_addr.sa_family,
			          &recv_addr,
			          ip,
			          NET_IPSTR_LEN);
			NET_logln("Invalid signal %i from %s\n", recv_mt, ip);
			return;
		}

		s->cl_last_seen[i] = now;
		Server_set_client_active(s, i, true);
		break;

	case MT_TOOL_BRUSH:
		i = Server_get_client_id(s, recv_addr, recv_addr_len);
		if (i >= s->cl_slots) {
			NET_logln("Invalid signal %i from %s\n", recv_mt, ip);
			return;
		}

		mtb = *(struct MsgToolBrush*) ((void*) recv_buf);
		World_use_brush(w, mtb.mat, mtb.t, mtb.x, mtb.y, mtb.radius);
		break;

	case MT_TOOL_SPAWNER:
		i = Server_get_client_id(s, recv_addr, recv_addr_len);
		if (i >= s->cl_slots) {
			NET_logln("Invalid signal %i from %s\n", recv_mt, ip);
			return;
		}

		mts = *(struct MsgToolSpawner*) ((void*) recv_buf);
		if ((int) mts.x >= w->w || (int) mts.y >= w->h) {
			return;
		}

		w->spawner[mts.x][mts.y] = true;
		w->spawner_mat[mts.x][mts.y] = mts.mat;
		break;

	case MT_TOOL_ERASER:
		i = Server_get_client_id(s, recv_addr, recv_addr_len);
		if (i >= s->cl_slots) {
			NET_logln("Invalid signal %i from %s\n", recv_mt, ip);
			return;
		}

		mte = *(struct MsgToolEraser*) ((void*) recv_buf);
		World_use_eraser(w, mte.x, mte.y, mte.radius);
		break;

	case MT_TOOL_HEATER:
		i = Server_get_client_id(s, recv_addr, recv_addr_len);
		if (i >= s->cl_slots) {
			NET_logln("Invalid signal %i from %s\n", recv_mt, ip);
			return;
		}

		mth = *(struct MsgToolHeater*) ((void*) recv_buf);
		World_use_heater(w, mth.delta, mth.x, mth.y, mth.radius);
		break;

	case MT_TOOL_COOLER:
		i = Server_get_client_id(s, recv_addr, recv_addr_len);
		if (i >= s->cl_slots) {
			NET_logln("Invalid signal %i from %s\n", recv_mt, ip);
			return;
		}

		mtc = *(struct MsgToolCooler*) ((void*) recv_buf);
		World_use_cooler(w, mtc.delta, mtc.x, mtc.y, mtc.radius);
		break;

	default:
		// TODO add counter for invalid messages,
		// and disconnect clients that keep sending them
		break;
	}
}

void
Server_housekeeping(struct Server  *s,
                    const NSecs     now)
{
	size_t i;

	for (i = 0; i < s->cl_slots; i++) {
		if (false == s->cl_connected[i]) {
			continue;
		}

		if (true == Server_get_client_active(s, i)) {
			if ((now - s->cl_last_seen[i]) / NANOS_PER_SEC >
			     NET_SERVER_SLOT_DEACTIVATE_TIME) {
				Server_set_client_active(s, i, false);
				NET_logln("No lifesignal from %s, disconnecting",
				          s->cl_ip[i]);
			}
		} else {
			if ((now - s->cl_last_seen[i]) / NANOS_PER_SEC >
			     NET_SERVER_SLOT_DISCONNECT_TIME) {
				Server_disconnect_client(s, i, MT_TIMEOUT);
			}
		}
	}
}

void
Server_remove_client(struct Server *s,
                     const size_t   cid)
{
	if (cid > s->cl_slots) {
		return;
	}

	Server_set_client_active(s, cid, false);
	memset(&s->cl_addr[cid], 0, sizeof(s->cl_addr[cid]));
	s->cl_addr_len[cid] = 0;
	s->cl_connected[cid] = false;
	s->cl_last_seen[cid] = 0;
	s->cl_last_update[cid] = 0;
}

void
Server_send_worldarr(struct Server          *s,
                     size_t                  client_id,
                     void                   *world_arr,
                     const size_t            world_arr_size,
                     const enum MessageType  mt_wldarr)
{
	size_t len;
	size_t pos;

	pos = 0;
	len = sizeof(mt_wldarr);
	memset(s->sendbuf, mt_wldarr, len);
	pos += len;
	len = world_arr_size;
	memcpy(&s->sendbuf[pos], world_arr, len);
	pos += len;
	s->sendbuf[pos] = '\0';
	sendto(s->sockfd, s->sendbuf, s->sendbuf_size, 0,
	       &s->cl_addr[client_id], s->cl_addr_len[client_id]);
}

void
Server_set_client_active(struct Server *s,
                         const size_t   cid,
                         const bool     active)
{
	size_t i;
	bool is_active;

	is_active = Server_get_client_active(s, cid);

	if (active == is_active) {
		return;
	}

	if (active == true) {
		/* no bounds check needed */
		s->active_cl[s->active_cls] = cid;
		s->active_cls++;
	} else {
		for (i = 0; i < s->active_cls; i++) {
			if (cid != s->active_cl[i]) {
				continue;
			}

			break;
		}

		for ( ; i < s->active_cls - 1; i++) {
			s->active_cl[i] = s->active_cl[i + 1];
		}
		s->active_cls--;
	}
}

void
Server_shutdown(struct Server *s)
{
	const enum MessageType dc_reason = MT_SHUTDOWN;

	size_t i;

	for (i = 0; i < s->cl_slots; i++) {
		Server_disconnect_client(s, i, dc_reason);
	}
}

void
Server_tick(struct Server  *s,
            const NSecs     now,
            struct World   *w)
{
	size_t           i;
	struct sockaddr  recv_addr;
	socklen_t        recv_addr_len = sizeof(recv_addr);
	char             recv_buf[NET_MEDIUM_MSG_SIZE];

	for (i = 0; i < s->active_cls; i++) {
		if (now - s->cl_last_update[s->active_cl[i]] <
		    (NSecs) (NANOS_PER_SEC / s->sendrate)) {
			continue;
		}

		s->cl_last_update[s->active_cl[i]] = now;

		Server_send_worldarr(s,
		                     s->active_cl[i],
		                     w->_dissol,
		                     w->w * w->h * sizeof(*w->_dissol),
		                     MT_WLDARR_DISSOL);
		Server_send_worldarr(s,
		                     s->active_cl[i],
		                     w->_dot,
		                     w->w * w->h * sizeof(*w->_dot),
		                     MT_WLDARR_DOT);
		Server_send_worldarr(s,
		                     s->active_cl[i],
		                     w->_oxid,
		                     w->w * w->h * sizeof(*w->_oxid),
		                     MT_WLDARR_OXID);
		Server_send_worldarr(s,
		                     s->active_cl[i],
		                     w->_thermo,
		                     w->w * w->h * sizeof(*w->_thermo),
		                     MT_WLDARR_THERMO);
	}

	errno = 0;
	while (recvfrom(s->sockfd, &recv_buf, NET_MEDIUM_MSG_SIZE, MSG_DONTWAIT,
	                &recv_addr, &recv_addr_len) > 0 &&
	       0 == errno) {
		Server_handle_message(s,
		                      now,
		                      recv_addr,
		                      recv_addr_len,
		                      recv_buf,
		                      w);
	}

	if (now - s->last_housekeep >=
	    (NSecs) (NANOS_PER_SEC / NET_SERVER_HOUSEKEEPRATE)) {
		s->last_housekeep = now;
		Server_housekeeping(s, now);
	}
}

void
Server_unban_ip(struct Server *s,
                const char    *ip)
{
	size_t i;
	size_t idx = -1;

	for (i = 0; i < s->banned_ips; i++) {
		if (strcmp(ip, s->banned_ip[i]) == 0) {
			idx = i;
			break;
		}
	}

	if (idx > s->banned_ips) {
		return;
	}

	free(s->banned_ip[i]);
	s->banned_ip[i] = NULL;

	memmove(&s->banned_ip[idx],
	        &s->banned_ip[idx + 1],
	        sizeof(s->banned_ip[0]));

	s->banned_ips -= 1;
}

void
Server_free(struct Server *s)
{
	size_t i;

	if (s->sendbuf != NULL) {
		free(s->sendbuf);
		s->sendbuf = NULL;
	}
	if (s->banned_ip != NULL) {
		for (i = 0; i < s->banned_ips; i++) {
			free(s->banned_ip[i]);
		}
		free(s->banned_ip);
		s->banned_ip = NULL;
	}
	if (s->cl_addr != NULL) {
		free(s->cl_addr);
		s->cl_addr = NULL;
	}
	if (s->cl_addr_len != NULL) {
		free(s->cl_addr_len);
		s->cl_addr_len = NULL;
	}
	if (s->cl_connected != NULL) {
		free(s->cl_connected);
		s->cl_connected = NULL;
	}
	if (s->cl_ip != NULL) {
		for (i = 0; i < s->cl_slots; i++) {
			free(s->cl_ip[i]);
		}
		free(s->cl_ip);
		s->cl_ip = NULL;
	}
	if (s->cl_last_seen != NULL) {
		free(s->cl_last_seen);
		s->cl_last_seen = NULL;
	}
	if (s->cl_last_update != NULL) {
		free(s->cl_last_update);
		s->cl_last_update = NULL;
	}

	if (s->active_cl != NULL) {
		free(s->active_cl);
		s->active_cl = NULL;
	}

	close(s->sockfd);
	s->sockfd = -1;

	memset(s, 0, sizeof(*s));
}

bool
sockaddr_equal(const struct sockaddr a,
               const socklen_t       a_len,
               const struct sockaddr b,
               const socklen_t       b_len)
{
	if (a_len == b_len &&
	    a.sa_family == b.sa_family &&
	    strcmp(a.sa_data, b.sa_data) == 0) {
		return true;
	}

	return false;
}

#endif /* HAWPS_IMPL */

#endif /* _HAWPS_NETWORK_H */
