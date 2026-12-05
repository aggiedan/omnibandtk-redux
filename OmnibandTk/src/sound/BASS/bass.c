/* File: bass.c */

/* Purpose: BASS sound back-end for AngbandTk */

/*
 * Copyright (c) 1997-2001 Tim Baker
 *
 * This software may be copied and distributed for educational, research, and
 * not for profit purposes provided that this copyright and statement are
 * included in all such copies.
 */

#ifdef __LCC__
#include <mmsystem.h>
#endif

#include <stdio.h>
#include <dsound.h>
#include "bass.h"
#include "sound-dll.h"
#include "dbwin.h"

static HSAMPLE g_sample[8];
static HCHANNEL g_channel[8];
static int g_init = 0, g_self_init = 0;
static int g_start = 0;
static int debug_sound = 1;

/* Dumb: Call back to the application */
static SoundDoneProc sound_done_hook;

void DSError(HRESULT hErr, void *hWnd)
{
	char dserr[256];
	char err[1024];

	switch (hErr)
	{
		case DSERR_ALLOCATED : sprintf(dserr, "DSERR_ALLOCATED"); break;
		case DSERR_CONTROLUNAVAIL : sprintf(dserr, "DSERR_CONTROLUNAVAIL"); break;
		case DSERR_INVALIDPARAM : sprintf(dserr, "DSERR_INVALIDPARAM"); break;
		case DSERR_INVALIDCALL : sprintf(dserr, "DSERR_INVALIDCALL"); break;
		case DSERR_GENERIC : sprintf(dserr, "DSERR_GENERIC"); break;
		case DSERR_PRIOLEVELNEEDED : sprintf(dserr, "DSERR_PRIOLEVELNEEDED"); break;
		case DSERR_OUTOFMEMORY : sprintf(dserr, "DSERR_OUTOFMEMORY"); break;
		case DSERR_BADFORMAT : sprintf(dserr, "DSERR_BADFORMAT"); break;
		case DSERR_UNSUPPORTED : sprintf(dserr, "DSERR_UNSUPPORTED"); break;
		case DSERR_NODRIVER : sprintf(dserr, "DSERR_NODRIVER"); break;
		case DSERR_ALREADYINITIALIZED : sprintf(dserr, "DSERR_ALREADYINITIALIZED"); break;
		case DSERR_NOAGGREGATION : sprintf(dserr, "DSERR_NOAGGREGATION"); break;
		case DSERR_BUFFERLOST : sprintf(dserr, "DSERR_BUFFERLOST"); break;
		case DSERR_OTHERAPPHASPRIO : sprintf(dserr, "DSERR_OTHERAPPHASPRIO"); break;
		case DSERR_UNINITIALIZED : sprintf(dserr, "DSERR_UNINITIALIZED"); break;

		default : sprintf(dserr, "Unknown Error"); break;
	}

	sprintf(err, "DirectSound Error %s", dserr);
	MessageBox(hWnd, err, "Error", MB_OK);
}

void BASS_Error(char *f)
{
	dbwin("%s error %d\n", f, BASS_ErrorGetCode());
}

void sound_hook_exit(void)
{
	if (debug_sound) dbwin("sound_hook_exit\n");

	if (g_init && g_self_init)
		BASS_Free();
}

/* Free resources on channels that have finished playing */
void sound_hook_purge(void)
{
	int i;

	if (debug_sound) dbwin("sound_hook_purge\n");

	for (i = 0; i < 8; i++)
	{
		/* Channel is free */
		if (g_channel[i] == 0) continue;

		/* Sound is playing */
		if (BASS_ChannelIsActive((DWORD) g_channel[i])) continue;

		/* Sound is finished */
		(*sound_done_hook)(i);
	}
}

/* hook_load -- load sound data */
SoundData sound_hook_load(char *path, int chan)
{
	/* Abort if sound was not initialized */
	if (!g_init) return 0L;
	
	if (debug_sound) dbwin("sound_hook_load: path=%s chan=%d\n", path, chan);

	g_sample[chan] = BASS_SampleLoad(FALSE, path, 0, 0, 8, BASS_SAMPLE_VAM);
	return (SoundData) g_sample[chan];
}

/* hook_play -- Play sound data */
void sound_hook_play(SoundData snd_data, int chan)
{
	if (debug_sound) dbwin("sound_hook_play chan=%d\n", chan);

	/* Work around a bug */
	if (!g_start)
	{
		BASS_Start();
		g_start = 1;
	}

	g_channel[chan] = BASS_SamplePlay((HSAMPLE) snd_data);
	if (!g_channel[chan])
	{
		BASS_Error("BASS_SamplePlay");
		(*sound_done_hook)(chan);
	}
}

