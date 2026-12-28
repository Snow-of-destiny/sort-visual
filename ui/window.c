#include <windows.h>
#include <wchar.h>
#include <string.h>

#include "window.h"
#include "app.h"
#include "render.h"
#include "style.h"
#include "../core/sort.h"
#include "../core/recorder.h"
#include "../core/metrics.h"
#include "../datasets.h"

static App g_app;
static unsigned int g_seedCounter = 1;

/* ------------------------------------------------------------------ */
/* 初始化辅助                                                          */
/* ------------------------------------------------------------------ */

static HFONT makeFont(int height, int weight)
{
    return CreateFontW(-height, 0, 0, 0, weight, 0, 0, 0,
                       DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
                       L"Microsoft YaHei UI");
}

static void createUiObjects(App* app)
{
    app->fTitle = makeFont(28, 700);
    app->fH2 = makeFont(18, 700);
    app->fH3 = makeFont(15, 700);
    app->fBody = makeFont(13, 400);
    app->fBodyB = makeFont(13, 700);
    app->fSmall = makeFont(12, 400);
    app->fTiny = makeFont(10, 400);
    app->fNum = makeFont(18, 700);

    app->brWhite = CreateSolidBrush(C_CARD);
    app->brBg = CreateSolidBrush(C_BG);
    app->brCard = CreateSolidBrush(C_CARD);
}

static void destroyUiObjects(App* app)
{
    if (app->fTitle) DeleteObject(app->fTitle);
    if (app->fH2) DeleteObject(app->fH2);
    if (app->fH3) DeleteObject(app->fH3);
    if (app->fBody) DeleteObject(app->fBody);
    if (app->fBodyB) DeleteObject(app->fBodyB);
    if (app->fSmall) DeleteObject(app->fSmall);
    if (app->fTiny) DeleteObject(app->fTiny);
    if (app->fNum) DeleteObject(app->fNum);
    if (app->brWhite) DeleteObject(app->brWhite);
    if (app->brBg) DeleteObject(app->brBg);
    if (app->brCard) DeleteObject(app->brCard);
}

/* ------------------------------------------------------------------ */
/* 状态计算                                                            */
/* ------------------------------------------------------------------ */

static void computeState(App* app)
{
    int i;
    int k;

    memset(app->sorted, 0, sizeof(app->sorted));
    app->pivotIndex = -1;

    if (app->rec == 0) {
        return;
    }

    for (i = 0; i <= app->player.cur && i < app->rec->event_cnt; i++) {
        const StepEvent* e = &app->rec->events[i];

        if (e->kind == EV_PIVOT) {
            app->pivotIndex = e->i;
        } else if (e->kind == EV_SWAP) {
            if (app->pivotIndex == e->i) {
                app->pivotIndex = e->j;
            } else if (app->pivotIndex == e->j) {
                app->pivotIndex = e->i;
            }
        } else if (e->kind == EV_MARK_SORTED) {
            int from = e->i < 0 ? 0 : e->i;
            int to = e->j < 0 ? 0 : e->j;
            for (k = from; k <= to && k < app->n; k++) {
                app->sorted[k] = 1;
            }
            if (app->pivotIndex >= from && app->pivotIndex <= to) {
                app->pivotIndex = -1;
            }
        } else if (e->kind == EV_DONE) {
            if (!app->rec->failed) {
                for (k = 0; k < app->n; k++) {
                    app->sorted[k] = 1;
                }
            }
            app->pivotIndex = -1;
        }
    }
}

/* ------------------------------------------------------------------ */
/* 载入与重建                                                          */
/* ------------------------------------------------------------------ */

