#ifndef VI_STATION_ROUTES_H
#define VI_STATION_ROUTES_H

#include <strings.h>

/* Stable station keys from the Leonida v0.6 two-station capture on 01.002.001.
   The array holds folder indices assigned during discovery, or -1 for missing folders. */
static int station_route_folder(const char *key, const int folders[2]) {
    if (!strcasecmp(key, "0xfd094486")) return folders[0];
    if (!strcasecmp(key, "0x3844b720")) return folders[1];
    return -1;
}

#endif
