/* File: music.c */

/* Purpose: MIDAS music package for AngbandTk */

/*
 * Copyright (c) 1997-2001 Tim Baker
 *
 * This software may be copied and distributed for educational, research, and
 * not for profit purposes provided that this copyright and statement are
 * included in all such copies.
 */

#include <windows.h>
#include <tcl.h>
#include "midasdll.h"

extern BOOL MIDASsetNotifyProc(BOOL (*proc)(void));
DLLEXPORT int Music_Init _ANSI_ARGS_((Tcl_Interp *interp));

static MIDASmodule gModule = NULL;
static MIDASmodulePlayHandle gPlayHandle = 0;
static char *gNotifyCmd = NULL;
static Tcl_Interp *g_interp;
static BOOL gSuspended = FALSE;
static unsigned int gVolume = 100;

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
	if (gModule != NULL)
	{
		if (!MIDASstopModule(gPlayHandle)) return TCL_ERROR;
		if (!MIDASfreeModule(gModule)) return TCL_ERROR;
		gModule = NULL;
#ifdef FIDDLE_THREAD
		if (set_thread(FALSE) != TCL_OK) return TCL_ERROR;
#endif /* FIDDLE_THREAD */
	}
	return TCL_OK;
}

int objcmd_music(ClientData dummy, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	static char *options[] = {"play", "stop", "suspend", "resume", "notify",
		"length", "position", "issong", "volume", NULL};
	enum {IDX_PLAY, IDX_STOP, IDX_SUSPEND, IDX_RESUME, IDX_NOTIFY,
		IDX_LENGTH, IDX_POSITION, IDX_ISSONG, IDX_VOLUME} option;
	char *t;
	int error, length;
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
			t = Tcl_GetStringFromObj(objv[2], NULL);
			Tcl_DStringInit(&temp);
			t = Tcl_TranslateFileName(interp, t, &temp);
			if (t == NULL) return TCL_ERROR;
			gModule = MIDASloadModule(t);
			Tcl_DStringFree(&temp);
			if (gModule == NULL) goto error;
#ifdef FIDDLE_THREAD
			if (set_thread(TRUE) != TCL_OK) goto error;
#endif /* FIDDLE_THREAD */
			gPlayHandle = MIDASplayModule(gModule, FALSE);
			if (gPlayHandle == 0) goto error;

			/* Set the music volume */
			MIDASsetMusicVolume(gPlayHandle, 64 * gVolume / 100);
			break;

		case IDX_STOP:
			if (stop_music() != TCL_OK) goto error;
			break;

		case IDX_SUSPEND:
			if (gSuspended) break;
			if (!MIDASsuspend()) goto error;
			gSuspended = TRUE;
			break;

		case IDX_RESUME:
			if (!gSuspended) break;
			if (!MIDASresume()) goto error;
			gSuspended = FALSE;
			break;

		case IDX_NOTIFY:
			if (gNotifyCmd) Tcl_Free(gNotifyCmd);
			t = Tcl_GetStringFromObj(objv[2], &length);
			gNotifyCmd = Tcl_Alloc(length + 1);
			(void) strcpy(gNotifyCmd, t);
			break;

		case IDX_LENGTH:
		{
			MIDASmoduleInfo info;
			if (gModule == NULL)
			{
				Tcl_SetResult(interp, "no current song", TCL_STATIC);
				return TCL_ERROR;
			}
			if (!MIDASgetModuleInfo(gModule, &info)) goto error;
			Tcl_SetObjResult(interp, Tcl_NewLongObj(info.songLength));
			break;
		}

		case IDX_POSITION:
		{
			MIDASmoduleInfo info;
			MIDASplayStatus status;
			if (gModule == NULL)
			{
				Tcl_SetResult(interp, "no current song", TCL_STATIC);
				return TCL_ERROR;
			}
			if (!MIDASgetModuleInfo(gModule, &info)) goto error;
			if (objc == 3)
			{
				long position;
				if (Tcl_GetLongFromObj(interp, objv[2], &position) != TCL_OK)
				{
					return TCL_ERROR;
				}
				if ((position < 0) || (position >= info.songLength))
				{
					char errorMsg[512];
					(void) sprintf(errorMsg,
						"position \"%ld\" out of bounds: must be from 0 to %ld",
						position, (long) (info.songLength - 1));
					Tcl_SetResult(interp, errorMsg, TCL_VOLATILE);
					return TCL_ERROR;
				}
				/*
				 * If you set the position as follows, then query the
				 * current position via MIDASgetPlayStatus(), the
				 * position you set and the status.position values are
				 * not the same.
				 */
#if 0
if (!MIDASstopModule(gPlayHandle)) goto error;
gPlayHandle = MIDASplayModule(gModule, FALSE);
if (gPlayHandle == NULL) goto error;
#endif
				if (!MIDASsetPosition(gPlayHandle, position)) goto error;
MIDASpoll();
				break;
			}
			if (!MIDASgetPlayStatus(gPlayHandle, &status)) goto error;
			Tcl_SetObjResult(interp, Tcl_NewLongObj(status.position));
			break;
		}

		case IDX_ISSONG:
		{
			Tcl_SetObjResult(interp, Tcl_NewBooleanObj(gModule != NULL));
			break;
		}

		case IDX_VOLUME:
		{
			if (objc == 3)
			{
				int volume;
				if (Tcl_GetIntFromObj(interp, objv[2], &volume) != TCL_OK)
				{
					return TCL_ERROR;
				}
				if ((volume < 0) || (volume > 100)) break; /* ERROR */
				gVolume = volume;
				if (gPlayHandle != 0)
					MIDASsetMusicVolume(gPlayHandle, 64 * gVolume / 100);
				break;
			}
			Tcl_SetObjResult(interp, Tcl_NewIntObj(gVolume));
			break;
		}
	}

	/* Success */
	return TCL_OK;

