/* SPDX-License-Identifier: LGPL-2.1-or-later */
/*
 * Shared memory between the game parent and its child processes.
 *
 * Only the parent can reach the console's speakers and microphone, but WoW's
 * voice chat runs in a child (WowVoiceProxy.exe). Every process maps the same
 * section: children write what they play and the parent mixes it into its own
 * sound; the parent writes what the microphone hears and any process reads it.
 *
 * Every ring has one writer. Nothing here locks, blocks or allocates, so a
 * process that dies at any point cannot hold up another one. Zero-filled
 * memory is a valid empty bridge. Times are CLOCK_MONOTONIC nanoseconds,
 * which all processes share.
 */
#ifndef __WINE_PS5_AUDIO_BRIDGE_H
#define __WINE_PS5_AUDIO_BRIDGE_H

#include <stdint.h>

#include "mixer.h"

enum
{
    PS5_BRIDGE_MIC_RATE = 16000,
    PS5_BRIDGE_MIC_FRAMES = 8192,   /* 512 ms; a power of two */
    PS5_BRIDGE_VOICES = 4,          /* children that play at the same time */
    PS5_BRIDGE_GRAINS = 32,         /* 171 ms; a power of two */
    PS5_BRIDGE_TARGET = 8,          /* 43 ms between a child and the speakers */
};

struct ps5_bridge_voice
{
    uint32_t owner, reserved;       /* process id of the writer, 0 when free */
    uint64_t alive;                 /* when the writer last wrote */
    uint64_t written, read;         /* grains, ever increasing */
    int16_t grains[PS5_BRIDGE_GRAINS][2 * PS5_AUDIO_GRAIN];
};

struct ps5_bridge
{
    uint64_t mic_wanted;            /* some process records until this time */
    uint64_t mic_written;           /* samples, ever increasing */
    int16_t mic[PS5_BRIDGE_MIC_FRAMES];
    struct ps5_bridge_voice voices[PS5_BRIDGE_VOICES];
};

/* Child: queue one grain. slot is the caller's and starts at -1. Returns the
 * grains now waiting, or -1 when no slot is free. */
int ps5_bridge_play( struct ps5_bridge *bridge, int *slot, uint32_t process,
                     const int16_t *grain, uint64_t now );
/* Parent: whether any child has sound waiting. */
int ps5_bridge_playing( const struct ps5_bridge *bridge );
/* Parent: add one grain of every child to the accumulator. */
void ps5_bridge_mix( struct ps5_bridge *bridge, float *accumulator );

/* Any process: keep the microphone open for a moment. Repeat while recording,
 * so that it closes by itself when the process stops or dies. */
void ps5_bridge_want_mic( struct ps5_bridge *bridge, uint64_t now );
int ps5_bridge_mic_wanted( const struct ps5_bridge *bridge, uint64_t now );
/* Parent: append mono samples. */
void ps5_bridge_write_mic( struct ps5_bridge *bridge, const int16_t *samples, uint32_t count );
/* Any process: read on from the caller's own position. */
uint64_t ps5_bridge_mic_position( const struct ps5_bridge *bridge );
uint32_t ps5_bridge_read_mic( const struct ps5_bridge *bridge, uint64_t *position,
                              int16_t *samples, uint32_t count );

#endif /* __WINE_PS5_AUDIO_BRIDGE_H */
