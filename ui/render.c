#include <windows.h>
#include <stdio.h>
#include <wchar.h>

#include "render.h"
#include "style.h"

UiLayout g_ui;

static const wchar_t* ALGO_NAMES[5] = {
    L"冒泡排序", L"选择排序", L"插入排序", L"快速排序", L"归并排序"
};

static const wchar_t* ALGO_INFO[5] = {
    L"平均 O(n²) · 最坏 O(n²) · 空间 O(1) · 稳定性：稳定",
    L"平均 O(n²) · 最坏 O(n²) · 空间 O(1) · 稳定性：不稳定",
    L"平均 O(n²) · 最坏 O(n²) · 空间 O(1) · 稳定性：稳定",
    L"平均 O(n log n) · 最坏 O(n²) · 空间 O(log n) · 稳定性：不稳定",
    L"平均 O(n log n) · 最坏 O(n log n) · 空间 O(n) · 稳定性：稳定"
};

static const wchar_t* PRESET_NAMES[4] = {
    L"随机数据", L"升序数据", L"降序数据", L"全部相同"
};

/* ------------------------------------------------------------------ */
/* 基础绘制                                                            */
/* ------------------------------------------------------------------ */

static RECT mk(int l, int t, int r, int b)
{
    RECT x;
    x.left = l;
    x.top = t;
    x.right = r;
    x.bottom = b;
    return x;
}

static void setRect(RECT* r, int l, int t, int rt, int b)
{
    r->left = l;
    r->top = t;
    r->right = rt;
    r->bottom = b;
}

static void fillRect(HDC dc, RECT r, COLORREF color)
{
    HBRUSH br = CreateSolidBrush(color);
    FillRect(dc, &r, br);
    DeleteObject(br);
}

static void fillRound(HDC dc, RECT r, COLORREF fill, COLORREF border, int radius)
{
    HBRUSH br = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, border);
    HGDIOBJ oldBr = SelectObject(dc, br);
    HGDIOBJ oldPen = SelectObject(dc, pen);

    RoundRect(dc, r.left, r.top, r.right, r.bottom, radius, radius);

    SelectObject(dc, oldBr);
    SelectObject(dc, oldPen);
    DeleteObject(br);
    DeleteObject(pen);
}

static void textRect(HDC dc, const wchar_t* s, RECT r, HFONT font,
                     COLORREF color, UINT flags)
{
    SelectObject(dc, font);
    SetTextColor(dc, color);
    SetBkMode(dc, TRANSPARENT);
    DrawTextW(dc, s, -1, &r, flags | DT_NOPREFIX);
}

static void textAt(HDC dc, const wchar_t* s, int x, int y, int w, int h,
                   HFONT font, COLORREF color, UINT align)
{
    RECT r = mk(x, y, x + w, y + h);
    textRect(dc, s, r, font, color, align | DT_SINGLELINE | DT_VCENTER);
}

static int textWidth(HDC dc, HFONT font, const wchar_t* s)
{
    SIZE sz;
    HGDIOBJ old = SelectObject(dc, font);
    GetTextExtentPoint32W(dc, s, (int)wcslen(s), &sz);
    SelectObject(dc, old);
    return sz.cx;
}

static COLORREF mixColor(COLORREF a, COLORREF b, int pct)
{
    int r = GetRValue(a) + (GetRValue(b) - GetRValue(a)) * pct / 100;
    int g = GetGValue(a) + (GetGValue(b) - GetGValue(a)) * pct / 100;
    int bl = GetBValue(a) + (GetBValue(b) - GetBValue(a)) * pct / 100;
    return RGB(r, g, bl);
}

static void drawCard(HDC dc, RECT r)
{
    RECT s = r;
    OffsetRect(&s, 0, 2);
    fillRound(dc, s, C_SHADOW, C_SHADOW, 14);
    fillRound(dc, r, C_CARD, C_BORDER, 14);
}

