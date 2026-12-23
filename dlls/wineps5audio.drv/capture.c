/* SPDX-License-Identifier: LGPL-2.1-or-later */
/*
 * Microphone sample conversion; see capture.h.
 */
#if 0
#pragma makedep unix
#endif

#include <string.h>

#include "capture.h"

#define PHASE_ONE ((uint64_t)1 << 32)
#define PI 3.14159265358979323846

/* This module links no math library. */
static double sine( double x )
{
    double term, sum;
    int i;

    x -= 2 * PI * (double)(int64_t)(x / (2 * PI));
    if (x > PI) x -= 2 * PI;
    else if (x < -PI) x += 2 * PI;
    term = sum = x;
    for (i = 1; i < 12; i++)
    {
        term *= -x * x / ((2 * i) * (2 * i + 1));
        sum += term;
    }
    return sum;
}

/* A windowed sinc: without it, a voice raised from 16 kHz to 48 kHz carries a
 * hissing mirror image of itself above 8 kHz. */
static void make_kernel( struct ps5_audio_capture *capture, double cutoff )
{
    int phase, tap;

    for (phase = 0; phase <= PS5_CAPTURE_PHASES; phase++)
    {
        float *row = capture->kernel[phase];
        double values[PS5_CAPTURE_TAPS], total = 0.0;

        for (tap = 0; tap < PS5_CAPTURE_TAPS; tap++)
        {
            /* Distance from the wanted point to this sample, oldest first. */
            double x = tap - (PS5_CAPTURE_TAPS / 2 - 1) - (double)phase / PS5_CAPTURE_PHASES;
            double at = (x + PS5_CAPTURE_TAPS / 2) / PS5_CAPTURE_TAPS;
            double window = 0.42 - 0.5 * sine( 2 * PI * at + PI / 2 ) + 0.08 * sine( 4 * PI * at + PI / 2 );
            double value = x > -1e-9 && x < 1e-9 ? cutoff : sine( PI * cutoff * x ) / (PI * x);

            values[tap] = value * window;
            total += values[tap];
        }
        for (tap = 0; tap < PS5_CAPTURE_TAPS; tap++) row[tap] = values[tap] / total;
    }
}

void ps5_audio_capture_init( struct ps5_audio_capture *capture,
                             const struct ps5_audio_format *format, uint32_t source_rate )
{
    double cutoff = 0.9;

    memset( capture, 0, sizeof(*capture) );
    capture->format = *format;
    capture->step = ((uint64_t)source_rate << 32) / format->rate;
    if (format->rate < source_rate) cutoff = cutoff * format->rate / source_rate;
    make_kernel( capture, cutoff );
    ps5_audio_capture_reset( capture );
}

void ps5_audio_capture_reset( struct ps5_audio_capture *capture )
{
    memset( capture->history, 0, sizeof(capture->history) );
    capture->phase = PHASE_ONE;
}

static void write_sample( uint8_t *to, const struct ps5_audio_format *format, float value )
{
    int32_t whole;

    if (format->encoding == PS5_AUDIO_FLOAT)
    {
        memcpy( to, &value, sizeof(value) );
        return;
    }
    value = value > 1.0f ? 1.0f : value < -1.0f ? -1.0f : value;
    switch (format->bits)
    {
    case 8:
        *to = (int)(value * 127.0f) + 128;
        break;
    case 16:
        whole = value * 32767.0f;
        to[0] = whole;
        to[1] = whole >> 8;
        break;
    case 24:
        whole = value * 8388607.0f;
        to[0] = whole;
        to[1] = whole >> 8;
        to[2] = whole >> 16;
        break;
    default:
        whole = value * 2147483520.0f;
        to[0] = whole;
        to[1] = whole >> 8;
        to[2] = whole >> 16;
        to[3] = whole >> 24;
        break;
    }
}

uint32_t ps5_audio_capture_convert( struct ps5_audio_capture *capture, const int16_t *samples,
                                    uint32_t *count, uint8_t *frames, uint32_t room )
{
    const struct ps5_audio_format *format = &capture->format;
    uint32_t taken = 0, done = 0, channel, bytes = format->bits / 8u;
    int tap;

    while (done < room)
    {
        const float *low, *high;
        float fraction, value = 0.0f;
        uint32_t row;

        while (capture->phase >= PHASE_ONE && taken < *count)
        {
            memmove( capture->history, capture->history + 1,
                     (PS5_CAPTURE_TAPS - 1) * sizeof(capture->history[0]) );
            capture->history[PS5_CAPTURE_TAPS - 1] = samples ? samples[taken] * (1.0f / 32768.0f) : 0.0f;
            capture->phase -= PHASE_ONE;
            taken++;
        }
        if (capture->phase >= PHASE_ONE) break;

        fraction = (float)(uint32_t)capture->phase * (PS5_CAPTURE_PHASES / 4294967296.0f);
        row = capture->phase * PS5_CAPTURE_PHASES >> 32;
        fraction -= row;
        low = capture->kernel[row];
        high = capture->kernel[row + 1];
        for (tap = 0; tap < PS5_CAPTURE_TAPS; tap++)
            value += capture->history[tap] * (low[tap] + (high[tap] - low[tap]) * fraction);
        for (channel = 0; channel < format->channels; channel++)
            write_sample( frames + channel * bytes, format, value );
        frames += format->block_align;
        done++;
        capture->phase += capture->step;
    }
    *count = taken;
    return done;
}
