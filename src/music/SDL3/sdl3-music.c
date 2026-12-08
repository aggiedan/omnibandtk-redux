/* File: sdl3-music.c */
/* Purpose: Cross-platform SDL3 / SDL3_mixer music package for OmnibandTk Redux */

#include <stdio.h>
#include <string.h>
#include <tcl.h>
#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>

DLLEXPORT int Music_Init(Tcl_Interp *interp);

static MIX_Mixer *g_mixer = NULL;
static MIX_Track *g_track = NULL;
static MIX_Audio *g_audio = NULL;
static int g_volume = 100;
static int g_mute = 0;
static int g_stopping = 0;
static char *g_notifyCmd = NULL;
static Tcl_Interp *g_interp = NULL;
static Tcl_ThreadId g_tclThread = NULL;

typedef struct MusicNotifyEvent {
	Tcl_Event header;
} MusicNotifyEvent;

static void apply_gain(void)
{
	if (g_track != NULL)
	{
		MIX_SetTrackGain(g_track, g_mute ? 0.0f : ((float) g_volume / 100.0f));
	}
}

static void stop_music(void)
{
	g_stopping = 1;
	if (g_track != NULL)
	{
		MIX_StopTrack(g_track, 0);
		MIX_SetTrackAudio(g_track, NULL);
	}
	if (g_audio != NULL)
	{
		MIX_DestroyAudio(g_audio);
		g_audio = NULL;
	}
	g_stopping = 0;
}

static int NotifyEventProc(Tcl_Event *evPtr, int flags)
{
	(void) evPtr;
	(void) flags;

	if (g_audio != NULL && g_track != NULL && !MIX_TrackPlaying(g_track) && !MIX_TrackPaused(g_track))
	{
		stop_music();
		if (g_notifyCmd != NULL && g_interp != NULL)
		{
			Tcl_EvalEx(g_interp, g_notifyCmd, -1, TCL_EVAL_GLOBAL);
		}
	}
	return 1;
}

static void SDLCALL TrackStoppedCB(void *userdata, MIX_Track *track)
{
	MusicNotifyEvent *evPtr;

	(void) userdata;
	(void) track;

	if (g_stopping || g_tclThread == NULL) return;

	evPtr = (MusicNotifyEvent *) ckalloc(sizeof(MusicNotifyEvent));
	evPtr->header.proc = NotifyEventProc;
	evPtr->header.nextPtr = NULL;
	Tcl_ThreadQueueEvent(g_tclThread, (Tcl_Event *) evPtr, TCL_QUEUE_TAIL);
	Tcl_ThreadAlert(g_tclThread);
}

