/* Compile with decoders.c and -lm. */
#include <assert.h>
#include <stdio.h>
#include <unistd.h>
#include "../station_audio.h"
#include "../station_routes.h"

static void le(FILE *f, unsigned v, unsigned bytes) {
    while (bytes--) {
        assert(fputc(v & 255, f) != EOF);
        v >>= 8;
    }
}

static int sample(int id, unsigned frame) {
    return (int)(frame % 8000) + id;
}

static void make_wav(const char *path, int id, unsigned frames, unsigned rate) {
    FILE *f = fopen(path, "wb");
    assert(f);
    fwrite("RIFF", 1, 4, f); le(f, 36 + frames * 4, 4);
    fwrite("WAVEfmt ", 1, 8, f); le(f, 16, 4); le(f, 1, 2); le(f, 2, 2);
    le(f, rate, 4); le(f, rate * 4, 4); le(f, 4, 2); le(f, 16, 2);
    fwrite("data", 1, 4, f); le(f, frames * 4, 4);
    for (unsigned i = 0; i < frames; i++) {
        le(f, (unsigned)sample(id, i), 2);
        le(f, (unsigned)-sample(id, i), 2);
    }
    assert(!fclose(f));
}

static int16_t scratch[VR_INPUT_FRAMES * 8];

static void check_read(struct station_audio *s, int id, unsigned n) {
    float out[1024 * 2];
    unsigned start = (unsigned)s->frame;
    station_fill(s, VR_QUEUE_FRAMES, scratch);
    assert(station_read(s, out, n) == n);
    for (unsigned i = 0; i < n; i++) {
        assert(out[i * 2] == sample(id, start + i));
        assert(out[i * 2 + 1] == -sample(id, start + i));
    }
}

static void check_route_settings(void) {
    struct station_routes automatic = { .folders = {-1, -1} };
    station_route_offer_folder(&automatic, "Station B", 2);
    station_route_offer_folder(&automatic, "Station A", 1);
    assert(station_route_folder("0xfd094486", &automatic) == 2);
    assert(station_route_folder("0x3844b720", &automatic) == 1);

    struct station_routes missing = { .folders = {-1, -1} };
    assert(station_route_setting(&missing, "station.0xfd094486=Station A") == 1);
    assert(station_route_setting(&missing, "station.0x3844b720=Station B") == 1);
    station_route_offer_folder(&missing, "Unrelated folder", 0);
    station_route_offer_folder(&missing, "Station A", 1);
    assert(station_route_folder("0xfd094486", &missing) == 1);
    assert(station_route_folder("0x3844b720", &missing) == -1);

    struct station_routes duplicate = { .folders = {-1, -1} };
    assert(station_route_setting(&duplicate, "station.0xfd094486=Station A") == 1);
    assert(station_route_setting(&duplicate, "station.0x3844b720=Station A") == 1);
    station_route_offer_folder(&duplicate, "Station A", 1);
    assert(station_route_folder("0xfd094486", &duplicate) == -1);
    assert(station_route_folder("0x3844b720", &duplicate) == -1);
}

int main(void) {
    check_route_settings();
    char dir[] = "/tmp/vi-station-audio-XXXXXX";
    assert(mkdtemp(dir));
    char file_a[80], file_b[80];
    snprintf(file_a, sizeof file_a, "%s/a.wav", dir);
    snprintf(file_b, sizeof file_b, "%s/b.wav", dir);
    struct station_audio a = {0}, b = {0};
    make_wav(file_a, 100, 80003, RS_OUT);
    make_wav(file_b, 14000, 80003, RS_OUT);
    assert(station_prepare(&a, file_a, 0));
    assert(station_prepare(&b, file_b, 0));
    for (int i = 0; i < 70; i++) {
        check_read(&a, 100, 1000);
        check_read(&b, 14000, 512);
    }
    struct station_audio *by_folder[] = {NULL, &a, &b};
    struct station_routes routes = { .folders = {-1, -1} };
    assert(station_route_setting(&routes, "station.0xFD094486=Station A\r\n") == 1);
    assert(station_route_setting(&routes, "station.0x3844b720=Station B\n") == 1);
    station_route_offer_folder(&routes, "Station B", 2);
    station_route_offer_folder(&routes, "Unrelated folder", 0);
    station_route_offer_folder(&routes, "Station A", 1);
    int a_slot = station_route_folder("0xFD094486", &routes);
    int b_slot = station_route_folder("0x3844b720", &routes);
    assert(a_slot == 1 && b_slot == 2);
    check_read(by_folder[a_slot], 100, 4);
    check_read(by_folder[b_slot], 14000, 4);
    assert(station_route_folder("0x12345678", &routes) == -1);
    assert(a.pcm != b.pcm && a.decoder != b.decoder);
    assert(station_prepare(&b, file_b, 1));
    check_read(&b, 14000, 512);
    assert(a.frame == 70004);
    for (int i = 0; i < 9; i++) check_read(&a, 100, 1000);
    check_read(&a, 100, 996);
    check_read(&a, 100, 3);
    station_fill(&a, 100, scratch);
    assert(!a.queued);
    assert(station_prepare(&a, file_a, 0));
    check_read(&a, 100, 512);
    assert(b.frame == 48512);
    station_close(&a);

    /* A different rate exercises independent filter state and the final partial packet. */
    make_wav(file_a, 100, 44100, 44100);
    assert(station_prepare(&a, file_a, 0));
    float out[512 * 2];
    do {
        station_fill(&a, 512, scratch);
    } while (station_read(&a, out, 512));
    assert(a.frame == 48000);
    check_read(&b, 14000, 512);
    station_close(&a);
    station_close(&b);
    assert(!remove(file_a) && !remove(file_b) && !rmdir(dir));
    return 0;
}
