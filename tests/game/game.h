#ifndef HARBOR_GAME_H
#define HARBOR_GAME_H

#include <stdbool.h>
#include <stdint.h>

enum { BEACONS = 10, PRICE = 100, SCAN_WORDS = 256 * 1024 * 1024 / 4 };

#include "version.h"

typedef struct {
    volatile int32_t cargo;
    double metres;
} Courier;

typedef struct {
    // The south pier build stores the route clock before the wallet.
#if ROUTE == 2
    double clock;
#endif
    volatile int32_t money;
    volatile float stamina;
    volatile float speed;
#if ROUTE == 1
    double clock;
#endif
    volatile uint32_t generation;
    Courier *volatile courier;
    volatile int32_t beacons[BEACONS];
    unsigned beacon_ms;
    double auto_phase;
    double stride;
    bool automatic;
    bool running;
} Game;

bool load_courier(Game *game);
bool trade(Game *game, bool buy);
void advance(Game *game, uint64_t milliseconds, bool run);
void change_speed(Game *game);

#endif