static int objcmd_music(ClientData dummy, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	static CONST char *options[] = {
		"play", "stop", "pause", "resume",
		"notify", "length", "position", "state", "issong", "volume", "mute",
		NULL
	};
	enum {
		IDX_PLAY, IDX_STOP, IDX_PAUSE, IDX_RESUME,
		IDX_NOTIFY, IDX_LENGTH, IDX_POSITION, IDX_STATE, IDX_ISSONG, IDX_VOLUME, IDX_MUTE
	} option;

	(void) dummy;

	if (objc < 2)
	{
		Tcl_WrongNumArgs(interp, 1, objv, "option ?arg ...?");
		return TCL_ERROR;
	}

	if (Tcl_GetIndexFromObj(interp, objv[1], options, "option", 0, (int *) &option) != TCL_OK)
	{
		return TCL_ERROR;
	}

	switch (option)
	{
		case IDX_PLAY:
		{
			const char *t;
			Tcl_DString temp;

			if (objc != 3)
			{
				Tcl_WrongNumArgs(interp, 2, objv, "fileName");
				return TCL_ERROR;
			}

			stop_music();

			t = Tcl_GetString(objv[2]);
			Tcl_DStringInit(&temp);
			t = Tcl_TranslateFileName(interp, t, &temp);
			if (t == NULL)
			{
				Tcl_DStringFree(&temp);
				return TCL_ERROR;
			}

			g_audio = MIX_LoadAudio(g_mixer, t, false);
			Tcl_DStringFree(&temp);
			if (g_audio == NULL)
			{
				Tcl_SetObjResult(interp, Tcl_ObjPrintf("SDL3_mixer: %s", SDL_GetError()));
				return TCL_ERROR;
			}

			MIX_SetTrackStoppedCallback(g_track, TrackStoppedCB, NULL);
			apply_gain();

			if (!MIX_SetTrackAudio(g_track, g_audio) || !MIX_PlayTrack(g_track, 0))
			{
				stop_music();
				Tcl_SetObjResult(interp, Tcl_ObjPrintf("SDL3_mixer: %s", SDL_GetError()));
				return TCL_ERROR;
			}
			break;
		}

		case IDX_STOP:
			stop_music();
			break;

		case IDX_PAUSE:
			if (g_audio == NULL)
			{
				Tcl_SetResult(interp, "no current song", TCL_STATIC);
				return TCL_ERROR;
			}
			if (!MIX_TrackPlaying(g_track))
			{
				Tcl_SetResult(interp, "music is not playing", TCL_STATIC);
				return TCL_ERROR;
			}
			if (!MIX_PauseTrack(g_track))
			{
				Tcl_SetObjResult(interp, Tcl_ObjPrintf("SDL3_mixer: %s", SDL_GetError()));
				return TCL_ERROR;
			}
			break;

		case IDX_RESUME:
			if (g_audio == NULL)
			{
				Tcl_SetResult(interp, "no current song", TCL_STATIC);
				return TCL_ERROR;
			}
			if (!MIX_TrackPaused(g_track))
			{
				Tcl_SetResult(interp, "music is not paused", TCL_STATIC);
				return TCL_ERROR;
			}
			if (!MIX_ResumeTrack(g_track))
			{
				Tcl_SetObjResult(interp, Tcl_ObjPrintf("SDL3_mixer: %s", SDL_GetError()));
				return TCL_ERROR;
			}
			break;

		case IDX_NOTIFY:
		{
			const char *t;
			int length;

			if (objc != 3)
			{
				Tcl_WrongNumArgs(interp, 2, objv, "script");
				return TCL_ERROR;
			}
			if (g_notifyCmd != NULL) Tcl_Free(g_notifyCmd);
			t = Tcl_GetStringFromObj(objv[2], &length);
			g_notifyCmd = Tcl_Alloc(length + 1);
			strcpy(g_notifyCmd, t);
			break;
		}

		case IDX_LENGTH:
		{
			Sint64 frames, ms;

			if (g_audio == NULL)
			{
				Tcl_SetResult(interp, "no current song", TCL_STATIC);
				return TCL_ERROR;
			}
			frames = MIX_GetAudioDuration(g_audio);
			ms = (frames > 0) ? MIX_AudioFramesToMS(g_audio, frames) : 0;
			Tcl_SetObjResult(interp, Tcl_NewLongObj((long) (ms / 1000)));
			break;
		}

		case IDX_POSITION:
		{
			Sint64 frames, ms;

			if (g_audio == NULL)
			{
				Tcl_SetResult(interp, "no current song", TCL_STATIC);
				return TCL_ERROR;
			}
			if (objc == 3)
			{
				long sec;
				if (Tcl_GetLongFromObj(interp, objv[2], &sec) != TCL_OK)
					return TCL_ERROR;
				if (sec < 0) sec = 0;
				frames = MIX_TrackMSToFrames(g_track, (Sint64) sec * 1000);
				if (frames < 0 || !MIX_SetTrackPlaybackPosition(g_track, frames))
				{
					Tcl_SetObjResult(interp, Tcl_ObjPrintf("SDL3_mixer: %s", SDL_GetError()));
					return TCL_ERROR;
				}
				break;
			}
			frames = MIX_GetTrackPlaybackPosition(g_track);
			ms = (frames > 0) ? MIX_TrackFramesToMS(g_track, frames) : 0;
			Tcl_SetObjResult(interp, Tcl_NewLongObj((long) (ms / 1000)));
			break;
		}

		case IDX_STATE:
		{
			const char *state = "none";
			if (g_audio != NULL && g_track != NULL)
			{
				if (MIX_TrackPaused(g_track))
					state = "paused";
				else if (MIX_TrackPlaying(g_track))
					state = "playing";
			}
			Tcl_SetObjResult(interp, Tcl_NewStringObj(state, -1));
			break;
		}

		case IDX_ISSONG:
			Tcl_SetObjResult(interp, Tcl_NewBooleanObj(g_audio != NULL));
			break;

		case IDX_VOLUME:
		{
			int vol;
			if (objc == 3)
			{
				if (Tcl_GetIntFromObj(interp, objv[2], &vol) != TCL_OK)
					return TCL_ERROR;
				if (vol < 0) vol = 0;
				if (vol > 100) vol = 100;
				g_volume = vol;
				apply_gain();
				break;
			}
			Tcl_SetObjResult(interp, Tcl_NewIntObj(g_volume));
			break;
		}

		case IDX_MUTE:
		{
			int mute;
			if (objc == 3)
			{
				if (Tcl_GetBooleanFromObj(interp, objv[2], &mute) != TCL_OK)
					return TCL_ERROR;
				g_mute = mute ? 1 : 0;
				apply_gain();
				break;
			}
			Tcl_SetObjResult(interp, Tcl_NewBooleanObj(g_mute));
			break;
		}
	}

	return TCL_OK;
}

static void MusicExitProc(ClientData clientData)
{
	(void) clientData;

	stop_music();
	if (g_notifyCmd != NULL)
	{
		Tcl_Free(g_notifyCmd);
		g_notifyCmd = NULL;
	}
	if (g_track != NULL)
	{
		MIX_DestroyTrack(g_track);
		g_track = NULL;
	}
	if (g_mixer != NULL)
	{
		MIX_DestroyMixer(g_mixer);
		g_mixer = NULL;
	}
	MIX_Quit();
}

int Music_Init(Tcl_Interp *interp)
{
	if (Tcl_InitStubs(interp, "8.5", 0) == NULL)
	{
		return TCL_ERROR;
	}

	if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
	{
		Tcl_SetObjResult(interp, Tcl_ObjPrintf("SDL_InitSubSystem(SDL_INIT_AUDIO): %s", SDL_GetError()));
		return TCL_ERROR;
	}

	if (!MIX_Init())
	{
		Tcl_SetObjResult(interp, Tcl_ObjPrintf("MIX_Init: %s", SDL_GetError()));
		return TCL_ERROR;
	}

	g_mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
	if (g_mixer == NULL)
	{
		MIX_Quit();
		Tcl_SetObjResult(interp, Tcl_ObjPrintf("MIX_CreateMixerDevice: %s", SDL_GetError()));
		return TCL_ERROR;
	}

	g_track = MIX_CreateTrack(g_mixer);
	if (g_track == NULL)
	{
		MIX_DestroyMixer(g_mixer);
		g_mixer = NULL;
		MIX_Quit();
		Tcl_SetObjResult(interp, Tcl_ObjPrintf("MIX_CreateTrack: %s", SDL_GetError()));
		return TCL_ERROR;
	}

	g_interp = interp;
	g_tclThread = Tcl_GetCurrentThread();

	Tcl_CreateObjCommand(interp, "music", objcmd_music, NULL, NULL);
	Tcl_CreateExitHandler(MusicExitProc, NULL);

	return TCL_OK;
}
