#include "harbor.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

enum { SMALL, BODY, TITLE, NUMBER };
enum { INK = 0x101c31, PANEL = 0x1c304b, MUTED = 0xa0b8ca, PAPER = 0xfff6df,
       GOLD = 0xffc451, MINT = 0x60e1c1, CORAL = 0xf87954 };
static HDC dc;
static HFONT fonts[4];

static COLORREF rgb(unsigned hex)
{
    return RGB(hex >> 16, hex >> 8, hex);
}

static void box(int x, int y, int w, int h, unsigned color)
{
    RECT r = {x, y, x + w, y + h};
    SetDCBrushColor(dc, rgb(color));
    FillRect(dc, &r, GetStockObject(DC_BRUSH));
}

static void disc(int x, int y, int radius, unsigned color)
{
    SetDCBrushColor(dc, rgb(color));
    Ellipse(dc, x - radius, y - radius, x + radius, y + radius);
}

static void triangle(int x, int y, int a, int b, int c, int d, int color)
{
    POINT points[] = {{x, y}, {a, b}, {c, d}};
    SetDCBrushColor(dc, rgb(color));
    Polygon(dc, points, 3);
}

static void text(int x, int y, int face, int color, const char *format, ...)
{
    char value[100];
    va_list args;
    va_start(args, format);
    vsnprintf(value, sizeof value, format, args);
    va_end(args);
    SetTextColor(dc, rgb(color));
    SelectObject(dc, fonts[face]);
    TextOutA(dc, x, y, value, (int)strlen(value));
}

static void lighthouse(int x, int y)
{
    triangle(x - 62, y, x - 15, y - 20, x + 64, y, 0x344b68);
    box(x - 13, y - 71, 26, 62, 0xffe3b7);
    box(x - 13, y - 49, 26, 15, 0xe6614e);
    box(x + 5, y - 71, 8, 62, 0x67415f);
    box(x - 4, y - 24, 8, 15, INK);
    box(x - 20, y - 77, 40, 7, INK);
    box(x - 12, y - 93, 24, 16, INK);
    box(x - 8, y - 91, 16, 11, 0xffef99);
    triangle(x - 18, y - 93, x, y - 106, x + 18, y - 93, 0xc64b46);
    box(x - 1, y - 112, 2, 7, INK);
}

static void coast(const Harbor *h)
{
    const Game *g = &h->game;
    int scroll = (int)(g->courier->metres * 24) + h->look;
    int drift = (int)(g->clock * 4);
    // Distant clouds and coastline move more slowly than the pier.
    for (int i = 0; i < 46; ++i) {
        unsigned sky = ROUTE == 1 ? ((74 + i * 4) << 16) | (179 << 8) | (220 - i * 2)
                                  : ((111 + i * 3) << 16) | ((88 + i * 2) << 8) | (174 - i);
        box(0, 54 + i * 4, WIDTH, 4, sky);
    }
    disc(714, 206, 46, 0xffefab);
    for (int i = 0; i < 7; ++i) {
        int x = (i * 213 + 1400 - (drift + scroll / 12) % 1400) % 1400 - 200;
        int y = 146 + i * 43 % 53;
        box(x, y, 112, 5, 0xffe7b2);
        box(x + 21, y - 6, 59, 6, 0xffe7b2);
        box(x + 41, y - 10, 21, 4, 0xffe7b2);
        box(x + 119, y, 18, 4, 0xffe7b2);
    }
    for (int i = -1; i < 10; ++i) {
        int x = i * 138 - (scroll / 16) % 138;
        triangle(x - 100, 237, x + 48, 181 + (i + 1) * 23 % 41, x + 171, 237, 0x89778a);
    }
    for (int i = -1; i < 29; ++i) {
        int x = i * 42 - (scroll / 8) % 42;
        int y = 207 + (i + 1) * 17 % 23;
        box(x, y, 44, 238 - y, 0x495671);
        box(x + 5, y - 5, 16, 6, 0x495671);
        box(x + 9, y + 4, 4, 5, 0xffc071);
        box(x + 19, y + 4, 4, 5, 0xffc071);
    }
    box(0, 236, WIDTH, 72, 0x287590);
    box(0, 236, WIDTH, 9, 0x5198a7);
    for (unsigned i = 0; i < 150; ++i) {
        uint32_t sample = (uint32_t)h->sea[(i + (uint32_t)scroll) % SCAN_WORDS];
        int x = (int)((sample >> 10) % 1040) - 40;
        int y = 239 + (sample >> 23) % 61;
        box(x, y, 9 + sample % 38, 2, i % 4 == 0 ? 0x81c4c4 : 0x4594a8);
    }
    for (int i = 0; i < 15; ++i)
        box(651 + (drift + i * 33) % 76, 237 + 4 * i, 82 - i * 4, 2, 0xffce82);
    lighthouse(869 - h->look / 4, 254);
    int boat = 440 + (int)(g->clock * 7) % 760 - h->look / 3;
    triangle(boat - 30, 254, boat - 2, 208, boat - 2, 254, PAPER);
    triangle(boat + 2, 220, boat + 26, 254, boat + 2, 254, GOLD);
    box(boat - 36, 257, 72, 6, INK);
    box(boat - 28, 263, 53, 4, INK);
    for (int i = -1; i < 11; ++i) {
        int x = i * 116 - scroll % 116;
        box(x, 284, 12, 24, 0x293951);
        box(x - 2, 282, 16, 5, 0xffbe77);
        box(x + 12, 290, 104, 3, 0x445266);
    }
    box(0, 305, WIDTH, 9, 0xffbc78);
    box(0, 314, WIDTH, 12, 0x9f5547);
    box(0, 326, WIDTH, 23, 0x422e40);
    for (int i = -1; i < 24; ++i) {
        int x = i * 48 - scroll % 48;
        box(x, 305, 3, 21, 0x58394a);
        box(x + 5, 307, 15, 2, 0xffdb91);
        box(x + 7, 317, 4, 4, 0x58394a);
        if (i % 3 == 0)
            box(x, 326, 19, 23, 0x754046);
    }
}

