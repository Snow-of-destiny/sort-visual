#ifndef APP_H
#define APP_H

#include <windows.h>
#include "../core/recorder.h"
#include "../core/metrics.h"
#include "../player.h"

#define MAXN 200
#define TIMER_PLAY 1

/* 自绘控件 ID */
enum {
    ID_ALGO_BOX = 100,
    ID_ALGO_BASE = 101,     /* 101–105 */
    ID_SIZE_MINUS = 110,
    ID_SIZE_PLUS = 111,
    ID_SIZE_CHIP = 112,     /* 112–115 */
    ID_PRESET_BASE = 120,   /* 120–123 */
    ID_LOAD = 130,
    ID_STEP = 131,
    ID_PLAY = 132,
    ID_SPEED_BASE = 140,    /* 140–142 */
    ID_EDIT = 150
};

typedef struct {
    RECT leftCard;
    RECT centerCard;
    RECT rightCard;
    RECT bottomCard;

    RECT algoBox;
    RECT algoItem[5];

    RECT sizeMinus;
    RECT sizeValue;
    RECT sizePlus;
    RECT sizeChip[4];

    RECT presetChip[4];

    RECT editBorder;
    RECT editBox;

    RECT btnLoad;
    RECT btnStep;
    RECT btnPlay;

    RECT speedChip[3];
    RECT chart;
} UiLayout;

typedef struct App {
    HWND hwnd;
    HWND edit;

    HFONT fTitle;
    HFONT fH2;
    HFONT fH3;
    HFONT fBody;
    HFONT fBodyB;
    HFONT fSmall;
    HFONT fTiny;
    HFONT fNum;

    HBRUSH brWhite;
    HBRUSH brBg;
    HBRUSH brCard;

    StepRecord* rec;
    Metric met;
    Player player;

    int algo;       /* 0 冒泡 1 选择 2 插入 3 快速 4 归并 */
    int n;          /* 5–200 */
    int preset;     /* 0–3 */
    int speed;      /* 0 慢 1 中 2 快 */

    int hover;
    int pressed;
    int menuOpen;   /* 0 关闭 1 算法菜单 */
    int menuHover;
    int trackingMouse;

    int truncated;
    int loaded;
    int custom;     /* 1 当前数据来自自定义输入 */

    int base[MAXN];
    int work[MAXN];
    int sorted[MAXN];
    int pivotIndex;

    wchar_t errorText[160];
} App;

extern UiLayout g_ui;

void uiLayoutInit(void);
int runApp(HINSTANCE hInst, int nCmdShow, int demo);
int hitTest(App* app, int x, int y);

#endif
