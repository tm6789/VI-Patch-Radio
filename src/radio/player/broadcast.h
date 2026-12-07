#ifndef VI_RADIO_BROADCAST_H
#define VI_RADIO_BROADCAST_H

#include <math.h>
#include <stdint.h>

struct vr_broadcast_clock {
    uint64_t elapsed_ms;
    uint32_t last_ms;
    int valid;
};

static inline void vr_broadcast_sample(struct vr_broadcast_clock *clock, uint32_t game_ms, int running) {
    /* Unsigned subtraction handles rollover. Discard large jumps when the game resets its clock. */
    const uint32_t delta = game_ms - clock->last_ms;
    if (clock->valid && running && delta < 6u * 60 * 60 * 1000) clock->elapsed_ms += delta;
    clock->last_ms = game_ms;
    clock->valid = 1;
}

/* Move through one folder's looping playlist. A file with no readable length occupies no broadcast time. */
static inline void vr_broadcast_advance(const int *order, int count, int *position, double *offset,
                                        double seconds, double (*duration)(int)) {
    if (count <= 0 || seconds <= 0) return;

    double time = *offset + seconds;
    int current = *position;
    for (int pass = 0; pass < 2; pass++) {
        double period = 0;
        for (int i = 0; i < count; i++) {
            double length = duration(order[current]);
            if (length > time) {
                *position = current;
                *offset = time;
                return;
            }
            if (length > 0) {
                time -= length;
                period += length;
            }
            current = (current + 1) % count;
        }
        if (period <= 0) return;
        time = fmod(time, period);
    }
    *position = current;
    *offset = 0;
}

#endif
