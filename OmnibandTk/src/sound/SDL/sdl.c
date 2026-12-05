/* File: sdl.c */

/* Purpose: SDL mixer sound back-end for AngbandTk */

/*
 * Copyright (c) 1997-2001 Tim Baker
 *
 * This software may be copied and distributed for educational, research, and
 * not for profit purposes provided that this copyright and statement are
 * included in all such copies.
 */

#ifdef PLATFORM_WIN
#include <windows.h>
#endif /* PLATFORM_WIN */
#include <SDL/SDL.h>
#include <SDL/SDL_mixer.h>
#include "sound-dll.h"

#define DEBUG

#ifdef DEBUG
#include "dbwin.h"
#endif /* DEBUG */

/* Dumb: Call back to the application */
static SoundDoneProc sound_done_hook;

Mix_Chunk *s_chunk[8];
int s_used[8];

/* hook_exit -- Free sound system resources */
void sound_hook_exit(void)
{
#ifdef DEBUG
	dbwin("sound_hook_exit\n");
#endif /* DEBUG */

	Mix_CloseAudio();
	SDL_Quit();
}

/* Free resources on channels that have finished playing */
void sound_hook_purge(void)
{
	int i;
	
#ifdef DEBUG
	dbwin("sound_hook_purge\n");
#endif /* DEBUG */

	for (i = 0; i < 8; i++)
	{
		/* No sound here */
		if (!s_used[i]) continue;

		/* Sound is still playing */
		if (Mix_Playing(i)) continue;

		/* Free this channel */
		(*sound_done_hook)(i);
	}
}

/* hook_load -- load sound data */
SoundData sound_hook_load(char *path, SoundId snd_id, int chan)
{
	char path2[1024];

#ifdef DEBUG
	dbwin("sound_hook_load: snd_id=%s chan=%d\n", (char *) snd_id, chan);
#endif /* DEBUG */

	sprintf(path2, "%s/%s", path, (char *) snd_id);
	s_chunk[chan] = Mix_LoadWAV(path2);
	if (s_chunk[chan] == NULL)
	{
		return 0L;
	}

	return (SoundData) s_chunk[chan];
}

/* hook_play -- Play sound data */
void sound_hook_play(SoundData snd_data, int chan)
{
#ifdef DEBUG
	dbwin("sound_hook_play chan=%d\n", chan);
#endif /* DEBUG */

	Mix_PlayChannel(chan, (Mix_Chunk *) snd_data, 0);
	s_used[chan] = 1;
}

/* hook_free_data -- Free sound data */
void sound_hook_free_data(SoundData snd_data, int chan)
{
#ifdef DEBUG
	dbwin("sound_hook_free_data chan=%d\n", chan);
#endif /* DEBUG */

	Mix_HaltChannel(chan);
	Mix_FreeChunk((Mix_Chunk *) snd_data);
	s_chunk[chan] = NULL;
}

/* hook_free_channel -- Mark a channel as free */
void sound_hook_free_channel(int chan)
{
#ifdef DEBUG
	dbwin("sound_hook_free_channel chan=%d\n", chan);
#endif /* DEBUG */

	s_used[chan] = 0;
}

/* hook_stop -- Stop sound playing */
void sound_hook_stop(SoundData snd_data, int chan)
{
#ifdef DEBUG
	dbwin("sound_hook_stop chan=%d\n", chan);
#endif /* DEBUG */

	Mix_HaltChannel(chan);

	(*sound_done_hook)(chan);
}

/* hook_activate -- Claim control of the sound system */
void sound_hook_activate(int active)
{
#ifdef DEBUG
	dbwin("sound_hook_activate\n");
#endif /* DEBUG */
}

#ifdef PLATFORM_WIN

/* hook_window -- Allow window to play sounds */
void sound_hook_window(HWND hWnd)
{
#ifdef DEBUG
	dbwin("sound_hook_window\n");
#endif /* DEBUG */
}

#endif /* PLATFORM_WIN */

SoundStubs soundStubs = {
	sound_hook_activate,
	sound_hook_exit,
	sound_hook_free_channel,
	sound_hook_free_data,
	sound_hook_load,
	sound_hook_play,
	sound_hook_purge,
	sound_hook_stop,
#ifdef PLATFORM_WIN
	sound_hook_window
#endif /* PLATFORM_WIN */
};

/* hook_init -- Initialize sound channels */
int Sound_Init(SoundStubs **stubsPtrPtr, SoundDoneProc doneProc)
{
	int i;

#ifdef DEBUG
	dbwin("sound_hook_init\n");
#endif /* DEBUG */

	if (SDL_Init(SDL_INIT_AUDIO) < 0)
	{
		fprintf(stderr, "SDL_Init() failed: %s\n", SDL_GetError());
		return 1;
	}

	if (Mix_OpenAudio(22050, AUDIO_S16, 2, 4096) < 0)
	{
		fprintf(stderr, "Mix_OpenAudio() failed: %s\n", SDL_GetError());
		return 1;
	}

	for (i = 0; i < 8; i++)
	{
		s_used[i] = 0;
		s_chunk[i] = NULL;
	}

	/* Hack -- Call back to the application */
	sound_done_hook = doneProc;

	(*stubsPtrPtr) = &soundStubs;

	return 0;
}

