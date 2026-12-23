/* SPDX-License-Identifier: LGPL-2.1-or-later */
/*
 * Shared memory between the game parent and its child processes; see bridge.h.
 */
#if 0
#pragma makedep unix
#endif

#include <string.h>

#include "bridge.h"

#define MIC_HOLD   300000000ull    /* how long one request keeps the microphone */
#define VOICE_IDLE 2000000000ull   /* after this, another process may take the slot */

#define load( value )         __atomic_load_n( &(value), __ATOMIC_ACQUIRE )
#define store( value, to )    __atomic_store_n( &(value), to, __ATOMIC_RELEASE )

static int claim_voice( struct ps5_bridge *bridge, uint32_t process, uint64_t now )
{
    int i;

    for (i = 0; i < PS5_BRIDGE_VOICES; i++)
    {
        struct ps5_bridge_voice *voice = &bridge->voices[i];
        uint32_t owner = load( voice->owner );
        uint64_t alive = load( voice->alive );

        if (owner && owner != process && now < alive + VOICE_IDLE) continue;
        if (!__atomic_compare_exchange_n( &voice->owner, &owner, process, 0,
                                          __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE )) continue;
        store( voice->alive, now );
        store( voice->written, load( voice->read ));
        return i;
    }
    return -1;
}

static void put_grain( struct ps5_bridge_voice *voice, const int16_t *grain )
{
    uint64_t written = voice->written;
    int16_t *to = voice->grains[written % PS5_BRIDGE_GRAINS];

    if (grain) memcpy( to, grain, sizeof(voice->grains[0]) );
    else memset( to, 0, sizeof(voice->grains[0]) );
    store( voice->written, written + 1 );
}

int ps5_bridge_play( struct ps5_bridge *bridge, int *slot, uint32_t process,
                     const int16_t *grain, uint64_t now )
{
    struct ps5_bridge_voice *voice;
    uint64_t waiting;

    if (*slot < 0 || load( bridge->voices[*slot].owner ) != process)
        *slot = claim_voice( bridge, process, now );
    if (*slot < 0) return -1;

    voice = &bridge->voices[*slot];
    store( voice->alive, now );
    waiting = voice->written - load( voice->read );
    if (waiting >= PS5_BRIDGE_GRAINS) return PS5_BRIDGE_GRAINS;  /* nobody listens: drop it */
    /* The parent ran dry, or this is the start: put silence in front, so that
     * uneven scheduling of either process is not heard. */
    if (!waiting)
        while (++waiting < PS5_BRIDGE_TARGET) put_grain( voice, NULL );
    else waiting++;
    put_grain( voice, grain );
    return waiting;
}

int ps5_bridge_playing( const struct ps5_bridge *bridge )
{
    int i;

    for (i = 0; i < PS5_BRIDGE_VOICES; i++)
        if (load( bridge->voices[i].written ) != load( bridge->voices[i].read )) return 1;
    return 0;
}

void ps5_bridge_mix( struct ps5_bridge *bridge, float *accumulator )
{
    int i, sample;

    for (i = 0; i < PS5_BRIDGE_VOICES; i++)
    {
        struct ps5_bridge_voice *voice = &bridge->voices[i];
        uint64_t written = load( voice->written ), read = voice->read, waiting = written - read;
        const int16_t *grain;

        if (!waiting) continue;
        /* After a stall, drop the backlog instead of playing it late. */
        if (waiting > 3 * PS5_BRIDGE_TARGET) read = written - PS5_BRIDGE_TARGET;
        grain = voice->grains[read % PS5_BRIDGE_GRAINS];
        for (sample = 0; sample < 2 * PS5_AUDIO_GRAIN; sample++)
            accumulator[sample] += grain[sample] * (1.0f / 32768.0f);
        store( voice->read, read + 1 );
    }
}

void ps5_bridge_want_mic( struct ps5_bridge *bridge, uint64_t now )
{
    store( bridge->mic_wanted, now + MIC_HOLD );
}

int ps5_bridge_mic_wanted( const struct ps5_bridge *bridge, uint64_t now )
{
    return now < load( bridge->mic_wanted );
}

void ps5_bridge_write_mic( struct ps5_bridge *bridge, const int16_t *samples, uint32_t count )
{
    uint64_t written = bridge->mic_written;
    uint32_t i;

    for (i = 0; i < count; i++)
        bridge->mic[(written + i) % PS5_BRIDGE_MIC_FRAMES] = samples[i];
    store( bridge->mic_written, written + count );
}

uint64_t ps5_bridge_mic_position( const struct ps5_bridge *bridge )
{
    return load( bridge->mic_written );
}

uint32_t ps5_bridge_read_mic( const struct ps5_bridge *bridge, uint64_t *position,
                              int16_t *samples, uint32_t count )
{
    uint64_t written = load( bridge->mic_written ), waiting = written - *position;
    uint32_t i;

    /* Too far behind: the writer may be overwriting what would be read. */
    if (waiting > PS5_BRIDGE_MIC_FRAMES / 2)
    {
        waiting = PS5_BRIDGE_MIC_FRAMES / 4;
        *position = written - waiting;
    }
    if (count > waiting) count = waiting;
    for (i = 0; i < count; i++)
        samples[i] = bridge->mic[(*position + i) % PS5_BRIDGE_MIC_FRAMES];
    *position += count;
    return count;
}
