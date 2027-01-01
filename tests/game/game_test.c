#include "game.h"

#include <assert.h>
#include <stdlib.h>

int main(void)
{
    Game game = {0};
    assert(load_courier(&game));
    game.money = 5000;
    assert(trade(&game, true) && game.money == 4900 && game.courier->cargo == 2);
    assert(trade(&game, false) && game.money == 5000 && game.courier->cargo == 1);
    game.money = 99;
    assert(!trade(&game, true) && game.money == 99 && game.courier->cargo == 1);
    assert(trade(&game, false) && !trade(&game, false));

    game.speed = 1.5f;
    for (int i = 0; i < 100; ++i)
        advance(&game, 100, true);
    assert(game.clock > 14.99 && game.clock < 15.01);
    assert(game.stamina == 0 && game.courier->metres > 0);
    for (int i = 0; i < BEACONS; ++i)
        assert(game.beacons[i] == 1000 * (i + 1) + 100);
    advance(&game, 500, false);
    assert(game.stamina == 15);
    game.beacons[3] = 4444;
    advance(&game, 100, true);
    assert(game.beacons[3] == 4445 && game.beacons[4] == 5106);

    uintptr_t cargo = (uintptr_t)&game.courier->cargo;
    volatile float *stamina = &game.stamina;
    assert(load_courier(&game));
    assert(game.generation == 2 && game.courier->cargo == 3);
    assert((uintptr_t)&game.courier->cargo != cargo);
    assert(&game.stamina == stamina && *stamina == 75);
    assert(game.speed == 1 && game.clock == 0);
    game.automatic = true;
    advance(&game, 1000, false);
    assert(game.running && game.stamina == 65);
    advance(&game, 4000, false);
    assert(!game.running && game.stamina == 25);
    advance(&game, 3500, false);
    assert(game.running && game.stamina == 80 && game.courier->metres == 41.25);
    free(game.courier);
}
