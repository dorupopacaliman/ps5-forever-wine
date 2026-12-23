/* SPDX-License-Identifier: LGPL-2.1-or-later */
/*
 * Converts the microphone's 16-kHz mono samples to a recording stream's
 * format. The caller owns storage and serialization; this code performs no
 * allocation or blocking.
 */
#ifndef __WINE_PS5_AUDIO_CAPTURE_H
#define __WINE_PS5_AUDIO_CAPTURE_H

#include <stdint.h>

#include "mixer.h"

enum
{
    PS5_CAPTURE_TAPS = 32,
    PS5_CAPTURE_PHASES = 64,
};

struct ps5_audio_capture
{
    struct ps5_audio_format format;
    uint64_t step, phase;
    float history[PS5_CAPTURE_TAPS];
    float kernel[PS5_CAPTURE_PHASES + 1][PS5_CAPTURE_TAPS];
};

/* The format must pass ps5_audio_mix_format_check. */
void ps5_audio_capture_init( struct ps5_audio_capture *capture,
                             const struct ps5_audio_format *format, uint32_t source_rate );
void ps5_audio_capture_reset( struct ps5_audio_capture *capture );
/* Takes up to *count samples and writes up to room frames. Sets *count to the
 * samples taken and returns the frames written. samples may be NULL for silence. */
uint32_t ps5_audio_capture_convert( struct ps5_audio_capture *capture, const int16_t *samples,
                                    uint32_t *count, uint8_t *frames, uint32_t room );

#endif /* __WINE_PS5_AUDIO_CAPTURE_H */