static void rebuild(App* app)
{
    int i;

    KillTimer(app->hwnd, TIMER_PLAY);

    if (app->rec != 0) {
        recFree(app->rec);
        app->rec = 0;
    }

    app->rec = recCreate(app->n);
    if (app->rec == 0) {
        wcsncpy(app->errorText, L"事件记录器内存不足，请减小数据规模", 159);
        app->errorText[159] = 0;
        InvalidateRect(app->hwnd, 0, FALSE);
        return;
    }

    for (i = 0; i < app->n; i++) {
        app->work[i] = app->base[i];
    }

    resetMetric(&app->met);

    switch (app->algo) {
    case 1:
        selectSort(app->work, app->n, app->rec, &app->met);
        break;
    case 2:
        insertSort(app->work, app->n, app->rec, &app->met);
        break;
    case 3:
        quickSort(app->work, app->n, app->rec, &app->met);
        break;
    case 4:
        mergeSort(app->work, app->n, app->rec, &app->met);
        break;
    default:
        bubbleSort(app->work, app->n, app->rec, &app->met);
        break;
    }

    playerInit(&app->player, app->rec->event_cnt);
    app->player.speed = app->speed;
    app->truncated = recIsTruncated(app->rec);
    computeState(app);

    InvalidateRect(app->hwnd, 0, FALSE);
}

static void clearCustomEdit(App* app)
{
    SetWindowTextW(app->edit, L"");
    app->errorText[0] = 0;
}

static void loadData(App* app, int regenerate)
{
    wchar_t buf[1024];
    int parsed[MAXN];
    int count = 0;
    unsigned int seed;

    GetWindowTextW(app->edit, buf, 1024);

    if (buf[0] != 0) {
        wchar_t err[160];
        int r = parseCustom(buf, parsed, MAXN, &count, err, 160);
        if (r != 0) {
            wcsncpy(app->errorText, err, 159);
            app->errorText[159] = 0;
            InvalidateRect(app->hwnd, 0, FALSE);
            return;
        }
        app->n = count;
        memcpy(app->base, parsed, (size_t)count * sizeof(int));
        app->loaded = 1;
        app->custom = 1;
        app->errorText[0] = 0;
    } else {
        app->errorText[0] = 0;
        if (regenerate || !app->loaded) {
            app->custom = 0;
            seed = (unsigned int)GetTickCount() ^ (g_seedCounter * 2654435761u);
            g_seedCounter++;
            generateData(app->base, app->n, app->preset, seed);
            app->loaded = 1;
        }
    }

    rebuild(app);
}

/* ------------------------------------------------------------------ */
/* 播放控制                                                            */
/* ------------------------------------------------------------------ */

static void startPlayTimer(App* app)
{
    KillTimer(app->hwnd, TIMER_PLAY);
    if (app->player.playing) {
        SetTimer(app->hwnd, TIMER_PLAY, (UINT)playerTimerMs(&app->player), 0);
    }
}

static void stopPlay(App* app)
{
    app->player.playing = 0;
    KillTimer(app->hwnd, TIMER_PLAY);
}

static void togglePlay(App* app)
{
    if (app->rec == 0 || app->player.total <= 1) {
        return;
    }

    if (!app->player.playing && playerAtEnd(&app->player)) {
        playerReset(&app->player);
        app->player.speed = app->speed;
    }

    app->player.playing = app->player.playing ? 0 : 1;
    startPlayTimer(app);
    computeState(app);
    InvalidateRect(app->hwnd, 0, FALSE);
}

static void stepOnce(App* app)
{
    if (app->rec == 0) {
        return;
    }

    stopPlay(app);
    playerNext(&app->player);
    computeState(app);
    InvalidateRect(app->hwnd, 0, FALSE);
}

static void resetToStart(App* app)
{
    stopPlay(app);
    playerReset(&app->player);
    app->player.speed = app->speed;
    computeState(app);
    InvalidateRect(app->hwnd, 0, FALSE);
}

/* ------------------------------------------------------------------ */
/* 命中测试与动作                                                      */
/* ------------------------------------------------------------------ */

static int pointIn(const RECT* r, int x, int y)
{
    POINT p;
    p.x = x;
    p.y = y;
    return PtInRect(r, p) ? 1 : 0;
}

