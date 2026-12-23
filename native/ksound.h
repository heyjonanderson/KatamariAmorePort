/* Sound: the game's own CAF files from the pack (audio/NAME.caf), mixed to 44100 Hz stereo. Nothing here knows about the sound card: the host calls ksound_mix from its audio thread */
#ifndef KSOUND_H
#define KSOUND_H
#include <stddef.h>
#include <stdint.h>
#include "kplay.h"
typedef struct KSound KSound;
int16_t *kcaf_decode(const unsigned char *buf, size_t len, double *rate, int *channels, size_t *frames);
KSound *ksound_open(KFiles *f, void (*lock)(void *, int), void *arg);   /* lock(arg, 1) before and lock(arg, 0) after a change that the audio thread may see */
void ksound_close(KSound *A);                                          /* stop the audio thread first */
void ksound_mix(KSound *A, float *out, int frames);
void ksound_bgm(KSound *A, const char *stem);                          /* the intro (STEM_A) once, then the loop (STEM_B), or STEM alone; NULL stops the music */
void ksound_se(KSound *A, const char *name);
void ksound_talk(KSound *A, int on);                                     /* the King's voice (game_21), for as long as his text is being written */
void ksound_mute(KSound *A, int on);
void ksound_start(KSound *A, const KPlay *P);                          /* a run begins: its music */
void ksound_step(KSound *A, const KPlay *P);                           /* after every kplay_step: the sounds of that frame */
#endif
