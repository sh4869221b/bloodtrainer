#include "game.h"

#include <stdlib.h>

bool load_courier(Game *g)
{
    // Allocate first so the next cargo cannot occupy the outgoing cargo slot.
    Courier *next = calloc(1, sizeof *next);
    if (!next)
        return false;
    uint32_t generation = g->generation + 1;
    next->cargo = generation % 2 ? 1 : 3;
    Courier *previous = g->courier;
    g->generation = 0;
    g->courier = next;
    g->stamina = generation % 2 ? 100 : 75;
    g->money = generation % 2 ? 250 : 400;
    g->speed = 1;
    g->clock = g->stride = g->auto_phase = 0;
    g->beacon_ms = 0;
    g->automatic = g->running = false;
    for (int i = 0; i < BEACONS; ++i)
        g->beacons[i] = 1000 * (i + 1);
    g->generation = generation;
    free(previous);
    return true;
}

bool trade(Game *g, bool buy)
{
    int32_t cash = g->money;
    int32_t cargo = g->courier->cargo;
    if (buy) {
        if (cash < PRICE || cargo == INT32_MAX)
            return false;
        g->money = cash - PRICE;
        g->courier->cargo = cargo + 1;
    } else {
        if (cargo <= 0 || cash > INT32_MAX - PRICE)
            return false;
        g->money = cash + PRICE;
        g->courier->cargo = cargo - 1;
    }
    return true;
}

void change_speed(Game *g)
{
    float speed = g->speed;
    g->speed = speed == 1 ? 1.5f : speed == 1.5f ? 2 : 1;
}

static void travel(Game *g, double dt, bool run)
{
    float energy = g->stamina;
    if (run) {
        double sprint = energy > 0 ? energy / 10.0 : 0;
        double distance = 2.5 * dt + 5 * (sprint < dt ? sprint : dt);
        g->courier->metres += distance;
        g->stride += distance;
        if (g->stride >= 2)
            g->stride -= 2 * (int)(g->stride / 2);
        float left = energy - (float)(dt * 10);
        g->stamina = left > 0 ? left : 0;
    } else if (energy < 100) {
        float restored = energy + (float)(dt * 20);
        g->stamina = restored < 100 ? restored : 100;
    }
}

void advance(Game *g, uint64_t milliseconds, bool run)
{
    // Beacon updates use wall time even when the game clock is accelerated.
    uint64_t elapsed = g->beacon_ms + milliseconds;
    g->beacon_ms = elapsed % 100;
    if (elapsed >= 100) {
        int ticks = (int)(elapsed / 100 % 1000);
        for (int i = 0; i < BEACONS; ++i) {
            int32_t value = g->beacons[i];
            int base = 1000 * (i + 1);
            g->beacons[i] = base + (int)(((int64_t)value - base + ticks) % 1000);
        }
    }

    float speed = g->speed;
    if (!(speed >= 0.25f && speed <= 3))
        return;
    double dt = milliseconds * (double)speed / 1000;
    g->clock += dt;
    if (!g->automatic) {
        g->auto_phase = 0;
        g->running = run;
        travel(g, dt, run);
        return;
    }

    // Split delayed frames at phase boundaries so the reference run is repeatable.
    while (dt > 0) {
        bool sprint = g->auto_phase < 5;
        double remaining = (sprint ? 5 : 8) - g->auto_phase;
        double step = dt < remaining ? dt : remaining;
        travel(g, step, sprint);
        dt -= step;
        g->auto_phase += step;
        if (g->auto_phase >= 8)
            g->auto_phase = 0;
    }
    g->running = g->auto_phase < 5;
}