int hitTest(App* app, int x, int y)
{
    int i;

    if (app->menuOpen) {
        for (i = 0; i < 5; i++) {
            if (pointIn(&g_ui.algoItem[i], x, y)) {
                return ID_ALGO_BASE + i;
            }
        }
        if (pointIn(&g_ui.algoBox, x, y)) {
            return ID_ALGO_BOX;
        }
        return 0;
    }

    if (pointIn(&g_ui.algoBox, x, y)) return ID_ALGO_BOX;
    if (pointIn(&g_ui.sizeMinus, x, y)) return ID_SIZE_MINUS;
    if (pointIn(&g_ui.sizePlus, x, y)) return ID_SIZE_PLUS;

    for (i = 0; i < 4; i++) {
        if (pointIn(&g_ui.sizeChip[i], x, y)) return ID_SIZE_CHIP + i;
        if (pointIn(&g_ui.presetChip[i], x, y)) return ID_PRESET_BASE + i;
    }
    for (i = 0; i < 3; i++) {
        if (pointIn(&g_ui.speedChip[i], x, y)) return ID_SPEED_BASE + i;
    }

    if (pointIn(&g_ui.btnLoad, x, y)) return ID_LOAD;
    if (pointIn(&g_ui.btnStep, x, y)) return ID_STEP;
    if (pointIn(&g_ui.btnPlay, x, y)) return ID_PLAY;

    return 0;
}

static void doAction(App* app, int id)
{
    static const int sizes[4] = {10, 20, 50, 100};

    if (id == ID_ALGO_BOX) {
        app->menuOpen = !app->menuOpen;
        app->menuHover = -1;
        InvalidateRect(app->hwnd, 0, FALSE);
        return;
    }

    if (id >= ID_ALGO_BASE && id < ID_ALGO_BASE + 5) {
        app->algo = id - ID_ALGO_BASE;
        app->menuOpen = 0;
        rebuild(app);
        return;
    }

    if (id == ID_SIZE_MINUS) {
        if (app->n > 5) {
            app->n--;
            clearCustomEdit(app);
            loadData(app, 1);
        }
        return;
    }

    if (id == ID_SIZE_PLUS) {
        if (app->n < MAXN) {
            app->n++;
            clearCustomEdit(app);
            loadData(app, 1);
        }
        return;
    }

    if (id >= ID_SIZE_CHIP && id < ID_SIZE_CHIP + 4) {
        app->n = sizes[id - ID_SIZE_CHIP];
        clearCustomEdit(app);
        loadData(app, 1);
        return;
    }

    if (id >= ID_PRESET_BASE && id < ID_PRESET_BASE + 4) {
        app->preset = id - ID_PRESET_BASE;
        clearCustomEdit(app);
        loadData(app, 1);
        return;
    }

    if (id >= ID_SPEED_BASE && id < ID_SPEED_BASE + 3) {
        app->speed = id - ID_SPEED_BASE;
        app->player.speed = app->speed;
        startPlayTimer(app);
        InvalidateRect(app->hwnd, 0, FALSE);
        return;
    }

    if (id == ID_LOAD) {
        stopPlay(app);
        if (GetWindowTextLengthW(app->edit) > 0) {
            loadData(app, 0);
        } else if (app->loaded) {
            resetToStart(app);
        } else {
            loadData(app, 1);
            resetToStart(app);
        }
        return;
    }

    if (id == ID_STEP) {
        stepOnce(app);
        return;
    }

    if (id == ID_PLAY) {
        togglePlay(app);
        return;
    }
}

