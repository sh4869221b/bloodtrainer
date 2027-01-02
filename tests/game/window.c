#include "harbor.h"

#include <stdlib.h>

static Harbor harbor;
static HDC canvas;
static HBITMAP image, original;
static RECT windowed;
static bool fullscreen, key_run, mouse_run;
static ULONGLONG last_frame;
static const int keys[ACTIONS] = {VK_SPACE, 'B', 'S', 'T', 'L', 'A'};

static RECT viewport(HWND window)
{
    RECT r;
    GetClientRect(window, &r);
    int w = r.right, h = r.bottom;
    if (w * HEIGHT > h * WIDTH)
        w = h * WIDTH / HEIGHT;
    else
        h = w * HEIGHT / WIDTH;
    r.left = (r.right - w) / 2;
    r.top = (r.bottom - h) / 2;
    r.right = r.left + w;
    r.bottom = r.top + h;
    return r;
}

static void lock_pointer(HWND window, bool lock)
{
    if (lock && GetForegroundWindow() == window) {
        RECT r = viewport(window);
        MapWindowPoints(window, NULL, (POINT *)&r, 2);
        harbor.locked = ClipCursor(&r) != 0;
    } else if (harbor.locked) {
        ClipCursor(NULL);
        harbor.locked = false;
        harbor.look = 0;
    }
}

static void toggle_fullscreen(HWND window)
{
    lock_pointer(window, false);
    RECT bounds;
    if (fullscreen) {
        bounds = windowed;
    } else {
        MONITORINFO monitor = {.cbSize = sizeof monitor};
        if (!GetMonitorInfoA(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &monitor))
            return;
        GetWindowRect(window, &windowed);
        bounds = monitor.rcMonitor;
    }
    fullscreen = !fullscreen;
    SetWindowLongPtrA(window, GWL_STYLE, (fullscreen ? WS_POPUP : WS_OVERLAPPEDWINDOW) | WS_VISIBLE);
    SetWindowPos(window, NULL, bounds.left, bounds.top, bounds.right - bounds.left,
                 bounds.bottom - bounds.top, SWP_FRAMECHANGED | SWP_NOZORDER);
}

static void act(int action)
{
    Game *game = &harbor.game;
    const char *notice = NULL;
    switch (action) {
    case BUY:
        notice = trade(game, true) ? "Cargo bought   -100" : "Cannot buy cargo";
        break;
    case SELL:
        notice = trade(game, false) ? "Cargo sold   +100" : "Cannot sell cargo";
        break;
    case SPEED:
        change_speed(game);
        break;
    case LOAD:
        notice = load_courier(game) ? "Next courier loaded" : "Load failed";
        break;
    case AUTO:
        game->automatic = !game->automatic;
        break;
    }
    harbor.notice = notice;
    harbor.notice_end = GetTickCount64() + 1500;
}

