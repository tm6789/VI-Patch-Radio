#ifndef VI_STATION_AUDIO_H
#define VI_STATION_AUDIO_H

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "decoders.h"
#include "resample.h"

enum { VR_INPUT_FRAMES = 2048, VR_QUEUE_FRAMES = 32768 };

/* One owner drives these operations serially. Each folder owns its decoder,
   resampler, stereo samples, and absolute 48 kHz read position. */
struct station_audio {
    vr_dec *decoder;
    rs_t resampler;
    const char *path;
    float *pcm;
    uint64_t frame;
    unsigned rate, channels, head, queued;
    int eof;
};

static void station_close(struct station_audio *s) {
    vr_close(s->decoder);
    rs_close(&s->resampler);
    free(s->pcm);
    memset(s, 0, sizeof *s);
}

static void station_consume(struct station_audio *s, unsigned frames) {
    s->head = (s->head + frames) % VR_QUEUE_FRAMES;
    s->queued -= frames;
    s->frame += frames;
}

static int station_prepare(struct station_audio *s, const char *path, double seconds) {
    uint64_t frame = (uint64_t)(seconds * RS_OUT);
    if (s->decoder && !strcmp(s->path, path) && frame >= s->frame && frame - s->frame <= s->queued) {
        station_consume(s, (unsigned)(frame - s->frame));
        return 1;
    }
    station_close(s);
    s->decoder = vr_open(path, &s->rate, &s->channels);
    if (!s->decoder || s->channels > 8 || rs_open(&s->resampler, s->rate, VR_INPUT_FRAMES)) {
        station_close(s);
        return 0;
    }
    s->pcm = malloc(VR_QUEUE_FRAMES * 2 * sizeof *s->pcm);
    if (!s->pcm) {
        station_close(s);
        return 0;
    }
    s->path = path;
    if (frame && !vr_seek(s->decoder, (uint64_t)(seconds * s->rate))) s->frame = frame;
    return 1;
}

static void station_fill(struct station_audio *s, unsigned target, int16_t *scratch) {
    if (target > VR_QUEUE_FRAMES) target = VR_QUEUE_FRAMES;
    while (s->queued < target) {
        unsigned tail = (s->head + s->queued) % VR_QUEUE_FRAMES;
        unsigned room = target - s->queued;
        if (room > VR_QUEUE_FRAMES - tail) room = VR_QUEUE_FRAMES - tail;
        int n = rs_pull(&s->resampler, s->pcm + tail * 2, (int)room);
        if (n) {
            s->queued += (unsigned)n;
            continue;
        }
        if (s->eof) break;
        long got = vr_read(s->decoder, scratch, VR_INPUT_FRAMES);
        if (got > 0) rs_push(&s->resampler, scratch, got, s->channels);
        else {
            rs_flush(&s->resampler);
            s->eof = 1;
        }
    }
}

static unsigned station_read(struct station_audio *s, float *dst, unsigned frames) {
    if (frames > s->queued) frames = s->queued;
    unsigned first = frames;
    if (first > VR_QUEUE_FRAMES - s->head) first = VR_QUEUE_FRAMES - s->head;
    memcpy(dst, s->pcm + s->head * 2, first * 2 * sizeof *dst);
    memcpy(dst + first * 2, s->pcm, (frames - first) * 2 * sizeof *dst);
    station_consume(s, frames);
    return frames;
}

#endif
