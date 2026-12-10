#ifndef DOGALIVE_AUDIO_H
#define DOGALIVE_AUDIO_H
#include <stdbool.h>
bool DA_AudioInit(void);
void DA_SfxPlay(unsigned cue);
void DA_AudioSelect(int track,bool paused);
void DA_AudioPump(void);
#endif
