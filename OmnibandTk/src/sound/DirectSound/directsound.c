/* File: directsound.c */

/* Purpose: DirectSound sound back-end for AngbandTk */

/*
 * Copyright (c) 1997-2001 Tim Baker
 *
 * This software may be copied and distributed for educational, research, and
 * not for profit purposes provided that this copyright and statement are
 * included in all such copies.
 */

#include <stdio.h>

#ifdef __MINGW32__
#include "wtypes.h" /* dx5 port missing include stuff */
#endif /* __MINGW32__ */

#ifdef __LCC__
#include <mmsystem.h>
#endif

#include <dsound.h>
#include "sound-dll.h"
#include "dbwin.h"

#ifndef DSBCAPS_CTRLDEFAULT /* From Cygwin DX5 headers, not in Borland */
#define DSBCAPS_CTRLDEFAULT 0x000000E0
#endif

static int debug_sound = 0;

/* Source from CDX-1.5 library stuff */

HWND hwnd;

#ifndef E_FAIL

/* These defs from SDK */
#ifdef RC_INVOKED
#define _HRESULT_TYPEDEF_(_sc) _sc
#else // RC_INVOKED
#define _HRESULT_TYPEDEF_(_sc) ((HRESULT)_sc)
#endif // RC_INVOKED
#define E_FAIL                           _HRESULT_TYPEDEF_(0x80004005L)
#define E_INVALIDARG                     _HRESULT_TYPEDEF_(0x80070057L)
#define E_NOTIMPL                        _HRESULT_TYPEDEF_(0x80004001L)
#define E_OUTOFMEMORY                    _HRESULT_TYPEDEF_(0x8007000EL)
#define CLASS_E_NOAGGREGATION            _HRESULT_TYPEDEF_(0x80040110L)

#endif

void DSError(HRESULT hErr, void* hWnd)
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

static LPDIRECTSOUND s_ds = NULL;
static LPDIRECTSOUNDBUFFER s_dsbuffer[8];

struct Waveheader
{
	BYTE        RIFF[4];          // "RIFF"
	DWORD       dwSize;           // Size of data to follow
	BYTE        WAVE[4];          // "WAVE"
	BYTE        fmt_[4];          // "fmt "
	DWORD       dw16;             // 16
	WORD        wOne_0;           // 1
	WORD        wChnls;           // Number of Channels
	DWORD       dwSRate;          // Sample Rate
	DWORD       BytesPerSec;      // Sample Rate
	WORD        wBlkAlign;        // 1
	WORD        BitsPerSample;    // Sample size
	BYTE        DATA[4];          // "DATA"
	DWORD       dwDSize;          // Number of Samples
};
typedef struct Waveheader Waveheader;

BOOL CreateSoundBuffer(
	LPDIRECTSOUNDBUFFER *dsbufferP,
	DWORD dwBufSize,
	DWORD dwFreq,
	DWORD dwBitsPerSample,
	DWORD dwBlkAlign,
	BOOL bStereo)
{
	WAVEFORMATEX pcm;
	DSBUFFERDESC dsbdesc;
	HRESULT rval;

	if (debug_sound) dbwin("CreateSoundBuffer dwBufSize=%ld dwFreq=%ld dwBitsPerSample=%ld dwBlkAlign=%ld\n", dwBufSize, dwFreq, dwBitsPerSample, dwBlkAlign);

	// Set up wave format structure.
	memset(&pcm, 0, sizeof(WAVEFORMATEX));
	pcm.wFormatTag         = WAVE_FORMAT_PCM;      
	pcm.nChannels          = bStereo ? 2 : 1;
	pcm.nSamplesPerSec     = dwFreq;
	pcm.nBlockAlign        = (WORD)dwBlkAlign;
	pcm.nAvgBytesPerSec    = pcm.nSamplesPerSec * pcm.nBlockAlign;
	pcm.wBitsPerSample     = (WORD)dwBitsPerSample;
	pcm.cbSize = 0;

	// Set up DSBUFFERDESC structure.
	memset(&dsbdesc, 0, sizeof(DSBUFFERDESC));
	dsbdesc.dwSize              = sizeof(DSBUFFERDESC);
	dsbdesc.dwFlags             = DSBCAPS_STATIC | DSBCAPS_CTRLDEFAULT | DSBCAPS_GETCURRENTPOSITION2;
	dsbdesc.dwBufferBytes       = dwBufSize; 
	dsbdesc.lpwfxFormat         = &pcm;

	rval = IDirectSound_CreateSoundBuffer(s_ds, &dsbdesc, dsbufferP, NULL);
	if (debug_sound) dbwin("CreateSoundBuffer returned %0lX\n", (long) rval);
	if (rval)
	{
		DSError(rval, hwnd);
		return FALSE;
	}
	return TRUE;
}

