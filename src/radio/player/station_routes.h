#ifndef VI_STATION_ROUTES_H
#define VI_STATION_ROUTES_H

#include <string.h>
#include <strings.h>

enum { STATION_ROUTE_COUNT = 2, STATION_FOLDER_NAME_SIZE = 64 };

/* Station keys observed together in the Leonida v0.6 capture on 01.002.001. */
static const char *const station_route_keys[STATION_ROUTE_COUNT] = {
    "0xfd094486", "0x3844b720"
};

struct station_routes {
    char names[STATION_ROUTE_COUNT][STATION_FOLDER_NAME_SIZE];
    int folders[STATION_ROUTE_COUNT];
    int configured;
};

static int station_route_slot(const char *key, size_t length) {
    for (int i = 0; i < STATION_ROUTE_COUNT; i++) {
        if (length == strlen(station_route_keys[i]) &&
            !strncasecmp(key, station_route_keys[i], length)) return i;
    }
    return -1;
}

/* Returns 1 for a recognized setting, -1 for a name too long, and 0 otherwise.
   An empty name explicitly leaves a station unbound. */
static int station_route_setting(struct station_routes *routes, const char *line) {
    const char prefix[] = "station.";
    if (strncmp(line, prefix, sizeof prefix - 1)) return 0;
    const char *key = line + sizeof prefix - 1;
    const char *equals = strchr(key, '=');
    if (!equals) return 0;
    int slot = station_route_slot(key, (size_t)(equals - key));
    if (slot < 0) return 0;

    routes->configured = 1;
    routes->names[slot][0] = '\0';
    const char *name = equals + 1;
    size_t length = strcspn(name, "\r\n");
    if (length >= sizeof routes->names[slot]) return -1;
    memcpy(routes->names[slot], name, length);
    routes->names[slot][length] = '\0';
    return 1;
}

/* Call for each discovered, nonempty subfolder. */
static void station_route_offer_folder(struct station_routes *routes, const char *name, int folder) {
    if (routes->configured && !strcmp(routes->names[0], routes->names[1])) return;
    for (int i = 0; i < STATION_ROUTE_COUNT; i++) {
        if (routes->folders[i] >= 0) continue;
        if (routes->configured && strcmp(routes->names[i], name)) continue;
        routes->folders[i] = folder;
        break;
    }
}

static int station_route_folder(const char *key, const struct station_routes *routes) {
    int slot = station_route_slot(key, strlen(key));
    return slot < 0 ? -1 : routes->folders[slot];
}

#endif
