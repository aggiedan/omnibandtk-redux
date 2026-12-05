#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "install.h"

static char *s_url, *s_proto, *s_Host, *s_path;
static int s_port;
int g_file_size = 0;

void net_init(void)
{
	socket_init();
}

void net_close(void)
{
	socket_done();
}

int net_open(char *pUrl)
{
	net_set_url(pUrl);
	return http_open();
}

void net_set_url(char *pUrl)
{
	char *bp, *ep, c;

	log(0, "net_set_url: url is %s", pUrl);

	s_url = strdup(pUrl);
	s_proto = 0;
	s_Host = 0;
	s_path = 0;
	s_port = 0;
	g_file_size = 0;

	bp = s_url;
	ep = strstr(bp, "://");
	if (!ep)
	{
		s_path = s_url;
		return;
	}

	*ep = 0;
	s_proto = strdup(bp);
	*ep = ':';
	bp = ep + 3;

	ep = bp + strcspn(bp, ":/");
	c = *ep;
	*ep = 0;
	s_Host = strdup(bp);
	*ep = c;

	if (*ep == ':')
	{
		s_port = atoi(ep + 1);
		ep = strchr(ep, '/');
	}

	if (*ep)
		s_path = strdup(ep);
}

enum {
HTTP_TRY_OK,
HTTP_TRY_FAIL,
HTTP_TRY_AGAIN
};

int http_try(void)
{
	char *str;
	int code;

	if (!s_port)
		s_port = 80;
	if (socket_open(s_Host, s_port) < 0)
		return HTTP_TRY_FAIL;

	socket_printf("GET %s HTTP/1.0\r\n", s_path);
	socket_printf("Host: %s:%d\r\n", s_Host, s_port);
	socket_printf("\r\n");

	str = socket_gets();
	sscanf(str, "%*s %d", &code);
	log(0, "http_try: code is %d", code);
	if ((code >= 300) && (code < 400))
	{
		do
		{
			str = socket_gets();
			if (strnicmp(str, "Location:", 9) == 0)
			{
				char *u = str + 9;
				while (*u == ' ' || *u == '\t')
					u++;
				net_set_url(u);
				socket_close();
				return HTTP_TRY_AGAIN;
			}
		}
		while (*str);
	}
	if (code >= 300)
	{
		socket_close();
		return HTTP_TRY_FAIL;
	}
	do
	{
		str = socket_gets();
		if (strnicmp(str, "Content-Length:", 15) == 0)
		{
			sscanf(str, "%*s %d", &g_file_size);
			log(0, "http_try: content-length is %d", g_file_size);
		}
	}
	while (*str);

	return HTTP_TRY_OK;
}

int http_open(void)
{
	while (1)
	{
		switch (http_try())
		{
			case HTTP_TRY_OK:
				log(0, "http_open: http_try() ok");
				return 0;
				break;
			case HTTP_TRY_FAIL:
				log(0, "http_open: http_try() fail");
				return -1;
				break;
			case HTTP_TRY_AGAIN:
				log(0, "http_open: http_try() again");
				break;
		}
	}

	return -1;
}