error:
	error = MIDASgetLastError();
	Tcl_SetResult(interp, MIDASgetErrorMessage(error), TCL_STATIC);

	/* Failure */
	return TCL_ERROR;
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

/* Called by MIDAS when a non-looping song ends */
BOOL NotifyProc(void)
{
	stop_music();
	Tcl_DoWhenIdle(NotifyIdleProc, NULL);
	return TRUE;
}

static int init_midas(void)
{
	/* This is actually called by the MIDAS DLL */
	MIDASstartup();

	/* See if a midas.cfg file exists */
	{
		char path[1024], *p;
		char statBuf[128];

		GetModuleFileName(GetModuleHandle(NULL), path, 1024);

		/* Strip off the DLL name */
		p = strrchr(path, '\\');
		*p = '\0';

		/* Build the midas.cfg path */
		(void) strcpy(p, "\\midas.cfg");

		if (Tcl_Stat(path, (struct stat *) statBuf) == 0)
		{
			MIDASloadConfig(path);
		}
	}

	if (!MIDASinit())
	{
		Tcl_AppendStringsToObj(Tcl_GetObjResult(g_interp),
			MIDASgetErrorMessage(MIDASgetLastError()), NULL);
		return TCL_ERROR;
	}

	if (!MIDASsetNotifyProc(NotifyProc))
	{
		Tcl_AppendStringsToObj(Tcl_GetObjResult(g_interp),
			MIDASgetErrorMessage(MIDASgetLastError()), NULL);
		return TCL_ERROR;
	}

#ifndef FIDDLE_THREAD

	if (!MIDASstartBackgroundPlay(0))
	{
		Tcl_AppendStringsToObj(Tcl_GetObjResult(g_interp),
			MIDASgetErrorMessage(MIDASgetLastError()), NULL);
		return TCL_ERROR;
	}

#endif /* not FIDDLE_THREAD */

	return TCL_OK;
}

int Music_Init(Tcl_Interp *interp)
{
	if (Tcl_InitStubs(interp, "8.0", 0) == NULL)
	{
		return TCL_ERROR;
	}

	g_interp = interp;

	if (init_midas() != TCL_OK) return TCL_ERROR;

	Tcl_CreateObjCommand(interp, "music", objcmd_music, NULL, NULL);

	return Tcl_PkgProvide(interp, "music", "1.0");
}