BOOL LoadFromFile(LPDIRECTSOUNDBUFFER *dsbufferP, char *fileName)
{
    HMMIO hmmio = NULL;
    MMCKINFO mmckinfoParent;
	MMCKINFO mmckinfoSubchunk;
	DWORD dwFmtSize, dwDataSize;
	WAVEFORMATEX pcm; /* packing problem with PCMWAVEFORMAT! */

	LPVOID pData1;
	DWORD dwData1Size;
	LPVOID pData2;
	DWORD dwData2Size;
	HRESULT rval;

	/* Open the file */	
    if (!(hmmio = mmioOpen(fileName, NULL, MMIO_READ | MMIO_ALLOCBUF)))
	{
		dbwin("couldn't open file %s\n", fileName);
		goto error;
	}

	/* Find "WAVE" chunk */
    mmckinfoParent.fccType = mmioFOURCC('W', 'A', 'V', 'E');
    if (mmioDescend(hmmio, (LPMMCKINFO) &mmckinfoParent, NULL, MMIO_FINDRIFF))
    {
		dbwin("couldn't find WAVE chunk\n");
		goto error;
	}

	/* Find "fmt " chunk */
    mmckinfoSubchunk.ckid = mmioFOURCC('f', 'm', 't', ' ');
    if (mmioDescend(hmmio, &mmckinfoSubchunk, &mmckinfoParent, MMIO_FINDCHUNK))
    {
		dbwin("couldn't find fmt chunk\n");
		goto error;
	}

	/* Get the size of the "fmt " chunk */
    dwFmtSize = mmckinfoSubchunk.cksize;

if (debug_sound) dbwin("dwFmtSize=%ld sizeof(PCM)=%d\n", dwFmtSize, sizeof(PCMWAVEFORMAT));

	/* Read the "fmt " chunk */
    if (mmioRead(hmmio, (HPSTR) &pcm, sizeof(PCMWAVEFORMAT)) != (LONG) sizeof(PCMWAVEFORMAT))
    {
		dbwin("couldn't read fmt chunk\n");
		goto error;
	}

	/* Must be a PCM WAVE file */
    if (pcm.wFormatTag != WAVE_FORMAT_PCM)
    {
		dbwin("WAVE isn't PCM\n");
		goto error;
	}

	/* Ascend out of the "fmt " sub-chunk */
    mmioAscend(hmmio, &mmckinfoSubchunk, 0);

	/* Find the "data" chunk */
    mmckinfoSubchunk.ckid = mmioFOURCC('d', 'a', 't', 'a');
    if (mmioDescend(hmmio, &mmckinfoSubchunk, &mmckinfoParent, MMIO_FINDCHUNK))
    {
		dbwin("couldn't find data chunk\n");
		goto error;
	}

	/* Get the size of the "data" sub-chunk */
    dwDataSize = mmckinfoSubchunk.cksize;

	/* Create the sound buffer */
	if (!CreateSoundBuffer(dsbufferP, dwDataSize, pcm.nSamplesPerSec, pcm.wBitsPerSample, pcm.nBlockAlign, pcm.nChannels > 1))
	{
		dbwin("CreateSoundBuffer failed\n");
		goto error;
	}

	/* Lock the sound buffer */
	rval = IDirectSoundBuffer_Lock(*dsbufferP, 0, dwDataSize, &pData1,
		&dwData1Size, &pData2, &dwData2Size, DSBLOCK_FROMWRITECURSOR);
	if (rval != DS_OK)
	{
		dbwin("couldn't lock buffer\n");
		goto error;
	}

	/* Read the first chunk */
	if (dwData1Size > 0) 
	{
	    if (mmioRead(hmmio, (HPSTR) pData1, dwData1Size) != (LONG) dwData1Size)
	    {
			dbwin("couldn't read first data chunk\n");
			goto error;
		}
	}

	/* Read the second chunk */
	if (dwData2Size > 0) 
	{
	    if (mmioRead(hmmio, (HPSTR) pData2, dwData2Size) != (LONG) dwData2Size)
	    {
			dbwin("couldn't read second data chunk\n");
			goto error;
		}
	}

	rval = IDirectSoundBuffer_Unlock(*dsbufferP, pData1, dwData1Size,
		pData2, dwData2Size);
	if (rval != DS_OK)
	{
		dbwin("couldn't unlock sound buffer\n");
		goto error;
	}

	/* Close the file */
    mmioClose(hmmio, 0);

	/* Success */
	return TRUE;

error:

	/* Close the file */
    if (hmmio) mmioClose(hmmio, 0);

	/* Error */
	return FALSE;
}

