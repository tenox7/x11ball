/* sound.h - sound effects and music: functions that do nothing. ANSI C89.
   From Sound.h (class Sound) and midi.h (class midi).

   X11BALL has no sound. The game calls these functions as the C++ game
   did; they do nothing. sound_LoadWaveFile returns NULL; sound_PlaySound
   accepts NULL. The duration of a sound comes from the WAV header, which
   loader.c reads itself. The MIDI file structs of midi.h are gone. */

#ifndef SOUND_H
#define SOUND_H

#include "maths.h"

/* A sound effect: 16-bit mono samples at SOUND_MIX_RATE. */
struct WaveSample
{
	i16 *Data;
	u32 Length;
};

struct ChannelInfo
{
	int TimeStamp;
	vector2 Position;
};

#define SOUND_MIX_RATE 22050 /* Sound::MixRate */

/* class Sound. Channels (a std::vector) is gone. */
/* Init(audioEnabled, channels, enableFlag, volume): returns 1, so that the
   game keeps the Sounds option. */
int sound_Init(int audioEnabled, int channels, int enableFlag, int volume);
void sound_Enable(int enableFlag);
void sound_Activate(void);
void sound_Deactivate(void);
void sound_Close(void);
void sound_PlaySound(WaveSample *wavePtr, int time, TPinballComponent *soundSource, const char *info);
WaveSample *sound_LoadWaveFile(const char *lpName); /* returns NULL */
void sound_FreeSound(WaveSample *wave);
void sound_SetChannels(int channels);
void sound_SetVolume(int volume);

enum MidiTracks
{
	MidiTracks_None = 0,
	MidiTracks_Track1 = 1,
	MidiTracks_Track2 = 2,
	MidiTracks_Track3 = 3
};

/* class midi. OnMciNotify is gone. */
int midi_music_init(int enabled, int volume); /* returns 1 */
void midi_music_shutdown(void);
void midi_music_play(void);
void midi_music_stop(void);
void midi_SetVolume(int volume);
/* play_track(MidiTracks track, bool replay): returns 0 */
int midi_play_track(int track, int replay);
int midi_get_active_track(void); /* MidiTracks_None */

#endif
