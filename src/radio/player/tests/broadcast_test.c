#include <assert.h>

#include "../broadcast.h"

static double track_duration(int track) {
    static const double lengths[] = {10, 20, 60, -1, 5, 15};
    return lengths[track];
}

static void test_independent_folders(void) {
    const int station_a[] = {0, 1};
    const int station_b[] = {2};
    const int station_c[] = {3, 4, 5};
    int pos_a = 0, pos_b = 0, pos_c = 1;
    double offset_a = 2, offset_b = 17, offset_c = 1;

    /* All three stations use the same elapsed game time and each resolves its own track and offset. */
    vr_broadcast_advance(station_a, 2, &pos_a, &offset_a, 38, track_duration);
    vr_broadcast_advance(station_b, 1, &pos_b, &offset_b, 38, track_duration);
    vr_broadcast_advance(station_c, 3, &pos_c, &offset_c, 38, track_duration);
    assert(pos_a == 1 && offset_a == 0);
    assert(pos_b == 0 && offset_b == 55);
    assert(pos_c == 2 && offset_c == 14);

    /* Returning to C crosses the loop boundary and skips its unreadable first track. */
    vr_broadcast_advance(station_c, 3, &pos_c, &offset_c, 1.25, track_duration);
    assert(pos_c == 1 && offset_c == 0.25);
    assert(pos_a == 1 && offset_a == 0);
    assert(pos_b == 0 && offset_b == 55);

    const int unreadable[] = {3};
    int pos = 0;
    double offset = 0;
    vr_broadcast_advance(unreadable, 1, &pos, &offset, 48 * 60 * 60, track_duration);
    assert(pos == 0 && offset == 0);
}

static void test_broadcast_clock(void) {
    struct vr_broadcast_clock clock = {0};

    vr_broadcast_sample(&clock, UINT32_MAX - 24, 1);
    vr_broadcast_sample(&clock, 75, 1);
    assert(clock.elapsed_ms == 100);

    vr_broadcast_sample(&clock, 75, 1);
    vr_broadcast_sample(&clock, 1075, 0);
    assert(clock.elapsed_ms == 100);
    vr_broadcast_sample(&clock, 1325, 1);
    assert(clock.elapsed_ms == 350);

    vr_broadcast_sample(&clock, 15, 1);
    assert(clock.elapsed_ms == 350);
    vr_broadcast_sample(&clock, 42, 1);
    assert(clock.elapsed_ms == 377);

    clock.valid = 0;
    vr_broadcast_sample(&clock, 1000, 1);
    assert(clock.elapsed_ms == 377);
    vr_broadcast_sample(&clock, 1500, 1);
    assert(clock.elapsed_ms == 877);
}

int main(void) {
    test_independent_folders();
    test_broadcast_clock();
    return 0;
}
