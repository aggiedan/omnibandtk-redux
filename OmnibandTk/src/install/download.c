#include <windows.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "install.h"

static int s_total_bytes;
static int s_max_bytes;
static DWORD s_ticks_start, s_ticks_prev;

static void init_dialog(char *url, int length)
{
	progress_set(PROGRESS_TEXT, 0, "Connecting...");
	progress_set(PROGRESS_CUR, 0, NULL);
	progress_set(PROGRESS_MAX, 100, NULL);
	progress_set(PROGRESS_RATE, 0, "");
	s_total_bytes = 0;
	s_max_bytes = length;
	s_ticks_start = GetTickCount();
	s_ticks_prev = 0;
}

static void progress(int bytes)
{
	DWORD ticks;
	char buf[128];
	int perc;
	int seconds;

	ticks = GetTickCount();
	if (ticks == s_ticks_start)
		return;
	if (ticks < s_ticks_prev + 200)
		return;
	s_ticks_prev = ticks;

	seconds = (ticks - s_ticks_start) / 1000;
	if (!seconds)
		seconds = 1;

	if (s_max_bytes)
		perc = bytes * 100 / s_max_bytes;
	else
		perc = 0;

	progress_set(PROGRESS_CUR, perc, NULL);
	sprintf(buf, "%3d%%  %dk/%dk  %.1fk/s",
		perc, bytes / 1024, s_max_bytes / 1024,
		(float) (bytes / 1024.0) / seconds);
	progress_set(PROGRESS_RATE, 0, buf); 
}

static DWORD WINAPI ThreadFunc(LPVOID pv)
{
	FILE *fp = (FILE *) pv;
	int total;

	log(0, "download thread started");

	total = 0;
	while (1)
	{
		char buf[8192];
		int count;

		count = socket_read(buf, sizeof(buf));
		log(0, "socket_read %d bytes", count);
		if (count <= 0)
			break;
		fwrite(buf, 1, count, fp);
		total += count;
		s_total_bytes += count;
		progress(total);
	}

	log(0, "download thread ended");

	return 0;
}

int download(char *url, char *filename, int length)
{
	FILE *fp;
	char buf[256];
	DWORD threadId;
	HANDLE hThread;
	int doDelete = 0;

	log(0, "download \"%s\"", url);

	init_dialog(url, length);

	if (net_open(url) < 0)
	{
		log(0, "net_get: net_open() failed");
		return -1;
	}

	if (g_file_size > 0)
		s_max_bytes = g_file_size;

	fp = fopen(filename, "wb");
	if (!fp)
	{
		char *err = strerror(errno);
		if (!err)
			err = "(unknown error)";
		log(0, "net_get: can't open %s for writing: %s", filename, err);
		return -1;
	}
	log(0, "net_get: opened %s for writing", filename);

	sprintf(buf, "Downloading %s...", strrchr(url, '/') + 1);
	progress_set(PROGRESS_TEXT, 0, buf);

	hThread = CreateThread(0, 0, ThreadFunc, (LPVOID) fp, 0, &threadId);

	while (TRUE)
	{
		DWORD result;

		result = MsgWaitForMultipleObjects(1, &hThread, FALSE, INFINITE,
			QS_ALLINPUT);

		if (result == WAIT_OBJECT_0 + 1)
		{
			MSG msg;

			while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
			{
				/* Pressing Cancel sends this */
				if (msg.message == WM_QUIT)
				{
					log(0, "received WM_QUIT, stopping thread");
					socket_close();
					Sleep(250);
					doDelete = 1;
					continue;
				}

				DispatchMessage(&msg);
			}
		}

		/* The thread terminated */
		else
		{
			break;
		}
	}

	CloseHandle(hThread);
	fclose(fp);

	socket_close();

	/* If download incomplete, delete it */
	if ((g_file_size > 0) && (g_file_size != s_total_bytes))
	{
		log(0, "expected size %d != real size %d", g_file_size, s_total_bytes);
		doDelete = 1;
	}

	if (doDelete)
	{
		log(0, "deleting \"%s\"", filename);
		remove(filename);

		/* Failure */
		return -1;
	}

	/* Success */
	return 0;
}