LRESULT FAR PASCAL DSWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}

static HINSTANCE ghModule;

BOOL WINAPI DllMain(HINSTANCE hModule, ULONG Reason, LPVOID pv)
{
if (debug_sound) dbwin("DllMain\n");

    switch (Reason)
    {
        case DLL_PROCESS_ATTACH:
			ghModule = hModule;
            break;

        case DLL_PROCESS_DETACH:
            break;

        case DLL_THREAD_DETACH:
            break;

        case DLL_THREAD_ATTACH:
            break;
    }

    return TRUE;
}

/*
 * Platform-specific routines for Win32, the "back end" to the
 * AngbandTk sound system. These are the routines imported by
 * AngbandTk.
 */

/* Dumb: Call back to the application */
static SoundDoneProc sound_done_hook;

void sound_hook_exit(void)
{
	if (s_ds) IDirectSound_Release(s_ds);
}

/* Free resources on channels that have finished playing */
void sound_hook_purge(void)
{
	DWORD status;
	HRESULT rval;
	int i;

	if (debug_sound) dbwin("sound_hook_purge\n");

	for (i = 0; i < 8; i++)
	{
		/* Channel is free */
		if (s_dsbuffer[i] == NULL) continue;

		rval = IDirectSoundBuffer_GetStatus(s_dsbuffer[i], &status);
		if(rval < 0) status = 0;

		/* Channel is playing */
		if((status & DSBSTATUS_PLAYING) == DSBSTATUS_PLAYING) continue;

		/* Sound is finished */
		(*sound_done_hook)(i);
	}
}

/* hook_load -- load sound data */
SoundData sound_hook_load(char *path, int chan)
{
	/* Abort if sound was not initialized */
	if (!s_ds) return 0L;
	
	if (debug_sound) dbwin("sound_hook_load: path=%s chan=%d\n", path, chan);

	if (!LoadFromFile(&s_dsbuffer[chan], path))
	{
		s_dsbuffer[chan] = NULL;
		return 0L;
	}
	return (SoundData) s_dsbuffer[chan];
}