static void drawChevron(HDC dc, int cx, int cy, COLORREF color, int up)
{
    POINT p[3];
    HBRUSH br = CreateSolidBrush(color);
    HPEN pen = CreatePen(PS_SOLID, 1, color);
    HGDIOBJ oldBr = SelectObject(dc, br);
    HGDIOBJ oldPen = SelectObject(dc, pen);

    if (up) {
        p[0].x = cx - 4; p[0].y = cy + 2;
        p[1].x = cx + 4; p[1].y = cy + 2;
        p[2].x = cx;     p[2].y = cy - 2;
    } else {
        p[0].x = cx - 4; p[0].y = cy - 2;
        p[1].x = cx + 4; p[1].y = cy - 2;
        p[2].x = cx;     p[2].y = cy + 2;
    }

    Polygon(dc, p, 3);
    SelectObject(dc, oldBr);
    SelectObject(dc, oldPen);
    DeleteObject(br);
    DeleteObject(pen);
}

/* ------------------------------------------------------------------ */
/* 布局                                                                */
/* ------------------------------------------------------------------ */

void uiLayoutInit(void)
{
    int i;

    setRect(&g_ui.leftCard, 24, 104, 324, 776);
    setRect(&g_ui.centerCard, 340, 104, 960, 532);
    setRect(&g_ui.rightCard, 976, 104, 1256, 532);
    setRect(&g_ui.bottomCard, 340, 548, 1256, 776);

    setRect(&g_ui.algoBox, 44, 178, 304, 214);
    for (i = 0; i < 5; i++) {
        setRect(&g_ui.algoItem[i], 44, 220 + i * 32, 304, 252 + i * 32);
    }

    setRect(&g_ui.sizeMinus, 44, 244, 80, 280);
    setRect(&g_ui.sizeValue, 80, 244, 184, 280);
    setRect(&g_ui.sizePlus, 184, 244, 220, 280);

    for (i = 0; i < 4; i++) {
        setRect(&g_ui.sizeChip[i], 44 + i * 66, 286, 104 + i * 66, 310);
    }

    setRect(&g_ui.presetChip[0], 44, 342, 170, 372);
    setRect(&g_ui.presetChip[1], 178, 342, 304, 372);
    setRect(&g_ui.presetChip[2], 44, 378, 170, 408);
    setRect(&g_ui.presetChip[3], 178, 378, 304, 408);

    setRect(&g_ui.editBorder, 44, 436, 304, 472);
    setRect(&g_ui.editBox, 48, 440, 296, 468);

    setRect(&g_ui.btnLoad, 44, 498, 170, 540);
    setRect(&g_ui.btnStep, 178, 498, 304, 540);
    setRect(&g_ui.btnPlay, 44, 546, 304, 588);

    setRect(&g_ui.speedChip[0], 44, 612, 128, 642);
    setRect(&g_ui.speedChip[1], 132, 612, 216, 642);
    setRect(&g_ui.speedChip[2], 220, 612, 304, 642);

    setRect(&g_ui.chart, 364, 188, 936, 500);
}

/* ------------------------------------------------------------------ */
/* 数据与状态辅助                                                      */
/* ------------------------------------------------------------------ */

static int currentSnapIndex(const App* app)
{
    if (app->rec == 0 || app->player.cur < 0) {
        return -1;
    }
    return app->player.cur;
}

static const int* currentArray(const App* app)
{
    const int* snap = recSnapshotAt(app->rec, currentSnapIndex(app));
    if (snap == 0) {
        return app->base;
    }
    return snap;
}

static const StepEvent* currentEvent(const App* app)
{
    if (app->rec == 0 || app->player.cur < 0 ||
        app->player.cur >= app->rec->event_cnt) {
        return 0;
    }
    return &app->rec->events[app->player.cur];
}

static void statsAt(const App* app, int* cmp, int* swp, int* mv)
{
    int c = 0;
    int s = 0;
    int w = 0;
    int i;

    if (app->rec != 0) {
        int last = app->player.cur;
        if (last >= app->rec->event_cnt) {
            last = app->rec->event_cnt - 1;
        }
        for (i = 0; i <= last; i++) {
            if (app->rec->events[i].kind == EV_COMPARE) {
                c++;
            } else if (app->rec->events[i].kind == EV_SWAP) {
                s++;
            } else if (app->rec->events[i].kind == EV_OVERWRITE) {
                w++;
            }
        }
    }

    *cmp = c;
    *swp = s;
    *mv = s * 2 + w;
}