static LRESULT CALLBACK events(HWND window, UINT message, WPARAM w, LPARAM l)
{
    switch (message) {
    case WM_TIMER: {
        ULONGLONG now = GetTickCount64();
        advance(&harbor.game, now - last_frame, key_run || mouse_run);
        last_frame = now;
        if (now >= harbor.notice_end)
            harbor.notice = NULL;
        InvalidateRect(window, NULL, FALSE);
        return 0;
    }
    case WM_KEYDOWN:
        if (l & (1L << 30))
            return 0;
        ++harbor.keys;
        if (w == VK_ESCAPE) {
            if (harbor.locked)
                lock_pointer(window, false);
            else
                DestroyWindow(window);
        } else if (w == VK_F11) {
            toggle_fullscreen(window);
        } else if (w == 'V') {
            lock_pointer(window, !harbor.locked);
        } else if (w == VK_SPACE) {
            key_run = true;
        } else {
            for (int i = BUY; i < ACTIONS; ++i)
                if (w == (WPARAM)keys[i])
                    act(i);
        }
        return 0;
    case WM_KEYUP:
        if (w == VK_SPACE)
            key_run = false;
        return 0;
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN: {
        RECT v = viewport(window);
        if (IsRectEmpty(&v))
            return 0;
        int x = ((short)LOWORD(l) - v.left) * WIDTH / (v.right - v.left);
        int y = ((short)HIWORD(l) - v.top) * HEIGHT / (v.bottom - v.top);
        if (harbor.locked)
            harbor.look = (x - WIDTH / 2) / 3;
        if (message == WM_MOUSEMOVE)
            return 0;
        ++harbor.clicks;
        if (x >= ACTION_X && y >= ACTION_Y && y < ACTION_Y + ACTION_H) {
            int index = (x - ACTION_X) / ACTION_PITCH;
            if (index < ACTIONS && (x - ACTION_X) % ACTION_PITCH < ACTION_W) {
                if (index == RUN) {
                    mouse_run = true;
                    SetCapture(window);
                } else {
                    act(index);
                }
            }
        }
        return 0;
    }
    case WM_LBUTTONUP:
        if (mouse_run)
            ReleaseCapture();
        mouse_run = false;
        return 0;
    case WM_CAPTURECHANGED:
        mouse_run = false;
        return 0;
    case WM_KILLFOCUS:
        key_run = mouse_run = false;
        if (GetCapture() == window)
            ReleaseCapture();
        lock_pointer(window, false);
        return 0;
    case WM_MOVE:
    case WM_SIZE:
        if (harbor.locked)
            lock_pointer(window, false);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC out = BeginPaint(window, &ps);
        RECT v = viewport(window);
        if (!IsRectEmpty(&v)) {
            harbor.displayed_money = harbor.game.money;
            paint(canvas, &harbor);
            ExcludeClipRect(out, v.left, v.top, v.right, v.bottom);
            FillRect(out, &ps.rcPaint, GetStockObject(BLACK_BRUSH));
            SelectClipRgn(out, NULL);
            StretchBlt(out, v.left, v.top, v.right - v.left, v.bottom - v.top,
                       canvas, 0, 0, WIDTH, HEIGHT, SRCCOPY);
        }
        EndPaint(window, &ps);
        return 0;
    }
    case WM_DESTROY:
        lock_pointer(window, false);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(window, message, w, l);
}

static int play(void)
{
    HINSTANCE instance = GetModuleHandleA(NULL);
    WNDCLASSA wc = {.lpfnWndProc = events, .hInstance = instance,
                    .hCursor = LoadCursorA(NULL, IDC_ARROW), .lpszClassName = "HarborRelay"};
    if (!RegisterClassA(&wc))
        return 1;
    RECT r = {0, 0, WIDTH, HEIGHT};
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    HWND window = CreateWindowA(wc.lpszClassName, "Harbor Relay  /  " DESTINATION "  " PRODUCT_VERSION,
                                WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                                r.right - r.left, r.bottom - r.top, NULL, NULL, instance, NULL);
    if (!window)
        return 1;
    HDC out = GetDC(window);
    canvas = CreateCompatibleDC(out);
    image = CreateCompatibleBitmap(out, WIDTH, HEIGHT);
    ReleaseDC(window, out);
    if (!canvas || !image)
        return 1;
    original = SelectObject(canvas, image);
    last_frame = GetTickCount64();
    if (!SetTimer(window, 1, 16, NULL))
        return 1;
    ShowWindow(window, SW_SHOW);
    MSG message;
    int status;
    while ((status = GetMessageA(&message, NULL, 0, 0)) > 0) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
    SelectObject(canvas, original);
    DeleteObject(image);
    DeleteDC(canvas);
    return status < 0;
}

void start(void)
{
    SetProcessDPIAware();
    harbor.sea = VirtualAlloc(NULL, SCAN_WORDS * sizeof(int32_t),
                              MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!harbor.sea || !load_courier(&harbor.game)) {
        MessageBoxA(NULL, "Could not allocate the course", "Harbor Relay", MB_ICONERROR);
        ExitProcess(1);
    }
    // Touch every word of the scan course, including pages outside the visible bay.
    for (uint32_t i = 0; i < SCAN_WORDS; ++i)
        harbor.sea[i] = (int32_t)(i * 1664525u + 1013904223u);
    int status = play();
    free(harbor.game.courier);
    VirtualFree(harbor.sea, 0, MEM_RELEASE);
    ExitProcess(status);
}