/* hook_play -- Play sound data */
void sound_hook_play(SoundData snd_data, int chan)
{
	HRESULT rval;

	if (debug_sound) dbwin("sound_hook_play chan=%d\n", chan);

	/*
	 * The front-end may pass us the data for a sound if it
	 * is playing on another channel. In that case, we just
	 * duplicate the buffer instead of reading the file again.
	 */
	if (snd_data != (SoundData) s_dsbuffer[chan]) /* s_dsbuffer[chan] == NULL */
	{
		rval = IDirectSound_DuplicateSoundBuffer(s_ds,
			(LPDIRECTSOUNDBUFFER) snd_data, &s_dsbuffer[chan]);
		if (rval != DS_OK) {
			(*sound_done_hook)(chan);
			return;
		}
	}

	rval = IDirectSoundBuffer_Play(s_dsbuffer[chan], 0, 0, 0);
	if (rval != DS_OK)
	{
		(*sound_done_hook)(chan);
	}
}

/* hook_free -- Free sound data */
void sound_hook_free_data(SoundData snd_data, int chan)
{
	if (debug_sound) dbwin("sound_hook_free chan=%d\n", chan);

	(void) IDirectSoundBuffer_Stop(s_dsbuffer[chan]);

	IDirectSoundBuffer_Release(s_dsbuffer[chan]);
	s_dsbuffer[chan] = NULL;
}

/* hook_free_channel -- Mark a channel as free */
void sound_hook_free_channel(int chan)
{
	if (debug_sound) dbwin("sound_hook_free_channel chan=%d\n", chan);

	s_dsbuffer[chan] = NULL;
}

/* hook_stop -- Stop sound playing */
void sound_hook_stop(SoundData snd_data, int chan)
{
	if (debug_sound) dbwin("sound_hook_stop chan=%d\n", chan);

	(void) IDirectSoundBuffer_Stop(s_dsbuffer[chan]);

	(*sound_done_hook)(chan);
}

/* hook_activate -- Claim control of the sound system */
void sound_hook_activate(int active)
{
}

void sound_hook_window(void *hWnd)
{
#if 1 /* Only needed for DirectX < 7 I think */
	HRESULT rval;

	/* Abort if sound was not initialized */
	if (!s_ds) return;
	
	if (debug_sound) dbwin("sound_hook_window\n");

	rval = IDirectSound_SetCooperativeLevel(s_ds, (HWND) hWnd, DSSCL_NORMAL);
	if(rval != DS_OK) DSError(rval, (HWND) hWnd);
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
	TRUE
};

/* hook_init -- Initialize sound channels */
int Sound_Init(SoundStubs **stubsPtrPtr, SoundDoneProc doneProc)
{
	int i;
	HRESULT rval;
	HWND hWnd;
	WNDCLASS wc;

    wc.hCursor        = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon          = NULL;
    wc.lpszMenuName   = NULL;
    wc.lpszClassName  = "DSWindow";
    wc.hbrBackground  = GetStockObject(LTGRAY_BRUSH);
    wc.hInstance      = ghModule;
    wc.style          = 0;
    wc.lpfnWndProc    = DSWndProc;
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
	hWnd = CreateWindow("DSWindow", "" , WS_DISABLED, 0, 0, 0, 0, NULL, NULL,
		ghModule, NULL);
	if (!hWnd)
	{
    	MessageBox(hWnd, "Sound Error",
    		"Could not create sound window.", MB_OK);
		return 1;
	}

	rval = DirectSoundCreate(NULL, &s_ds, NULL);
	if(rval != DS_OK)
	{
		DSError(rval, hWnd);
		return 1;
	}

	rval = IDirectSound_SetCooperativeLevel(s_ds, hWnd, DSSCL_NORMAL);
	if(rval != DS_OK)
	{
		DSError(rval, hWnd);
		return 1;
	}

	for (i = 0; i < 8; i++)
	{
		s_dsbuffer[i] = NULL;
	}

	(*stubsPtrPtr) = &soundStubs;

	/* Hack -- Call back to the application */
	sound_done_hook = doneProc;

	return 0;
}

