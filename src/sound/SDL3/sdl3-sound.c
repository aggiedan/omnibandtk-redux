/* File: sdl3-sound.c */
/* Purpose: Cross-platform SDL3 / SDL3_mixer sound effects backend for OmnibandTk Redux */

#ifdef PLATFORM_WIN
#include <windows.h>
#endif

#include <stdio.h>
#include <string.h>
#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>

#include "sound-dll.h"
#include "dbwin.h"

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

static MIX_Mixer *g_mixer = NULL;
static MIX_Track *g_track[MAX_SND_CHANNELS];
static int g_playing[MAX_SND_CHANNELS];
static int g_init = 0;
static int g_volume = 100;
static int debug_sound = 0;
static SoundDoneProc sound_done_hook = NULL;

static void sound_hook_exit(void)
{
	int i;

	if (debug_sound) dbwin("sdl3 sound_hook_exit\n");

	if (!g_init) return;

	for (i = 0; i < MAX_SND_CHANNELS; i++)
	{
		if (g_track[i] != NULL)
		{
			MIX_StopTrack(g_track[i], 0);
			MIX_DestroyTrack(g_track[i]);
			g_track[i] = NULL;
		}
		g_playing[i] = 0;
	}

	if (g_mixer != NULL)
	{
		MIX_DestroyMixer(g_mixer);
		g_mixer = NULL;
	}

	MIX_Quit();
	g_init = 0;
}

static void sound_hook_purge(void)
{
	int i;

	if (!g_init) return;

	for (i = 0; i < MAX_SND_CHANNELS; i++)
	{
		if (!g_playing[i] || g_track[i] == NULL) continue;
		if (MIX_TrackPlaying(g_track[i])) continue;

		g_playing[i] = 0;
		if (sound_done_hook != NULL)
			(*sound_done_hook)(i);
	}
}

static SoundData sound_hook_load(char *path, int chan)
{
	MIX_Audio *audio;

	if (!g_init || g_mixer == NULL || path == NULL) return NULL;
	if (debug_sound) dbwin("sdl3 sound_hook_load: path=%s chan=%d\n", path, chan);

	/* Predecode short SFX samples into memory for low-latency playback */
	audio = MIX_LoadAudio(g_mixer, path, true);
	if (audio == NULL && debug_sound)
	{
		dbwin("MIX_LoadAudio failed for %s: %s\n", path, SDL_GetError());
	}
	return (SoundData) audio;
}

static void sound_hook_play(SoundData snd_data, int chan)
{
	MIX_Audio *audio = (MIX_Audio *) snd_data;

	if (!g_init || audio == NULL || chan < 0 || chan >= MAX_SND_CHANNELS || g_track[chan] == NULL)
	{
		if (sound_done_hook != NULL) (*sound_done_hook)(chan);
		return;
	}

	if (debug_sound) dbwin("sdl3 sound_hook_play chan=%d\n", chan);

	MIX_StopTrack(g_track[chan], 0);
	if (!MIX_SetTrackAudio(g_track[chan], audio) || !MIX_PlayTrack(g_track[chan], 0))
	{
		if (debug_sound) dbwin("MIX_PlayTrack failed: %s\n", SDL_GetError());
		g_playing[chan] = 0;
		if (sound_done_hook != NULL) (*sound_done_hook)(chan);
		return;
	}

	g_playing[chan] = 1;
}

static void sound_hook_free_data(SoundData snd_data, int chan)
{
	MIX_Audio *audio = (MIX_Audio *) snd_data;

	if (debug_sound) dbwin("sdl3 sound_hook_free_data chan=%d\n", chan);

	if (chan >= 0 && chan < MAX_SND_CHANNELS && g_track[chan] != NULL)
	{
		MIX_StopTrack(g_track[chan], 0);
		MIX_SetTrackAudio(g_track[chan], NULL);
		g_playing[chan] = 0;
	}

	if (audio != NULL)
	{
		MIX_DestroyAudio(audio);
	}
}

static void sound_hook_free_channel(int chan)
{
	if (debug_sound) dbwin("sdl3 sound_hook_free_channel chan=%d\n", chan);

	if (chan >= 0 && chan < MAX_SND_CHANNELS && g_track[chan] != NULL)
	{
		MIX_StopTrack(g_track[chan], 0);
		g_playing[chan] = 0;
	}
}

static void sound_hook_stop(SoundData snd_data, int chan)
{
	(void) snd_data;

	if (debug_sound) dbwin("sdl3 sound_hook_stop chan=%d\n", chan);

	if (chan >= 0 && chan < MAX_SND_CHANNELS && g_track[chan] != NULL)
	{
		MIX_StopTrack(g_track[chan], 0);
		g_playing[chan] = 0;
	}

	if (sound_done_hook != NULL)
		(*sound_done_hook)(chan);
}

static void sound_hook_activate(int active)
{
	if (!g_init || g_mixer == NULL) return;

	if (active)
		MIX_ResumeAllTracks(g_mixer);
	else
		MIX_PauseAllTracks(g_mixer);
}

static void sound_hook_volume(int volume)
{
	if (volume < 0) volume = 0;
	if (volume > 100) volume = 100;
	g_volume = volume;

	if (g_init && g_mixer != NULL)
	{
		MIX_SetMixerGain(g_mixer, (float) g_volume / 100.0f);
	}
}

#ifdef PLATFORM_WIN
static void sound_hook_window(void *hWnd)
{
	(void) hWnd;
}
#endif

static SoundStubs soundStubs = {
	sound_hook_activate,
	sound_hook_exit,
	sound_hook_free_channel,
	sound_hook_free_data,
	sound_hook_load,
	sound_hook_play,
	sound_hook_purge,
	sound_hook_stop,
#ifdef PLATFORM_WIN
	sound_hook_window,
#endif
	sound_hook_volume,
	TRUE /* MIX_Audio can be shared across channels */
};

int Sound_Init(SoundStubs **stubsPtrPtr, SoundDoneProc doneProc)
{
	int i;

	sound_done_hook = doneProc;
	(*stubsPtrPtr) = &soundStubs;

	if (g_init) return 0;

	if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
	{
		dbwin("SDL_InitSubSystem(SDL_INIT_AUDIO) failed: %s\n", SDL_GetError());
		return -1;
	}

	if (!MIX_Init())
	{
		dbwin("MIX_Init failed: %s\n", SDL_GetError());
		return -1;
	}

	g_mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
	if (g_mixer == NULL)
	{
		dbwin("MIX_CreateMixerDevice failed: %s\n", SDL_GetError());
		MIX_Quit();
		return -1;
	}

	MIX_SetMixerGain(g_mixer, (float) g_volume / 100.0f);

	for (i = 0; i < MAX_SND_CHANNELS; i++)
	{
		g_track[i] = MIX_CreateTrack(g_mixer);
		g_playing[i] = 0;
	}

	g_init = 1;
	return 0;
}
