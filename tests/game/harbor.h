#ifndef HARBOR_H
#define HARBOR_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "game.h"

enum { WIDTH = 1000, HEIGHT = 620, ACTION_Y = 406, ACTION_H = 54 };
enum { RUN, BUY, SELL, SPEED, LOAD, AUTO, ACTIONS };
enum { ACTION_X = 26, ACTION_PITCH = 160, ACTION_W = 148 };

typedef struct {
    Game game;
    int32_t *sea;
    int look;
    bool locked;
    unsigned clicks;
    unsigned keys;
    volatile int32_t displayed_money;
    const char *notice;
    ULONGLONG notice_end;
} Harbor;

void paint(HDC canvas, const Harbor *harbor);

#endif