static const wchar_t* statusText(const App* app)
{
    if (app->rec == 0 || app->player.total <= 0) {
        return L"未载入";
    }
    if (app->rec->failed) {
        return L"排序中止";
    }
    if (app->player.playing) {
        return L"自动播放中";
    }
    if (playerAtEnd(&app->player)) {
        return app->rec->truncated ? L"录制已截断" : L"已完成";
    }
    if (app->player.cur <= 0) {
        return L"待播放";
    }
    return L"单步调试";
}

/* ------------------------------------------------------------------ */
/* 顶部                                                                */
/* ------------------------------------------------------------------ */

static void drawHeader(HDC dc, App* app)
{
    RECT top;
    int y;

    (void)app;
    setRect(&top, 0, 0, 1280, 84);
    for (y = 0; y < 84; y += 2) {
        RECT band;
        COLORREF c = mixColor(C_HEADER_TOP, C_HEADER_BOT, y * 100 / 84);
        setRect(&band, 0, y, 1280, y + 2);
        fillRect(dc, band, c);
    }

    fillRound(dc, mk(32, 22, 72, 62), C_ACCENT, C_ACCENT, 10);
    fillRound(dc, mk(41, 43, 46, 53), C_WHITE, C_WHITE, 2);
    fillRound(dc, mk(49, 35, 54, 53), C_WHITE, C_WHITE, 2);
    fillRound(dc, mk(57, 27, 62, 53), C_WHITE, C_WHITE, 2);

    textAt(dc, L"排序算法可视化演示系统", 86, 8, 640, 42, app->fTitle, C_WHITE, DT_LEFT);
    textAt(dc, L"Sort Visualizer · 逐步观察比较、交换与移动", 86, 46, 640, 26,
           app->fBody, C_HEAD_SUB, DT_LEFT);

    textAt(dc, L"C11 · Win32 API / GDI", 860, 18, 388, 24, app->fSmall, C_HEAD_SUB, DT_RIGHT);
    textAt(dc, L"零第三方依赖 · 5 种排序算法对比", 860, 42, 388, 24, app->fTiny,
           RGB(132, 164, 199), DT_RIGHT);
}

/* ------------------------------------------------------------------ */
/* 左侧控制面板                                                        */
/* ------------------------------------------------------------------ */

