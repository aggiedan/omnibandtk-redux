#include <winsock.h>
#include <stdio.h>
#include <stdlib.h>
#include "install.h"

static SOCKET s_socket;
static char *s_sockbuf;
static int s_getp, s_putp;

#define SOCKBUFSZ 1024

void socket_init(void)
{
	WSADATA d;

	log(0, "socket_init");

	WSAStartup(MAKEWORD(1,1), &d);

	s_socket = INVALID_SOCKET;
	s_sockbuf = malloc(SOCKBUFSZ + 3);
	s_getp = s_putp = 0;
}

void socket_done(void)
{
	log(0, "socket_done");

	if (s_sockbuf)
	{
		free(s_sockbuf);
		s_sockbuf = 0;
	}

	WSACleanup();
}

int socket_open(char *hostname, int port)
{
	struct hostent *he;
	struct sockaddr_in name;
	int i1, i2, i3, i4;
	unsigned char ip[4];

	if (sscanf(hostname, "%d.%d.%d.%d", &i1, &i2, &i3, &i4) == 4)
	{
		ip[0] = i1;
		ip[1] = i2;
		ip[2] = i3;
		ip[3] = i4;
	}
	else
	{
		he = gethostbyname(hostname);
		if (!he)
		{
			log(0, "socket_open: gethostbyname for \"%s\" failed", hostname);
			return -1;
		}
		memcpy(ip, he->h_addr_list[0], 4);
	}

	s_socket = socket(AF_INET, SOCK_STREAM, 0);
	if (s_socket == INVALID_SOCKET)
	{
		log(0, "socket_open: socket() failed");
		return -1;
	}

	memset(&name, 0, sizeof(name));
	name.sin_family = AF_INET;
	name.sin_port = htons(port);
	memcpy(&name.sin_addr, ip, 4);

	if (connect(s_socket, (struct sockaddr *) &name, sizeof(name)))
	{
		log(0, "socket_open: connect() failed");
		closesocket(s_socket);
		s_socket = INVALID_SOCKET;
		return -1;
	}

	log(0, "socket_open: connected to %s", hostname);

	return 0;
}

void socket_close(void)
{
	log(0, "socket_close");

	if (s_socket != INVALID_SOCKET)
	{
		closesocket(s_socket);
		s_socket = INVALID_SOCKET;
	}
}

int socket_printf(char *fmt, ...)
{
	char buf[SOCKBUFSZ];
	va_list args;
	int len;

	va_start(args, fmt);
	len = vsprintf(buf, fmt, args);
	va_end(args);
	return send(s_socket, buf, len, 0);
}

int socket_fill(void)
{
	int n, r;

	if (s_putp == s_getp)
		s_putp = s_getp = 0;

	n = SOCKBUFSZ - s_putp;
	if (n == 0)
		return 0;

	r = recv(s_socket, s_sockbuf + s_putp, n, 0);
	if (r > 0)
	{
		s_putp += r;
		return r;
	}
	return 0;
}

char *socket_gets(void)
{
	char *nl;

	if (s_getp > 0 && s_putp > s_getp)
	{
		memmove(s_sockbuf, s_sockbuf + s_getp, s_putp - s_getp);
		s_putp -= s_getp;
		s_getp = 0;
	}
	if (s_putp == s_getp)
		socket_fill();

	while (((nl = (char *) memchr(s_sockbuf, '\n', s_putp)) == NULL) &&
		(s_putp < SOCKBUFSZ))
	{
		if (socket_fill() <= 0)
			break;
	}

	if (nl)
	{
		s_getp = nl - s_sockbuf + 1;
		while ((*nl == '\n' || *nl == '\r') && nl >= s_sockbuf)
			*nl-- = 0;
	}
	else
	{
		s_getp = s_putp;
		nl = s_sockbuf + s_putp;
		nl[1] = 0;
	}

	return s_sockbuf;
}

#define MIN(a,b) ((a) < (b) ? (a) : (b))

int socket_read(char *ubuf, int ulen)
{
	int n, rv = 0;

	if (s_putp > s_getp)
	{
		n = MIN(ulen, s_putp - s_getp);
		memmove(ubuf, s_sockbuf + s_getp, n);
		s_getp += n;
		ubuf += n;
		ulen -= n;
		rv += n;
	}
	while (ulen > 0)
	{
		n = recv(s_socket, ubuf, ulen, 0);
		if (n <= 0)
			return rv;
		ubuf += n;
		ulen -= n;
		rv += n;
	}
	return rv;
}