static void courier(const Game *g)
{
    int step = g->running ? (int)(g->stride * 4) : 0;
    int x = 267, y = 305 - (step % 4 == 2 ? 4 : 0);
    int jacket = g->generation % 2 ? MINT : CORAL;
    int reach = g->running ? (step < 4 ? step : 8 - step) * 3 : 0;
    box(x - 28, 306, 62, 4, 0x81434a);
    box(x - 11 - reach, y - 19, 10, 16, INK);
    box(x - 12 - reach, y - 6, 16, 6, 0x2a354a);
    box(x + 4 + reach, y - 19, 10, 16, INK);
    box(x + 3 + reach, y - 6, 17, 6, 0x2a354a);
    box(x - 19, y - 47, 36, 30, INK);
    box(x - 14, y - 44, 27, 22, jacket);
    box(x - 6, y - 42, 4, 20, INK);
    box(x + 11, y - 38 + reach, 14, 10, INK);
    box(x + 15, y - 35 + reach, 8, 5, 0xffb67d);
    box(x - 31, y - 43, 21, 23, INK);
    box(x - 28, y - 39, 14, 15, 0xd76a48);
    box(x - 23, y - 39, 4, 15, GOLD);
    box(x - 20, y - 73, 42, 31, INK);
    box(x - 12, y - 64, 31, 17, 0xffbe88);
    box(x + 11, y - 61, 4, 7, INK);
    box(x - 21, y - 76, 41, 12, INK);
    box(x - 15, y - 81, 28, 8, INK);
    box(x - 17, y - 73, 34, 9, GOLD);
    box(x - 11, y - 78, 21, 6, GOLD);
    box(x + 5, y - 68, 25, 5, GOLD);
    box(x - 6, y - 74, 7, 7, PAPER);
    box(x - 19, y - 48, 33, 6, CORAL);
    box(x - 43, y - 50 + step % 3, 26, 5, CORAL);
    box(x - 51, y - 53 + step % 3, 12, 5, CORAL);
}

