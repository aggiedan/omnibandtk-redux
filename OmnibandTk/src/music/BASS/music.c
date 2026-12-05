/* File: music.c */

/* Purpose: BASS music package for AngbandTk */

/*
 * Copyright (c) 1997-2001 Tim Baker
 *
 * This software may be copied and distributed for educational, research, and
 * not for profit purposes provided that this copyright and statement are
 * included in all such copies.
 */

#include <windows.h>
#include <tcl.h>
#include "bass.h"

DLLEXPORT int Music_Init _ANSI_ARGS_((Tcl_Interp *interp));

static HMUSIC gModule = 0;
static HSYNC gSync = 0;
static char *gNotifyCmd = NULL;
static Tcl_Interp *g_interp;
static BOOL gSuspended = FALSE;
static BOOL gStarted = FALSE;
static BOOL gDoFree = FALSE;

/*
 * If no music is playing, is it efficient to have the background
 * thread running?
 */
#ifdef FIDDLE_THREAD

static BOOL gThreadRunning = FALSE;

static int set_thread(BOOL play)
{
	if (play == gThreadRunning) return TCL_OK;
	if (play)
	{
		if (!MIDASstartBackgroundPlay(0))
		{
			Tcl_AppendStringsToObj(Tcl_GetObjResult(g_interp),
				MIDASgetErrorMessage(MIDASgetLastError()), NULL);
			return TCL_ERROR;
		}
	}
	else
	{
		if (!MIDASstopBackgroundPlay())
		{
			Tcl_AppendStringsToObj(Tcl_GetObjResult(g_interp),
				MIDASgetErrorMessage(MIDASgetLastError()), NULL);
			return TCL_ERROR;
		}
	}
	gThreadRunning = play;
	return TCL_OK;
}

#endif /* FIDDLE_THREAD */

static int stop_music(void)
{
	if (gModule != 0)
	{
		if (!BASS_ChannelStop(gModule)) return TCL_ERROR;
/* BASS_ChannelRemoveSync() ? */
		BASS_MusicFree(gModule);
		gModule = 0;
#ifdef FIDDLE_THREAD
		if (set_thread(FALSE) != TCL_OK) return TCL_ERROR;
#endif /* FIDDLE_THREAD */
	}
	return TCL_OK;
}

/*
 * Tcl_DoWhenIdle() callback. Evaluate the script which was passed to
 * "music notify". This lets Tcl know that a song has ended.
 */
void NotifyIdleProc(ClientData clientData)
{
	if (gNotifyCmd != NULL)
		Tcl_GlobalEval(g_interp, gNotifyCmd);
}

/* Called by BASS when a non-looping song ends */
void CALLBACK SyncProc(HSYNC handle, DWORD channel, DWORD data, DWORD user)
{
	(void) stop_music();
	Tcl_DoWhenIdle(NotifyIdleProc, NULL);
}

