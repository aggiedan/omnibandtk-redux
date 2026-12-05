/* File: openal.c */

/* Purpose: OpenAL sound back-end for AngbandTk */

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
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <AL/al.h>
#include <AL/alut.h>
#include "sound-dll.h"

#define DEBUG

#ifdef DEBUG
#include "dbwin.h"
#endif /* DEBUG */

/* Dumb: Call back to the application */
static SoundDoneProc sound_done_hook;

static ALuint s_buffer[8];
static ALuint s_source[8];
static ALboolean s_used[8];

ALboolean SourceIsPlaying(ALuint sid)
{
	ALint state;

	if(alIsSource(sid) == AL_FALSE)
	{
		return AL_FALSE;
	}

	state = AL_INITIAL;
	alGetSourceiv(sid, AL_SOURCE_STATE, &state);
	switch(state)
	{
		case AL_PLAYING:
		case AL_PAUSED:
		  return AL_TRUE;
		default:
		  break;
	}

	return AL_FALSE;
}

/* hook_exit -- Free sound system resources */
static void sound_hook_exit(void)
{
#ifdef DEBUG
	dbwin("sound_hook_exit\n");
#endif /* DEBUG */

	alutExit();
}

/* Free resources on channels that have finished playing */
static void sound_hook_purge(void)
{
	int i;

#ifdef DEBUG
	dbwin("sound_hook_purge\n");
#endif /* DEBUG */

	for (i = 0; i < 8; i++)
	{
		/* */
		if (s_used[i] == AL_FALSE) continue;

		/* */
		if (SourceIsPlaying(s_source[i]) == AL_TRUE) continue;

		/* */
		(*sound_done_hook)(i);
	}
}

/* hook_load -- load sound data */
static SoundData sound_hook_load(char *path, int chan)
{
	ALsizei size;
	ALsizei bits;
	ALsizei freq;
	ALsizei format;
	void *data;

#ifdef DEBUG
	dbwin("sound_hook_load: path=%s chan=%d\n", path, chan);
#endif /* DEBUG */

	if (alutLoadWAV(path, &data, &format, &size, &bits, &freq) != AL_TRUE)
	{
		return 0L;
	}
	alBufferData(s_buffer[chan], format, data, size, freq);
	free(data);

	return (SoundData) (chan + 1);
}

/* hook_play -- Play sound data */
static void sound_hook_play(SoundData snd_data, int chan)
{
#ifdef DEBUG
	dbwin("sound_hook_play chan=%d\n", chan);
#endif /* DEBUG */

	alSourcei(s_source[chan], AL_BUFFER, s_buffer[(int) snd_data - 1]);
	alSourcePlay(s_source[chan]);
	s_used[chan] = AL_TRUE;
}

/* hook_free_data -- Free sound data */
static void sound_hook_free_data(SoundData snd_data, int chan)
{
#ifdef DEBUG
	dbwin("sound_hook_free_data chan=%d\n", chan);
#endif /* DEBUG */

	alSourceStop(s_source[chan]);
	/* alBufferData(NULL,0) */
}

/* hook_free_channel -- Mark a channel as free */
static void sound_hook_free_channel(int chan)
{
#ifdef DEBUG
	dbwin("sound_hook_free_channel chan=%d\n", chan);
#endif /* DEBUG */

	s_used[chan] = AL_FALSE;
}

/* hook_stop -- Stop sound playing */
static void sound_hook_stop(SoundData snd_data, int chan)
{
#ifdef DEBUG
	dbwin("sound_hook_stop chan=%d\n", chan);
#endif /* DEBUG */

	alSourceStop(s_source[chan]);

	(*sound_done_hook)(chan);
}

/* hook_activate -- Claim control of the sound system */
static void sound_hook_activate(int active)
{
#ifdef DEBUG
	dbwin("sound_hook_activate\n");
#endif /* DEBUG */
}

#ifdef PLATFORM_WIN

/* hook_window -- Allow window to play sounds */
static void sound_hook_window(void *hWnd)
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

	/* Initialize OpenAL */
puts("alutInit...");
	alutInit(NULL, 0);
puts("alutInit okay");

	/* Create sound buffers */
	alGenBuffers(8, s_buffer);
#if 0
	{
		fprintf(stderr, "alGenBuffers failed\n");
		return 1;
	}
#endif

puts("alGenBuffers okay");

	/* Create sound sources */
	alGenSources(8, s_source);
#if 0
	{
		fprintf(stderr, "alGenSources failed\n");
		return 1;
	}
#endif

puts("alGenSources okay");

	for (i = 0; i < 8; i++)
	{
		if (!alIsBuffer(s_buffer[i]))
		{
			fprintf(stderr, "alIsBuffer(%d) is FALSE\n", i);
			return 1;
		}
		if (!alIsSource(s_source[i]))
		{
			fprintf(stderr, "alIsSource(%d) is FALSE\n", i);
			return 1;
		}

		/* Set the buffer for this source */
//		alSourcei(s_source[i], AL_BUFFER, s_buffer[i]);

		/* No sound is loaded in this buffer */
		s_used[i] = AL_FALSE;
	}

	/* Hack -- Call back to the application */
	sound_done_hook = doneProc;

	(*stubsPtrPtr) = &soundStubs;

	return 0;
}