static void instruments(const Harbor *h)
{
    const Game *g = &h->game;
    box(0, 0, WIDTH, 54, INK);
    box(26, 14, 3, 28, MINT);
    triangle(30, 14, 57, 21, 30, 28, GOLD);
    triangle(30, 27, 48, 32, 30, 37, CORAL);
    text(68, 13, TITLE, PAPER, "HARBOR RELAY");
    box(300, 17, 1, 22, 0x49617a);
    text(322, 18, BODY, MINT, "%s", DESTINATION);
    text(837, 20, BODY, MUTED, "BUILD  " PRODUCT_VERSION);
    box(26, 72, 948, 62, INK);
    box(26, 72, 5, 62, GOLD);
    int columns[] = {202, 330, 610, 775};
    for (int i = 0; i < 4; ++i)
        box(columns[i], 84, 1, 38, 0x3e526a);
    text(49, 81, SMALL, MUTED, "WALLET");
    text(48, 99, NUMBER, GOLD, "%d", h->displayed_money);
    text(223, 81, SMALL, MUTED, "CARGO");
    text(222, 99, NUMBER, PAPER, "%d", g->courier->cargo);
    text(351, 81, SMALL, MUTED, "STAMINA");
    text(351, 99, NUMBER, MINT, "%.1f", g->stamina);
    float energy = g->stamina;
    int width = !(energy > 0) ? 0 : energy >= 100 ? 140 : (int)(energy * 1.4f);
    box(449, 107, 140, 10, PANEL);
    box(449, 107, width, 10, MINT);
    text(632, 81, SMALL, MUTED, "SPEED");
    text(631, 99, NUMBER, PAPER, "%.2fx", g->speed);
    text(799, 81, SMALL, MUTED, "GAME TIME");
    text(798, 99, NUMBER, PAPER, "%02d:%02d.%02d", (int)g->clock / 60,
         (int)g->clock % 60, (int)(g->clock * 100) % 100);
}

static void controls(const Harbor *h)
{
    static const char *const keys[] = {"SPACE", "B", "S", "T", "L", "A"};
    static const char *const labels[] = {"Run", "Buy 100", "Sell 100", "Speed", "Load", "Auto"};
    const Game *g = &h->game;
    box(0, 349, WIDTH, HEIGHT - 349, INK);
    disc(34, 377, 7, g->generation % 2 ? MINT : CORAL);
    text(51, 367, BODY, PAPER, "%s   /   #%03u", g->generation % 2 ? "MIRA" : "FINN", g->generation);
    text(224, 367, BODY, MUTED, "%.1f m", g->courier->metres);
    text(408, 367, BODY, GOLD, "%s", h->notice ? h->notice : g->running ? "Running" : "At rest");
    text(773, 367, BODY, MINT, "%s", g->automatic ? "AUTO   /   5s run + 3s rest" : "Hold SPACE to run");
    for (int i = 0; i < ACTIONS; ++i) {
        int x = ACTION_X + i * ACTION_PITCH;
        bool active = (i == RUN && g->running) || (i == AUTO && g->automatic);
        int accent = active ? MINT : i == RUN ? GOLD : PANEL;
        int fg = accent == PANEL ? PAPER : INK;
        box(x, ACTION_Y, ACTION_W, ACTION_H, accent);
        int key_width = i == RUN ? 58 : 26;
        box(x + 12, ACTION_Y + 14, key_width, 26, INK);
        text(x + 20, ACTION_Y + 20, SMALL, accent == PANEL ? MINT : accent, "%s", keys[i]);
        text(x + key_width + 23, ACTION_Y + 17, BODY, fg, "%s", labels[i]);
    }
    text(26, 483, SMALL, MUTED, "HARBOR BEACONS    /    10 Hz");
    text(819, 483, SMALL, MUTED, "SEA MAP    /    256 MiB");
    for (int i = 0; i < BEACONS; ++i) {
        int x = 26 + i * 96;
        int32_t value = g->beacons[i];
        box(x, 507, 84, 4, PANEL);
        box(x, 507, 10 + (unsigned)value % 75, 4, i % 2 ? 0x629bb8 : MINT);
        text(x, 521, BODY, PAPER, "%d", value);
    }
    box(26, 558, 948, 1, 0x354961);
    text(26, 581, BODY, h->locked ? GOLD : MUTED, "%s",
         h->locked ? "V   Look locked       ESC   Release" : "V   Mouse look       ESC   Exit");
    text(365, 581, BODY, MUTED, "F11   Fullscreen");
    text(728, 581, BODY, MUTED, "Keys  %u       Clicks  %u", h->keys, h->clicks);
}

void paint(HDC canvas, const Harbor *harbor)
{
    dc = canvas;
    if (!fonts[0]) {
        const int sizes[] = {14, 18, 26, 26};
        for (int i = 0; i < 4; ++i)
            fonts[i] = CreateFontA(-sizes[i], 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                   DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                   ANTIALIASED_QUALITY, DEFAULT_PITCH, i == NUMBER ? "Consolas" : "Arial");
        SetBkMode(dc, TRANSPARENT);
        SelectObject(dc, GetStockObject(NULL_PEN));
        SelectObject(dc, GetStockObject(DC_BRUSH));
    }
    coast(harbor);
    courier(&harbor->game);
    instruments(harbor);
    controls(harbor);
}