int objcmd_music(ClientData dummy, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	static char *options[] = {"play", "stop", "suspend", "resume", "notify",
		"length", "position", "issong", "volume", NULL};
	enum {IDX_PLAY, IDX_STOP, IDX_SUSPEND, IDX_RESUME, IDX_NOTIFY,
		IDX_LENGTH, IDX_POSITION, IDX_ISSONG, IDX_VOLUME} option;
	char *t, buf[128];
	DWORD error;
	Tcl_DString temp;

    if (objc < 2)
    {
		Tcl_WrongNumArgs(interp, 1, objv, "string");
		return TCL_ERROR;
    }

    if (Tcl_GetIndexFromObj(interp, objv[1], options, "option", 0, 
		(int *) &option) != TCL_OK)
	{
		return TCL_ERROR;
    }

	switch (option)
	{
		case IDX_PLAY:
			if (stop_music() != TCL_OK) goto error;
			if (!gStarted)
			{
				BASS_Start();
				gStarted = TRUE;
			}
			t = Tcl_GetStringFromObj(objv[2], NULL);
			Tcl_DStringInit(&temp);
			t = Tcl_TranslateFileName(interp, t, &temp);
			if (t == NULL) return TCL_ERROR;
			gModule = BASS_MusicLoad(FALSE, t, 0, 0, BASS_MUSIC_RAMP);
			Tcl_DStringFree(&temp);
			if (gModule == 0) goto error;
			gSync = BASS_ChannelSetSync(gModule, BASS_SYNC_END, 0, SyncProc, 0);
			if (!gSync) goto error;
#ifdef FIDDLE_THREAD
			if (set_thread(TRUE) != TCL_OK) goto error;
#endif /* FIDDLE_THREAD */
			if (!BASS_MusicPlay(gModule)) goto error;
			break;

		case IDX_STOP:
			if (stop_music() != TCL_OK) goto error;
			break;

		case IDX_SUSPEND:
			if (gSuspended) break;
			if (gModule != 0)
			{
				if (!BASS_ChannelPause(gModule)) goto error;
			}
			gSuspended = TRUE;
			break;

		case IDX_RESUME:
			if (!gSuspended) break;
			if (gModule != 0)
			{
				if (!BASS_ChannelResume(gModule)) goto error;
			}
			gSuspended = FALSE;
			break;

		case IDX_NOTIFY:
		{
			int length;
			if (gNotifyCmd) Tcl_Free(gNotifyCmd);
			t = Tcl_GetStringFromObj(objv[2], &length);
			gNotifyCmd = Tcl_Alloc(length + 1);
			(void) strcpy(gNotifyCmd, t);
			break;
		}

		case IDX_LENGTH:
		{
			DWORD len;
			if (gModule == 0)
			{
				Tcl_SetResult(interp, "no current song", TCL_STATIC);
				return TCL_ERROR;
			}
			/* Length is in "orders" */
			len = BASS_MusicGetLength(gModule);
			if (len == 0xFFFFFFFF) goto error;
			Tcl_SetObjResult(interp, Tcl_NewLongObj(len));
			break;
		}

		case IDX_POSITION:
		{
			DWORD pos;
			if (gModule == 0)
			{
				Tcl_SetResult(interp, "no current song", TCL_STATIC);
				return TCL_ERROR;
			}
			if (objc == 3)
			{
				long position;
				DWORD len;
				if (Tcl_GetLongFromObj(interp, objv[2], &position) != TCL_OK)
				{
					return TCL_ERROR;
				}
				len = BASS_MusicGetLength(gModule);
				if ((position < 0) || (position >= len))
				{
					char errorMsg[512];
					(void) sprintf(errorMsg,
						"position \"%ld\" out of bounds: must be from 0 to %ld",
						position, (long) (len - 1));
					Tcl_SetResult(interp, errorMsg, TCL_VOLATILE);
					return TCL_ERROR;
				}
				/* FIXME: set "row" in the "order" */
#if 1
				/* Want to stop current notes playing */
				if (!BASS_MusicPlayEx(gModule, MAKELONG(position,0), -1, TRUE))
					goto error;
#else
				if (!BASS_ChannelSetPosition(gModule, MAKELONG(position,0))) goto error;
#endif
				break;
			}
			if ((pos = BASS_ChannelGetPosition(gModule)) == 0xFFFFFFFF) goto error;
			Tcl_SetObjResult(interp, Tcl_NewLongObj(LOWORD(pos)));
			break;
		}

		case IDX_ISSONG:
		{
			Tcl_SetObjResult(interp, Tcl_NewBooleanObj(gModule != 0));
			break;
		}

		case IDX_VOLUME:
		{
			DWORD musvol;
			if (objc == 3)
			{
				int volume;
				if (Tcl_GetIntFromObj(interp, objv[2], &volume) != TCL_OK)
				{
					return TCL_ERROR;
				}
				if ((volume < 0) || (volume > 100)) break; /* ERROR */
				BASS_SetGlobalVolumes(volume, -1, -1);
				break;
			}
			BASS_GetGlobalVolumes(&musvol, NULL, NULL);
			Tcl_SetObjResult(interp, Tcl_NewIntObj(musvol));
			break;
		}
	}

	/* Success */
	return TCL_OK;

error:
	error = BASS_ErrorGetCode();
	(void) sprintf(buf, "BASS error %ld", error);
	Tcl_SetResult(interp, buf, TCL_VOLATILE);

	/* Failure */
	return TCL_ERROR;
}