/* hook_free -- Free sound data */
void sound_hook_free_data(SoundData snd_data, int chan)
{
	if (debug_sound) dbwin("sound_hook_free_data chan=%d\n", chan);

	(void) BASS_SampleStop((HSAMPLE) snd_data);
	BASS_SampleFree((HSAMPLE) snd_data);
	g_sample[chan] = 0;
}

/* hook_free_channel -- Mark a channel as free */
void sound_hook_free_channel(int chan)
{
	if (debug_sound) dbwin("sound_hook_free_channel chan=%d\n", chan);

	g_channel[chan] = 0;
}

/* hook_stop -- Stop sound playing */
void sound_hook_stop(SoundData snd_data, int chan)
{
	if (debug_sound) dbwin("sound_hook_stop chan=%d\n", chan);

	(void) BASS_ChannelStop(g_channel[chan]);
	(*sound_done_hook)(chan);
}

/* hook_activate -- Claim control of the sound system */
void sound_hook_activate(int active)
{
	/* BASS_Pause/Stop/Start ??? */
}

void sound_hook_window(void *hWnd)
{
#if 1 /* Only needed for DirectX < 7 I think */
	HRESULT rval;
	LPDIRECTSOUND ds;

	/* Abort if sound was not initialized */
	if (!g_init) return;
	
	if (debug_sound) dbwin("sound_hook_window\n");

	ds = BASS_GetDSoundObject(BASS_OBJECT_DS);
	if (!ds)
	{
		BASS_Error("BASS_GetDSoundObject");
		return;
	}
	rval = IDirectSound_SetCooperativeLevel(ds, hWnd, DSSCL_NORMAL);
	if (rval != DS_OK) DSError(rval, hWnd);
#endif
}

SoundStubs soundStubs = {
	sound_hook_activate,
	sound_hook_exit,
	sound_hook_free_channel,
	sound_hook_free_data,
	sound_hook_load,
	sound_hook_play,
	sound_hook_purge,
	sound_hook_stop,
	sound_hook_window,
	TRUE /* sound data can be shared by channels */
};

static HINSTANCE ghModule;

BOOL WINAPI DllMain(HINSTANCE hModule, ULONG Reason, LPVOID pv)
{
	switch (Reason)
	{
		case DLL_PROCESS_ATTACH:
			ghModule = hModule;
			break;
	}

	return TRUE;
}

/* hook_init -- Initialize sound channels */
int Sound_Init(SoundStubs **stubsPtrPtr, SoundDoneProc doneProc)
{
	int i;
	HWND hWnd;
	WNDCLASS wc;

	wc.hCursor        = LoadCursor(NULL, IDC_ARROW);
	wc.hIcon          = NULL;
	wc.lpszMenuName   = NULL;
	wc.lpszClassName  = "BASSSoundWindow";
	wc.hbrBackground  = GetStockObject(LTGRAY_BRUSH);
	wc.hInstance      = ghModule;
	wc.style          = 0;
	wc.lpfnWndProc    = DefWindowProc;
	wc.cbWndExtra     = 0;
	wc.cbClsExtra     = 0;

	if (!RegisterClass(&wc))
	{
		MessageBox(NULL, "Sound Error",
			"Could not register window class.", MB_OK);
		return 1;
	}

	/*
	 * You can only play sounds if the active window has a DirectSound
	 * buffer associated with it. Because I don't have any windows yet,
	 * I will create an invisible one here.
	 */
	hWnd = CreateWindow("BASSSoundWindow", "" , WS_DISABLED, 0, 0, 0, 0,
		NULL, NULL, ghModule, NULL);
	if (!hWnd)
	{
		MessageBox(hWnd, "Sound Error",
			"Could not create sound window.", MB_OK);
		return 1;
	}

	if (BASS_GetVersion() != MAKELONG(1,0))
	{
		MessageBox(hWnd, "Sound Error",
			"BASS_GetVersion() is wrong.", MB_OK);
		return 1;
	}

	if (!BASS_Init(-1, 44100, BASS_DEVICE_LEAVEVOL, hWnd))
	{
		if (BASS_ErrorGetCode() != BASS_ERROR_ALREADY)
		{
			MessageBox(hWnd, "Sound Error",
				"Could not initialize sound.", MB_OK);
			return 1;
		}
		g_self_init = 0;
	}
	else
	{
		g_self_init = 1;
	}
	g_init = 1;

	for (i = 0; i < 8; i++)
	{
		g_sample[i] = 0;
		g_channel[i] = 0;
	}

	(*stubsPtrPtr) = &soundStubs;

	/* Hack -- Call back to the application */
	sound_done_hook = doneProc;

	return 0;
}