/* ------------------------------------------------------------------ */
/* 窗口过程                                                            */
/* ------------------------------------------------------------------ */

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    App* app = &g_app;

    switch (msg) {
    case WM_CREATE:
    {
        CREATESTRUCTW* cs = (CREATESTRUCTW*)lParam;

        memset(app, 0, sizeof(App));
        app->hwnd = hwnd;
        app->algo = 0;
        app->n = 20;
        app->preset = 0;
        app->speed = SPEED_NORMAL;
        app->menuHover = -1;
        uiLayoutInit();
        createUiObjects(app);

        app->edit = CreateWindowExW(
            0, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | ES_LEFT | ES_AUTOHSCROLL,
            48, 440, 248, 28,
            hwnd, (HMENU)ID_EDIT, cs->hInstance, 0);
        if (app->edit != 0) {
            SendMessageW(app->edit, WM_SETFONT, (WPARAM)app->fBody, TRUE);
            SendMessageW(app->edit, EM_SETLIMITTEXT, 1024, 0);
        }

        generateData(app->base, app->n, app->preset, 20261225u);
        app->loaded = 1;
        rebuild(app);

        if (cs->lpCreateParams != 0) {
            app->algo = 3;
            app->preset = 0;
            app->n = 20;
            clearCustomEdit(app);
            generateData(app->base, app->n, app->preset, 7u);
            rebuild(app);
            app->player.cur = app->player.total * 11 / 20;
            computeState(app);
            InvalidateRect(hwnd, 0, FALSE);
        }
        return 0;
    }

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        HDC mem;
        HBITMAP bmp;
        HGDIOBJ oldBmp;

        GetClientRect(hwnd, &rc);
        mem = CreateCompatibleDC(hdc);
        bmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
        oldBmp = SelectObject(mem, bmp);

        renderApp(mem, app, rc.right, rc.bottom);

        BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
        SelectObject(mem, oldBmp);
        DeleteObject(bmp);
        DeleteDC(mem);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_SIZE:
        InvalidateRect(hwnd, 0, FALSE);
        return 0;

    case WM_MOUSEMOVE:
    {
        int x = (int)(short)LOWORD(lParam);
        int y = (int)(short)HIWORD(lParam);
        int id = hitTest(app, x, y);
        int mh = -1;
        int i;

        if (app->menuOpen) {
            for (i = 0; i < 5; i++) {
                if (pointIn(&g_ui.algoItem[i], x, y)) {
                    mh = i;
                }
            }
            if (mh != app->menuHover) {
                app->menuHover = mh;
                InvalidateRect(hwnd, 0, FALSE);
            }
        }

        if (id != app->hover) {
            app->hover = id;
            InvalidateRect(hwnd, 0, FALSE);
        }

        SetCursor(LoadCursorW(0, id != 0 ? IDC_HAND : IDC_ARROW));

        if (!app->trackingMouse) {
            TRACKMOUSEEVENT tme;
            tme.cbSize = sizeof(tme);
            tme.dwFlags = TME_LEAVE;
            tme.hwndTrack = hwnd;
            tme.dwHoverTime = 0;
            TrackMouseEvent(&tme);
            app->trackingMouse = 1;
        }
        return 0;
    }

    case WM_MOUSELEAVE:
        app->trackingMouse = 0;
        app->hover = 0;
        app->menuHover = -1;
        InvalidateRect(hwnd, 0, FALSE);
        return 0;

    case WM_SETCURSOR:
        if (LOWORD(lParam) == HTCLIENT) {
            POINT p;
            GetCursorPos(&p);
            ScreenToClient(hwnd, &p);
            SetCursor(LoadCursorW(0, hitTest(app, p.x, p.y) != 0 ? IDC_HAND : IDC_ARROW));
            return TRUE;
        }
        break;

    case WM_LBUTTONDOWN:
    {
        int x = (int)(short)LOWORD(lParam);
        int y = (int)(short)HIWORD(lParam);
        int id = hitTest(app, x, y);

        SetFocus(hwnd);

        if (app->menuOpen && id == 0) {
            app->menuOpen = 0;
            InvalidateRect(hwnd, 0, FALSE);
            return 0;
        }

        app->pressed = id;
        if (id != 0) {
            SetCapture(hwnd);
        }
        InvalidateRect(hwnd, 0, FALSE);
        return 0;
    }

    case WM_LBUTTONUP:
    {
        int x = (int)(short)LOWORD(lParam);
        int y = (int)(short)HIWORD(lParam);
        int id = hitTest(app, x, y);

        if (app->pressed != 0 && app->pressed == id) {
            doAction(app, app->pressed);
        }

        app->pressed = 0;
        ReleaseCapture();
        InvalidateRect(hwnd, 0, FALSE);
        return 0;
    }

    case WM_COMMAND:
        if (LOWORD(wParam) == ID_EDIT && HIWORD(wParam) == EN_CHANGE) {
            if (app->errorText[0] != 0) {
                app->errorText[0] = 0;
            }
            InvalidateRect(hwnd, 0, FALSE);
        }
        return 0;

    case WM_CTLCOLOREDIT:
        SetTextColor((HDC)wParam, C_TEXT);
        SetBkColor((HDC)wParam, C_CARD);
        return (LRESULT)app->brWhite;

    case WM_TIMER:
        if (wParam == TIMER_PLAY && app->player.playing) {
            if (playerNext(&app->player)) {
                computeState(app);
                InvalidateRect(hwnd, 0, FALSE);
            } else {
                stopPlay(app);
                InvalidateRect(hwnd, 0, FALSE);
            }
        }
        return 0;

    case WM_KEYDOWN:
        if (wParam == VK_SPACE) {
            togglePlay(app);
            return 0;
        }
        if (wParam == VK_RIGHT) {
            stepOnce(app);
            return 0;
        }
        if (wParam == 'R') {
            stopPlay(app);
            clearCustomEdit(app);
            loadData(app, 1);
            resetToStart(app);
            return 0;
        }
        break;

    case WM_DESTROY:
        KillTimer(hwnd, TIMER_PLAY);
        if (app->rec != 0) {
            recFree(app->rec);
            app->rec = 0;
        }
        destroyUiObjects(app);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

/* ------------------------------------------------------------------ */
/* 程序入口                                                            */
/* ------------------------------------------------------------------ */

int runApp(HINSTANCE hInst, int nCmdShow, int demo)
{
    WNDCLASSW wc;
    HWND hwnd;
    MSG msg;
    RECT wr;
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    int winW;
    int winH;
    int x;
    int y;

    {
        typedef BOOL (WINAPI *PFN_SetProcessDPIAware)(void);
        HMODULE user32 = GetModuleHandleW(L"user32.dll");
        PFN_SetProcessDPIAware pfn = 0;
        if (user32 != 0) {
            pfn = (PFN_SetProcessDPIAware)GetProcAddress(user32, "SetProcessDPIAware");
        }
        if (pfn != 0) {
            pfn();
        }
    }

    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(0, IDC_ARROW);
    wc.lpszClassName = L"SortVisualClass";
    wc.hIcon = LoadIconW(0, IDI_APPLICATION);

    if (!RegisterClassW(&wc)) {
        return 1;
    }

    wr.left = 0;
    wr.top = 0;
    wr.right = 1280;
    wr.bottom = 800;
    AdjustWindowRect(&wr, style, FALSE);
    winW = wr.right - wr.left;
    winH = wr.bottom - wr.top;
    x = (GetSystemMetrics(SM_CXSCREEN) - winW) / 2;
    y = (GetSystemMetrics(SM_CYSCREEN) - winH) / 2;
    if (x < 0) x = 0;
    if (y < 0) y = 0;

    hwnd = CreateWindowExW(
        0, wc.lpszClassName,
        L"排序算法可视化演示系统 · Sort Visualizer",
        style, x, y, winW, winH,
        0, 0, hInst, demo ? (LPVOID)1 : 0);

    if (hwnd == 0) {
        return 1;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    while (GetMessageW(&msg, 0, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return (int)msg.wParam;
}