static HINSTANCE ghModule;

BOOL WINAPI DllMain(HINSTANCE hModule, ULONG Reason, LPVOID pv)
{
    switch (Reason)
    {
        case DLL_PROCESS_ATTACH:
			ghModule = hModule;
            break;
        case DLL_PROCESS_DETACH:
        	if (gDoFree)
	        	(void) BASS_Free();
        	break;
    }

    return TRUE;
}

/*
 * BASS requires a window, so create a hidden one.
 */
static HWND init_window(void)
{
	HWND hWnd;
	WNDCLASS wc;

    wc.hCursor        = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon          = NULL;
    wc.lpszMenuName   = NULL;
    wc.lpszClassName  = "BASSWindow";
    wc.hbrBackground  = GetStockObject(LTGRAY_BRUSH);
    wc.hInstance      = ghModule;
    wc.style          = 0;
    wc.lpfnWndProc    = DefWindowProc;
    wc.cbWndExtra     = 0;
    wc.cbClsExtra     = 0;

    if (!RegisterClass(&wc))
    {
		return NULL;
	}

	hWnd = CreateWindow("BASSWindow", "" , WS_DISABLED, 0, 0, 0, 0, NULL, NULL,
		ghModule, NULL);
	return hWnd;
}

#if 0
static void deviceVolume(DWORD *vol, BOOL set)
{
	if (set)
	{
		(void) waveOutSetVolume(0, *vol);
	}
	else
	{
		/* FIXME: What is the "default" WaveOut device? */
		(void) waveOutGetVolume(0, vol);
	}
}
#endif

static int init_BASS(void)
{
	HWND hWnd;
#if 0
	DWORD vol;
#endif

	if ((hWnd = init_window()) == NULL)
	{
		char buf[128];
		(void) sprintf(buf, "couldn't create BASS window");
		Tcl_SetResult(g_interp, buf, TCL_VOLATILE);
		return TCL_ERROR;
	}

#if 0
	deviceVolume(&vol, 0);
#endif

	if (!BASS_Init(-1, 44100, BASS_DEVICE_LEAVEVOL, hWnd))
	{
		DWORD error = BASS_ErrorGetCode();

		/* Hack -- sound-bass.dll may init before us */
		if (error != BASS_ERROR_ALREADY)
		{
			char buf[128];
			(void) sprintf(buf, "BASS error %ld", error);
			Tcl_SetResult(g_interp, buf, TCL_VOLATILE);
			return TCL_ERROR;
		}
	}
	else
	{
		gDoFree = TRUE;
	}

#if 0
	deviceVolume(&vol, 1);
#endif

#ifndef FIDDLE_THREAD
	/* Calling BASS_Start() here bombs */
	if (0 && !BASS_Start())
	{
		DWORD error = BASS_ErrorGetCode();
		char buf[128];
		(void) sprintf(buf, "BASS error %ld", error);
		Tcl_SetResult(g_interp, buf, TCL_VOLATILE);
		return TCL_ERROR;
	}
#endif /* not FIDDLE_THREAD */

	return TCL_OK;
}

int Music_Init(Tcl_Interp *interp)
{
#ifdef USE_TCL_STUBS
	if (Tcl_InitStubs(interp, "8.0", 0) == NULL)
	{
		return TCL_ERROR;
	}
#endif

	g_interp = interp;

	if (init_BASS() != TCL_OK) return TCL_ERROR;

	Tcl_CreateObjCommand(interp, "music", objcmd_music, NULL, NULL);

	return Tcl_PkgProvide(interp, "music", "1.0");
}