static void drawChip(HDC dc, RECT r, const wchar_t* label, int selected, int hover, HFONT font)
{
    COLORREF fill = selected ? C_ACCENT_SOFT : C_CARD;
    COLORREF border = selected ? C_ACCENT : C_BORDER;
    COLORREF color = selected ? C_ACCENT : C_TEXT2;

    if (hover && !selected) {
        fill = RGB(248, 250, 252);
        border = RGB(203, 213, 225);
    }

    fillRound(dc, r, fill, border, 7);
    textRect(dc, label, r, font, color, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

static void drawLeftPanel(HDC dc, App* app)
{
    RECT r;
    RECT box;
    int i;
    int hover;

    textAt(dc, L"控制面板", 44, 120, 260, 28, app->fH2, C_TEXT, DT_LEFT);

    textAt(dc, L"排序算法", 44, 158, 120, 18, app->fSmall, C_TEXT2, DT_LEFT);
    box = g_ui.algoBox;
    fillRound(dc, box, C_CARD, app->menuOpen ? C_ACCENT : C_BORDER, 8);
    textAt(dc, ALGO_NAMES[app->algo], 56, box.top, 200, 36, app->fBody, C_TEXT, DT_LEFT);
    drawChevron(dc, 286, (box.top + box.bottom) / 2, C_TEXT2, app->menuOpen);

    /* 数据规模 */
    textAt(dc, L"数据规模 n", 44, 222, 120, 18, app->fSmall, C_TEXT2, DT_LEFT);
    fillRound(dc, mk(44, 244, 220, 280), C_CARD, C_BORDER, 8);

    if (app->hover == ID_SIZE_MINUS) {
        fillRound(dc, mk(45, 245, 79, 279), C_ACCENT_SOFT, C_ACCENT_SOFT, 7);
    } else if (app->hover == ID_SIZE_PLUS) {
        fillRound(dc, mk(185, 245, 219, 279), C_ACCENT_SOFT, C_ACCENT_SOFT, 7);
    }

    textAt(dc, L"−", 44, 244, 36, 36, app->fH3, C_TEXT2, DT_CENTER);
    textAt(dc, L"+", 184, 244, 36, 36, app->fH3, C_TEXT2, DT_CENTER);

    {
        wchar_t num[16];
        _snwprintf(num, 15, L"%d", app->n);
        num[15] = 0;
        textAt(dc, num, 80, 244, 104, 36, app->fBodyB, C_TEXT, DT_CENTER);
    }

    textAt(dc, L"5–200", 228, 246, 76, 32, app->fTiny, C_TEXT3, DT_RIGHT);

    {
        static const int sizes[4] = {10, 20, 50, 100};
        wchar_t label[8];
        for (i = 0; i < 4; i++) {
            _snwprintf(label, 7, L"%d", sizes[i]);
            label[7] = 0;
            drawChip(dc, g_ui.sizeChip[i], label, app->n == sizes[i],
                     app->hover == ID_SIZE_CHIP + i, app->fTiny);
        }
    }

    /* 数据预设 */
    textAt(dc, L"数据预设", 44, 320, 120, 18, app->fSmall, C_TEXT2, DT_LEFT);
    textAt(dc, L"对比最好 / 最坏情况", 150, 320, 154, 18, app->fTiny, C_TEXT3, DT_RIGHT);
    for (i = 0; i < 4; i++) {
        drawChip(dc, g_ui.presetChip[i], PRESET_NAMES[i], app->preset == i,
                 app->hover == ID_PRESET_BASE + i, app->fSmall);
    }

    /* 自定义输入 */
    textAt(dc, L"自定义输入", 44, 416, 120, 18, app->fSmall, C_TEXT2, DT_LEFT);
    textAt(dc, L"留空则使用预设", 176, 416, 128, 18, app->fTiny, C_TEXT3, DT_RIGHT);

    fillRound(dc, g_ui.editBorder, C_CARD,
              GetFocus() == app->edit ? C_ACCENT : C_BORDER, 8);

    if (app->errorText[0] != 0) {
        textAt(dc, app->errorText, 44, 474, 260, 20, app->fTiny, C_RED, DT_LEFT);
    } else {
        textAt(dc, L"支持逗号 / 空格分隔，1–200 个正整数", 44, 474, 260, 20,
               app->fTiny, C_TEXT3, DT_LEFT);
    }

    /* 按钮 */
    hover = app->hover == ID_LOAD;
    fillRound(dc, g_ui.btnLoad,
              app->pressed == ID_LOAD ? RGB(29, 78, 216) : (hover ? RGB(59, 130, 246) : C_ACCENT),
              app->pressed == ID_LOAD ? RGB(29, 78, 216) : (hover ? RGB(59, 130, 246) : C_ACCENT),
              8);
    textAt(dc, L"载入 / 重置", g_ui.btnLoad.left, g_ui.btnLoad.top,
           g_ui.btnLoad.right - g_ui.btnLoad.left, g_ui.btnLoad.bottom - g_ui.btnLoad.top,
           app->fBodyB, C_WHITE, DT_CENTER);

    hover = app->hover == ID_STEP;
    fillRound(dc, g_ui.btnStep, hover ? C_ACCENT_SOFT : C_CARD,
              hover ? C_ACCENT : C_BORDER, 8);
    textAt(dc, L"单步执行", g_ui.btnStep.left, g_ui.btnStep.top,
           g_ui.btnStep.right - g_ui.btnStep.left, g_ui.btnStep.bottom - g_ui.btnStep.top,
           app->fBodyB,
           (app->rec != 0 && !playerAtEnd(&app->player)) ? C_TEXT : C_TEXT3, DT_CENTER);

    if (app->player.playing) {
        fillRound(dc, g_ui.btnPlay, C_RED_SOFT, RGB(252, 165, 165), 8);
        textAt(dc, L"暂停", g_ui.btnPlay.left, g_ui.btnPlay.top,
               g_ui.btnPlay.right - g_ui.btnPlay.left, g_ui.btnPlay.bottom - g_ui.btnPlay.top,
               app->fBodyB, C_RED, DT_CENTER);
    } else {
        fillRound(dc, g_ui.btnPlay, C_GREEN_SOFT, RGB(134, 239, 172), 8);
        textAt(dc, L"自动播放", g_ui.btnPlay.left, g_ui.btnPlay.top,
               g_ui.btnPlay.right - g_ui.btnPlay.left, g_ui.btnPlay.bottom - g_ui.btnPlay.top,
               app->fBodyB, RGB(21, 128, 61), DT_CENTER);
    }

    /* 速度 */
    textAt(dc, L"播放速度", 44, 592, 120, 18, app->fSmall, C_TEXT2, DT_LEFT);
    {
        static const wchar_t* speeds[3] = {L"慢", L"中", L"快"};
        for (i = 0; i < 3; i++) {
            drawChip(dc, g_ui.speedChip[i], speeds[i], app->speed == i,
                     app->hover == ID_SPEED_BASE + i, app->fSmall);
        }
    }

    /* 快捷键 */
    setRect(&r, 44, 650, 304, 652);
    fillRect(dc, r, C_BORDER);
    textAt(dc, L"快捷键", 44, 656, 80, 18, app->fTiny, C_TEXT2, DT_LEFT);
    textAt(dc, L"空格   自动播放 / 暂停", 44, 676, 260, 18, app->fTiny, C_TEXT3, DT_LEFT);
    textAt(dc, L"→       单步执行", 44, 696, 260, 18, app->fTiny, C_TEXT3, DT_LEFT);
    textAt(dc, L"R       重新载入", 44, 716, 260, 18, app->fTiny, C_TEXT3, DT_LEFT);
    textAt(dc, L"全程可用鼠标操作", 44, 738, 260, 18, app->fTiny, RGB(203, 213, 225), DT_LEFT);
}

/* ------------------------------------------------------------------ */
/* 中间可视化                                                          */
/* ------------------------------------------------------------------ */

static COLORREF barColor(App* app, const int* arr, int index)
{
    const StepEvent* ev = currentEvent(app);
    COLORREF color = C_BAR;

    if (arr == 0) {
        return C_BAR;
    }

    if (index < app->n && app->sorted[index]) {
        color = C_GREEN;
    }
    if (index == app->pivotIndex) {
        color = C_PURPLE;
    }

    if (ev != 0 && index < app->n) {
        if (ev->kind == EV_COMPARE) {
            if (index == ev->i || index == ev->j) {
                if (index != app->pivotIndex) {
                    color = C_AMBER;
                }
            }
        } else if (ev->kind == EV_SWAP) {
            if (index == ev->i || index == ev->j) {
                color = C_RED;
            }
        } else if (ev->kind == EV_OVERWRITE) {
            if (index == ev->i) {
                color = C_RED;
            }
        } else if (ev->kind == EV_PIVOT) {
            if (index == ev->i) {
                color = C_PURPLE;
            }
        } else if (ev->kind == EV_DONE) {
            color = C_GREEN;
        }
    }

    return color;
}

static void drawChart(HDC dc, App* app)
{
    RECT chart = g_ui.chart;
    const int* arr = currentArray(app);
    int maxv = 1;
    int i;
    int innerL;
    int innerR;
    int baseY;
    int topY;
    int usable;
    double slot;
    int barW;

    fillRound(dc, chart, C_CHART_BG, C_GRID, 10);

    if (arr == 0 || app->n <= 0) {
        textAt(dc, L"尚未载入数据", chart.left, (chart.top + chart.bottom) / 2 - 12,
               chart.right - chart.left, 24, app->fBody, C_TEXT3, DT_CENTER);
        return;
    }

    for (i = 0; i < app->n; i++) {
        if (arr[i] > maxv) {
            maxv = arr[i];
        }
    }

    innerL = chart.left + 12;
    innerR = chart.right - 12;
    baseY = chart.bottom - 28;
    topY = chart.top + 22;
    usable = baseY - topY;

    for (i = 1; i <= 3; i++) {
        RECT line;
        setRect(&line, innerL, baseY - usable * i / 4, innerR, baseY - usable * i / 4 + 1);
        fillRect(dc, line, C_GRID);
    }

    {
        RECT base;
        setRect(&base, innerL, baseY, innerR, baseY + 1);
        fillRect(dc, base, RGB(203, 213, 225));
    }

    slot = (double)(innerR - innerL) / (double)app->n;
    barW = (int)(slot * 0.70);
    if (barW < 2) {
        barW = 2;
    }
    if (barW > 34) {
        barW = 34;
    }

    for (i = 0; i < app->n; i++) {
        int v = arr[i];
        int h = (int)((double)v / (double)maxv * (double)usable);
        int x = innerL + (int)(i * slot + (slot - (double)barW) / 2.0);
        int y;
        RECT bar;
        COLORREF color;

        if (h < 3) {
            h = 3;
        }
        y = baseY - h;

        color = barColor(app, arr, i);
        setRect(&bar, x, y, x + barW, baseY);
        fillRound(dc, bar, color, color, barW > 8 ? 3 : 1);

        if (app->n <= 24) {
            wchar_t num[16];
            _snwprintf(num, 15, L"%d", v);
            num[15] = 0;
            textRect(dc, num, mk(x - 10, y - 17, x + barW + 10, y - 2),
                     app->fTiny, C_TEXT2, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
    }

    {
        int step = app->n <= 40 ? 1 : (app->n <= 80 ? 5 : 10);
        for (i = 0; i < app->n; i += step) {
            wchar_t num[16];
            int cx = innerL + (int)(i * slot + slot / 2.0);
            _snwprintf(num, 15, L"%d", i);
            num[15] = 0;
            textRect(dc, num, mk(cx - 22, baseY + 4, cx + 22, baseY + 20),
                     app->fTiny, C_TEXT3, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
    }
}

static void drawLegend(HDC dc, App* app)
{
    static const wchar_t* labels[5] = {
        L"待排序", L"比较中", L"交换中", L"已就位 / 有序", L"基准 pivot"
    };
    COLORREF colors[5];
    int x = 364;
    int i;

    colors[0] = C_BAR;
    colors[1] = C_AMBER;
    colors[2] = C_RED;
    colors[3] = C_GREEN;
    colors[4] = C_PURPLE;

    for (i = 0; i < 5; i++) {
        fillRound(dc, mk(x, 161, x + 10, 171), colors[i], colors[i], 3);
        textAt(dc, labels[i], x + 15, 156, 110, 20, app->fTiny, C_TEXT2, DT_LEFT);
        x += 15 + textWidth(dc, app->fTiny, labels[i]) + 18;
    }
}

static const wchar_t* sourceName(App* app)
{
    if (app->custom) {
        return L"自定义输入";
    }
    return PRESET_NAMES[app->preset];
}

static void drawCenterPanel(HDC dc, App* app)
{
    wchar_t title[64];
    wchar_t sub[96];

    _snwprintf(title, 63, L"数组可视化 · %s", ALGO_NAMES[app->algo]);
    title[63] = 0;
    textAt(dc, title, 364, 116, 420, 28, app->fH2, C_TEXT, DT_LEFT);

    _snwprintf(sub, 95, L"n = %d   ·   %s", app->n, sourceName(app));
    sub[95] = 0;
    textAt(dc, sub, 700, 120, 236, 22, app->fTiny, C_TEXT2, DT_RIGHT);

    drawLegend(dc, app);
    drawChart(dc, app);
}

/* ------------------------------------------------------------------ */
/* 右侧状态                                                            */
/* ------------------------------------------------------------------ */

static void drawStatRow(HDC dc, App* app, int y, const wchar_t* label,
                        const wchar_t* value, int big)
{
    textAt(dc, label, 996, y, 110, 24, app->fSmall, C_TEXT2, DT_LEFT);
    textAt(dc, value, 1080, y - (big ? 2 : 0), 156, big ? 28 : 24,
           big ? app->fNum : app->fBodyB, C_TEXT, DT_RIGHT);
}

static void drawRightPanel(HDC dc, App* app)
{
    int cmp;
    int swp;
    int mv;
    wchar_t buf[64];
    int pct;

    textAt(dc, L"运行状态", 996, 120, 240, 28, app->fH2, C_TEXT, DT_LEFT);

    statsAt(app, &cmp, &swp, &mv);

    drawStatRow(dc, app, 160, L"当前算法", ALGO_NAMES[app->algo], 0);
    drawStatRow(dc, app, 194, L"当前状态", statusText(app), 0);

    _snwprintf(buf, 63, L"%d", cmp);
    buf[63] = 0;
    drawStatRow(dc, app, 228, L"比较次数", buf, 1);

    _snwprintf(buf, 63, L"%d", swp);
    buf[63] = 0;
    drawStatRow(dc, app, 262, L"交换次数", buf, 1);

    _snwprintf(buf, 63, L"%d", mv);
    buf[63] = 0;
    drawStatRow(dc, app, 296, L"移动次数", buf, 1);

    if (app->player.total > 0) {
        _snwprintf(buf, 63, L"%d / %d", app->player.cur + 1, app->player.total);
    } else {
        wcsncpy(buf, L"0 / 0", 63);
    }
    buf[63] = 0;
    drawStatRow(dc, app, 330, L"当前步 / 总步数", buf, 0);

    {
        RECT line;
        setRect(&line, 996, 368, 1236, 369);
        fillRect(dc, line, C_BORDER);
    }

    pct = app->player.total > 0 ? (app->player.cur + 1) * 100 / app->player.total : 0;
    textAt(dc, L"步骤进度", 996, 378, 120, 20, app->fSmall, C_TEXT2, DT_LEFT);
    _snwprintf(buf, 63, L"%d%%", pct);
    buf[63] = 0;
    textAt(dc, buf, 1136, 378, 100, 20, app->fBodyB, C_ACCENT, DT_RIGHT);

    fillRound(dc, mk(996, 400, 1236, 408), C_TRACK, C_TRACK, 4);
    if (pct > 0) {
        int w = 240 * pct / 100;
        if (w < 8) {
            w = 8;
        }
        fillRound(dc, mk(996, 400, 996 + w, 408), C_ACCENT, C_ACCENT, 4);
    }

    _snwprintf(buf, 63, L"已录制 %d 步", app->player.total);
    buf[63] = 0;
    textAt(dc, buf, 996, 420, 240, 20, app->fTiny, C_TEXT3, DT_LEFT);

    if (app->truncated) {
        textAt(dc, L"步骤过多，录制已截断", 996, 440, 240, 20, app->fTiny, C_RED, DT_LEFT);
    } else {
        _snwprintf(buf, 63, L"n = %d · %s", app->n, sourceName(app));
        buf[63] = 0;
        textAt(dc, buf, 996, 440, 240, 20, app->fTiny, C_TEXT3, DT_LEFT);
    }
}

/* ------------------------------------------------------------------ */
/* 底部说明                                                            */
/* ------------------------------------------------------------------ */

static void drawBottomPanel(HDC dc, App* app)
{
    const StepEvent* ev = currentEvent(app);
    wchar_t buf[160];
    int start;
    int i;
    int lineY = 686;

    textAt(dc, L"当前步骤说明", 364, 560, 240, 24, app->fH2, C_TEXT, DT_LEFT);
    textAt(dc, L"每一步都对应一次可观察的排序动作", 500, 564, 736, 20,
           app->fTiny, C_TEXT3, DT_RIGHT);

    if (ev != 0) {
        textRect(dc, ev->note, mk(364, 586, 1236, 628), app->fH3, C_TEXT,
                 DT_LEFT | DT_WORDBREAK);
    } else {
        textRect(dc, L"点击“载入 / 重置”生成事件流，然后单步或自动播放。",
                 mk(364, 586, 1236, 628), app->fH3, C_TEXT2, DT_LEFT | DT_WORDBREAK);
    }

    textAt(dc, ALGO_INFO[app->algo], 364, 630, 872, 20, app->fSmall, C_TEXT2, DT_LEFT);

    {
        RECT line;
        setRect(&line, 364, 658, 1236, 659);
        fillRect(dc, line, C_BORDER);
    }

    textAt(dc, L"运行日志", 364, 664, 120, 18, app->fTiny, C_TEXT2, DT_LEFT);
    textAt(dc, L"最近 4 步", 1136, 664, 100, 18, app->fTiny, C_TEXT3, DT_RIGHT);

    if (app->rec == 0 || app->player.total <= 0) {
        textAt(dc, L"暂无日志", 364, 686, 240, 18, app->fTiny, C_TEXT3, DT_LEFT);
        return;
    }

    start = app->player.cur - 3;
    if (start < 0) {
        start = 0;
    }

    for (i = start; i <= app->player.cur && i < app->rec->event_cnt; i++) {
        const StepEvent* e = &app->rec->events[i];
        COLORREF color = (i == app->player.cur) ? C_TEXT : C_TEXT3;

        _snwprintf(buf, 159, L"步骤 %d   ·   %s", i + 1, e->note);
        buf[159] = 0;
        textRect(dc, buf, mk(364, lineY, 1236, lineY + 18), app->fSmall, color,
                 DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        lineY += 21;
    }
}

/* ------------------------------------------------------------------ */
/* 下拉菜单                                                            */
/* ------------------------------------------------------------------ */

static void drawAlgoMenu(HDC dc, App* app)
{
    RECT panel;
    RECT shadow;
    int i;

    if (!app->menuOpen) {
        return;
    }

    setRect(&panel, 44, 218, 304, 218 + 5 * 32 + 8);
    shadow = panel;
    OffsetRect(&shadow, 2, 3);
    fillRound(dc, shadow, C_SHADOW, C_SHADOW, 10);
    fillRound(dc, panel, C_CARD, RGB(203, 213, 225), 10);

    for (i = 0; i < 5; i++) {
        RECT item = g_ui.algoItem[i];
        int selected = (i == app->algo);
        int hover = (i == app->menuHover);

        if (hover) {
            fillRound(dc, mk(item.left + 4, item.top, item.right - 4, item.bottom),
                      C_ACCENT_SOFT, C_ACCENT_SOFT, 6);
        }
        textAt(dc, ALGO_NAMES[i], item.left + 14, item.top,
               item.right - item.left - 28, item.bottom - item.top,
               selected ? app->fBodyB : app->fBody,
               selected ? C_ACCENT : C_TEXT, DT_LEFT);

        if (selected) {
            textAt(dc, L"✓", item.right - 40, item.top, 28, item.bottom - item.top,
                   app->fBodyB, C_ACCENT, DT_CENTER);
        }
    }
}

/* ------------------------------------------------------------------ */
/* 入口                                                                */
/* ------------------------------------------------------------------ */

void renderApp(HDC dc, App* app, int width, int height)
{
    RECT bg;

    setRect(&bg, 0, 0, width, height);
    fillRect(dc, bg, C_BG);
    SetBkMode(dc, TRANSPARENT);

    drawHeader(dc, app);

    drawCard(dc, g_ui.leftCard);
    drawCard(dc, g_ui.centerCard);
    drawCard(dc, g_ui.rightCard);
    drawCard(dc, g_ui.bottomCard);

    drawLeftPanel(dc, app);
    drawCenterPanel(dc, app);
    drawRightPanel(dc, app);
    drawBottomPanel(dc, app);

    drawAlgoMenu(dc, app);
}
