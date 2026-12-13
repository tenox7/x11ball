/* sound.c - sound effects and music that do nothing (no audio device).
   Converted from Sound.cpp and midi.cpp of SpaceCadetPinball. */

#include "sound.h"

/* class Sound */

/* Returns 1, so that the game keeps Options.Sounds (C++ returned
   DeviceOpen). */
int sound_Init(int audioEnabled, int channels, int enableFlag, int volume)
{
	(void)audioEnabled;
	(void)channels;
	(void)enableFlag;
	(void)volume;
	return 1;
}

void sound_Enable(int enableFlag)
{
	(void)enableFlag;
}

void sound_Activate(void)
{
}

void sound_Deactivate(void)
{
}

void sound_Close(void)
{
}

void sound_PlaySound(WaveSample *wavePtr, int time, TPinballComponent *soundSource, const char *info)
{
	(void)wavePtr;
	(void)time;
	(void)soundSource;
	(void)info;
}

/* No sound data: loader.c reads the duration from the WAV header itself,
   and keeps NULL as the sound (C++ did the same without a device). */
WaveSample *sound_LoadWaveFile(const char *lpName)
{
	(void)lpName;
	return NULL;
}

void sound_FreeSound(WaveSample *wave)
{
	(void)wave;
}

void sound_SetChannels(int channels)
{
	(void)channels;
}

void sound_SetVolume(int volume)
{
	(void)volume;
}

/* class midi */

/* Returns 1, so that the game keeps Options.Music (C++ returned 0 when
   there was no music track). */
int midi_music_init(int enabled, int volume)
{
	(void)enabled;
	(void)volume;
	return 1;
}

void midi_music_shutdown(void)
{
}

void midi_music_play(void)
{
}

void midi_music_stop(void)
{
}

void midi_SetVolume(int volume)
{
	(void)volume;
}

int midi_play_track(int track, int replay)
{
	(void)track;
	(void)replay;
	return 0;
}

int midi_get_active_track(void)
{
	return MidiTracks_None;
}
