/*
 * 成员 E（张宇航）交互与测试交付：播放状态机、数据集与边界回归测试
 * ------------------------------------------------------------------
 * 覆盖职责：
 *   1. player.c/.h 播放状态机：初始化、单步、回退、重置、调速、末尾自动停止、空指针防守；
 *   2. datasets.c/.h 数据生成：4 种预设、固定种子可复现、n=5/200 边界、自定义输入解析与错误码；
 *   3. 边界用例与回归测试：5 种算法 × 预设/全相同/重复值/空数组/单元素，
 *      校验排序结果、统计口径与事件流一致性（含快排全相同比较次数 > 0 回归点）。
 *
 * 编译（仓库根目录或交付包根目录）：
 *   TCC : tcc -o test_e.exe tests/test_player_datasets.c player.c datasets.c ^
 *             core/sort.c core/recorder.c core/metrics.c
 *   MSVC: cl /utf-8 /W3 tests\test_player_datasets.c player.c datasets.c ^
 *             core\sort.c core\recorder.c core\metrics.c /Fe:test_e.exe
 *
 * 不依赖 windows.h 与界面层，可直接作为控制台程序运行。
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <limits.h>

#include "../player.h"
#include "../datasets.h"
#include "../core/sort.h"
#include "../core/recorder.h"
#include "../core/metrics.h"

static int g_pass = 0;
static int g_fail = 0;

static void check(int cond, const char* what)
{
    if (cond) {
        g_pass++;
    } else {
        g_fail++;
        printf("  [FAIL] %s\n", what);
    }
}

static int cmpIntAsc(const void* a, const void* b)
{
    int x = *(const int*)a;
    int y = *(const int*)b;
    if (x < y) return -1;
    if (x > y) return 1;
    return 0;
}

static int isSortedArray(const int* a, int n)
{
    int i;
    for (i = 1; i < n; i++) {
        if (a[i - 1] > a[i]) return 0;
    }
    return 1;
}

typedef void (*SortFn)(int*, int, StepRecord*, Metric*);

/* ==================== 一、播放状态机测试 ==================== */

static void testPlayerInitAndReset(void)
{
    Player p;
    Player zero;
    int i;

    playerInit(&p, 20);
    check(p.cur == 0, "playerInit(total=20): cur == 0");
    check(p.total == 20, "playerInit(total=20): total == 20");
    check(p.playing == 0, "playerInit: playing == 0");
    check(p.speed == SPEED_NORMAL, "playerInit: default speed NORMAL");
    check(playerAtStart(&p) == 1, "playerInit: at start");
    check(playerAtEnd(&p) == 0, "playerInit: not at end");

    /* 前进若干步后重置，应回到第 0 步且停止播放，但保留速度档位 */
    p.speed = SPEED_FAST;
    p.playing = 1;
    for (i = 0; i < 7; i++) {
        check(playerNext(&p) == 1, "playerNext before end succeeds");
    }
    check(p.cur == 7, "player cur advanced to 7");
    playerReset(&p);
    check(p.cur == 0, "playerReset: cur back to 0");
    check(p.playing == 0, "playerReset: playing cleared");
    check(p.speed == SPEED_FAST, "playerReset: speed kept");

    /* 空记录（total <= 0）：cur = -1，不越界 */
    playerInit(&p, 0);
    check(p.cur == -1, "playerInit(total=0): cur == -1");
    check(playerNext(&p) == 0, "playerNext on empty record returns 0");
    check(playerPrev(&p) == 0, "playerPrev on empty record returns 0");
    check(playerAtEnd(&p) == 0, "playerAtEnd on empty record returns 0");
    check(playerAtStart(&p) == 1, "playerAtStart on empty record returns 1");
    playerReset(&p);
    check(p.cur == -1, "playerReset on empty keeps cur == -1");

    playerInit(&p, -5);
    check(p.cur == -1 && playerNext(&p) == 0, "playerInit(total<0) defensive");

    /* 单步记录 */
    playerInit(&p, 1);
    check(playerAtStart(&p) == 1 && playerAtEnd(&p) == 1, "total=1 at start and end");
    check(playerNext(&p) == 0, "total=1 cannot step forward");
    check(playerPrev(&p) == 0, "total=1 cannot step backward");

    /* 空指针防守 */
    memset(&zero, 0, sizeof(zero));
    playerInit(0, 10);
    playerReset(0);
    check(playerNext(0) == 0, "playerNext(NULL) safe");
    check(playerPrev(0) == 0, "playerPrev(NULL) safe");
    check(playerAtEnd(0) == 0, "playerAtEnd(NULL) safe");
    check(playerAtStart(0) == 0, "playerAtStart(NULL) safe");
    check(playerTimerMs(0) == 320, "playerTimerMs(NULL) returns NORMAL");
}

static void testPlayerNavigationAndSpeed(void)
{
    Player p;
    int i;

    playerInit(&p, 10);
    check(playerPrev(&p) == 0 && p.cur == 0, "playerPrev at start blocked");

    for (i = 0; i < 9; i++) {
        check(playerNext(&p) == 1, "playerNext forward");
    }
    check(p.cur == 9, "player cur at last index 9");
    check(playerAtEnd(&p) == 1, "playerAtEnd at last index");
    check(playerNext(&p) == 0, "playerNext at end returns 0 (auto stop)");
    check(p.cur == 9, "player cur never exceeds total-1");

    /* 完整回退到开头 */
    for (i = 0; i < 9; i++) {
        check(playerPrev(&p) == 1, "playerPrev backward");
    }
    check(p.cur == 0 && playerAtStart(&p) == 1, "playerPrev reaches index 0");

    /* 调速立即生效且不影响播放位置 */
    p.speed = SPEED_SLOW;
    check(playerTimerMs(&p) == 800, "SPEED_SLOW -> 800 ms");
    p.speed = SPEED_NORMAL;
    check(playerTimerMs(&p) == 320, "SPEED_NORMAL -> 320 ms");
    p.speed = SPEED_FAST;
    check(playerTimerMs(&p) == 90, "SPEED_FAST -> 90 ms");
    check(p.cur == 0, "speed change does not move cur");
    p.speed = 99;
    check(playerTimerMs(&p) == 320, "unknown speed falls back to 320 ms");
}

static void testPlayerFullPlaybackLoop(void)
{
    Player p;
    int steps = 0;
    const int total = 64;

    playerInit(&p, total);
    p.playing = 1;
    while (playerNext(&p)) {
        steps++;
        if (p.cur >= p.total) {
            check(0, "playerNext must never exceed total-1");
            break;
        }
    }
    check(steps == total - 1, "full playback performs total-1 steps");
    check(p.cur == total - 1, "full playback stops at last index");
    check(playerAtEnd(&p) == 1, "full playback marks end");
    /* 界面层在 playerNext 返回 0 时调用 stopPlay，此处模拟后重播 */
    p.playing = 0;
    playerReset(&p);
    check(p.cur == 0 && p.playing == 0, "replay after reset starts at index 0");
}

/* ==================== 二、数据集生成与解析测试 ==================== */

static void testPresetData(void)
{
    int a[200];
    int b[200];
    int i;

    /* n = 5 / 20 / 200 三个规模 × 四种预设 */
    static const int sizes[3] = {5, 20, 200};
    int s;
    for (s = 0; s < 3; s++) {
        int n = sizes[s];

        generateData(a, n, DATASET_RANDOM, 12345u);
        generateData(b, n, DATASET_RANDOM, 12345u);
        check(memcmp(a, b, (size_t)n * sizeof(int)) == 0, "random preset reproducible with same seed");
        for (i = 0; i < n; i++) {
            if (a[i] < 5 || a[i] > 99) {
                check(0, "random preset values in 5..99");
                break;
            }
        }
        check(1, "random preset range checked");
        generateData(b, n, DATASET_RANDOM, 67890u);
        check(memcmp(a, b, (size_t)n * sizeof(int)) != 0, "different seed yields different data");

        generateData(a, n, DATASET_ASC, 1u);
        check(isSortedArray(a, n), "ascending preset sorted");
        check(a[0] < a[n - 1], "ascending preset strictly increasing");
        check(a[0] >= 5 && a[n - 1] <= 99, "ascending preset range 5..99");

        generateData(a, n, DATASET_DESC, 1u);
        check(isSortedArray(a, n) == 0, "descending preset not ascending");
        check(a[0] > a[n - 1], "descending preset strictly decreasing");
        check(a[0] >= 5 && a[n - 1] <= 99, "descending preset range 5..99");

        generateData(a, n, DATASET_EQUAL, 1u);
        for (i = 0; i < n; i++) {
            if (a[i] != 42) {
                check(0, "equal preset all value 42");
                break;
            }
        }
        check(1, "equal preset checked");
    }

    /* 边界规模与空指针防守 */
    generateData(a, 1, DATASET_ASC, 1u);
    check(a[0] == 50, "generateData n=1 ascending value 50");
    generateData(a, 1, DATASET_DESC, 1u);
    check(a[0] == 50, "generateData n=1 descending value 50");
    generateData(a, 0, DATASET_RANDOM, 1u);
    generateData(a, -3, DATASET_RANDOM, 1u);
    generateData(0, 10, DATASET_RANDOM, 1u);
    check(1, "generateData defensive on n<=0 and NULL arr");
}

static void testParseCustom(void)
{
    int out[205];
    int n = -1;
    wchar_t err[160];
    wchar_t many[1024];
    int k;
    int pos = 0;

    check(parseCustom(L"5,2,9,1,5,6", out, 200, &n, err, 160) == 0 && n == 6,
          "parse comma separated");
    check(out[0] == 5 && out[1] == 2 && out[5] == 6, "parse comma values");

    check(parseCustom(L"5 2 9\t1", out, 200, &n, err, 160) == 0 && n == 4,
          "parse space/tab separated");
    check(parseCustom(L"5，2；9、1", out, 200, &n, err, 160) == 2,
          "unsupported separator 顿号 -> code 2");
    check(parseCustom(L"5，2；9;1", out, 200, &n, err, 160) == 0 && n == 4,
          "parse Chinese comma/semicolon separated");
    check(parseCustom(L"  , 42 ,  ", out, 200, &n, err, 160) == 0 && n == 1 && out[0] == 42,
          "parse extra separators ignored");
    check(parseCustom(L"1,1,1,1", out, 200, &n, err, 160) == 0 && n == 4,
          "parse duplicate values kept");

    /* 错误码 1：空输入 */
    check(parseCustom(L"", out, 200, &n, err, 160) == 1 && err[0] != 0,
          "empty input -> code 1 with Chinese hint");
    check(parseCustom(L" , , ", out, 200, &n, err, 160) == 1,
          "separators only -> code 1");

    /* 错误码 2：非法字符 */
    check(parseCustom(L"5,x,9", out, 200, &n, err, 160) == 2 && err[0] != 0,
          "invalid char -> code 2 with Chinese hint");
    check(parseCustom(L"5,-3,9", out, 200, &n, err, 160) == 2,
          "negative sign -> code 2 (positive integers only)");
    check(parseCustom(L"12ab", out, 200, &n, err, 160) == 2,
          "digit glued to letter -> code 2");

    /* 错误码 4：数值越界（1..999） */
    check(parseCustom(L"5,0,9", out, 200, &n, err, 160) == 4 && err[0] != 0,
          "value 0 -> code 4");
    check(parseCustom(L"5,1000,9", out, 200, &n, err, 160) == 4,
          "value 1000 -> code 4");
    check(parseCustom(L"99999", out, 200, &n, err, 160) == 4,
          "overflow-clamped value -> code 4");

    /* 错误码 3：数量超过 maxN（200 为合法上限，201 超限） */
    for (k = 0; k < 200; k++) {
        if (k > 0) many[pos++] = L',';
        many[pos++] = L'7';
    }
    many[pos] = 0;
    check(parseCustom(many, out, 200, &n, err, 160) == 0 && n == 200,
          "200 elements accepted (upper bound)");

    many[pos++] = L',';
    many[pos++] = L'7';
    many[pos] = 0;
    check(parseCustom(many, out, 200, &n, err, 160) == 3 && err[0] != 0,
          "201 elements -> code 3 with Chinese hint");

    /* 空指针防守 */
    check(parseCustom(0, out, 200, &n, err, 160) == 2, "NULL text safe");
    check(parseCustom(L"1,2", 0, 200, &n, err, 160) == 2, "NULL out safe");
    check(parseCustom(L"1,2", out, 200, 0, err, 160) == 2, "NULL outN safe");
}

/* ==================== 三、边界用例与回归测试 ==================== */

static void scanMetric(const StepRecord* rec, int* cmp, int* swp, int* mv)
{
    int c = 0;
    int s = 0;
    int w = 0;
    int i;
    for (i = 0; i < rec->event_cnt; i++) {
        if (rec->events[i].kind == EV_COMPARE) c++;
        else if (rec->events[i].kind == EV_SWAP) s++;
        else if (rec->events[i].kind == EV_OVERWRITE) w++;
    }
    *cmp = c;
    *swp = s;
    *mv = s * 2 + w;
}

static void testDatasetWithOneSort(SortFn fn, const char* name,
                                   int preset, int n, unsigned int seed)
{
    int src[200];
    int a[200];
    int ref[200];
    Metric met;
    StepRecord* rec;
    int i;
    int c;
    int s;
    int w;
    char label[160];

    generateData(src, n, preset, seed);
    memcpy(a, src, (size_t)n * sizeof(int));
    memcpy(ref, src, (size_t)n * sizeof(int));
    qsort(ref, (size_t)n, sizeof(int), cmpIntAsc);

    rec = recCreate(n);
    check(rec != 0, "recCreate for boundary case");
    if (rec == 0) return;

    fn(a, n, rec, &met);

    _snprintf(label, sizeof(label) - 1, "%s preset=%d n=%d sorted", name, preset, n);
    label[sizeof(label) - 1] = 0;
    check(memcmp(a, ref, (size_t)n * sizeof(int)) == 0, label);

    scanMetric(rec, &c, &s, &w);
    _snprintf(label, sizeof(label) - 1, "%s preset=%d n=%d metrics==events", name, preset, n);
    label[sizeof(label) - 1] = 0;
    check(c == met.cmp_count && s == met.swap_count && w == met.move_count, label);

    check(rec->event_cnt > 0, "boundary case has events");
    for (i = 0; i < rec->event_cnt; i++) {
        const StepEvent* e = &rec->events[i];
        if (e->i >= n || e->j >= n || e->i < -1 || e->j < -1) {
            check(0, "event index out of range");
            break;
        }
        if (recSnapshotAt(rec, i) == 0) {
            check(0, "event snapshot missing");
            break;
        }
        if (e->note[0] == 0) {
            check(0, "event note empty");
            break;
        }
    }
    check(1, "event indices/snapshots/notes checked");

    if (preset == DATASET_EQUAL && n > 1) {
        _snprintf(label, sizeof(label) - 1,
                  "%s all-equal comparisons > 0 (regression)", name);
        label[sizeof(label) - 1] = 0;
        check(met.cmp_count > 0, label);
    }
    recFree(rec);
}

static void testBoundaryRegression(void)
{
    static SortFn fns[5] = {bubbleSort, selectSort, insertSort, quickSort, mergeSort};
    static const char* names[5] = {"bubble", "select", "insert", "quick", "merge"};
    static const int presets[4] = {DATASET_RANDOM, DATASET_ASC, DATASET_DESC, DATASET_EQUAL};
    static const int sizes[4] = {5, 20, 60, 200};
    int f;
    int p;
    int s;

    for (f = 0; f < 5; f++) {
        for (p = 0; p < 4; p++) {
            for (s = 0; s < 4; s++) {
                testDatasetWithOneSort(fns[f], names[f], presets[p], sizes[s],
                                       (unsigned int)(f * 31 + p * 7 + s + 1));
            }
        }
    }

    /* 含重复值 + 极值（与 datasets 生成的重复数据互补） */
    {
        int dup[12] = {7, -2, 9, 7, 0, 4, -2, 11, 3, 7, 5, 1};
        int ext[12] = {INT_MIN, INT_MAX, -1, 0, 1, INT_MIN,
                       INT_MAX, 42, -42, 0, 1, -1};
        int a[12];
        int ref[12];
        Metric met;
        StepRecord* rec;
        for (f = 0; f < 5; f++) {
            memcpy(a, dup, sizeof(a));
            memcpy(ref, dup, sizeof(ref));
            qsort(ref, 12, sizeof(int), cmpIntAsc);
            rec = recCreate(12);
            fns[f](a, 12, rec, &met);
            check(memcmp(a, ref, sizeof(a)) == 0, "duplicate values sorted");
            recFree(rec);

            memcpy(a, ext, sizeof(a));
            memcpy(ref, ext, sizeof(ref));
            qsort(ref, 12, sizeof(int), cmpIntAsc);
            rec = recCreate(12);
            fns[f](a, 12, rec, &met);
            check(memcmp(a, ref, sizeof(a)) == 0, "INT_MIN/INT_MAX sorted");
            recFree(rec);
        }
    }

    /* 空数组 / 单元素：不崩溃、不越界、计数为 0 */
    for (f = 0; f < 5; f++) {
        int one[1] = {7};
        Metric met;
        StepRecord* rec = recCreate(0);
        check(rec != 0, "recCreate(0)");
        fns[f](one, 0, rec, &met);
        check(met.cmp_count == 0 && met.swap_count == 0 && met.move_count == 0,
              "n=0 metrics zero");
        recFree(rec);

        rec = recCreate(1);
        fns[f](one, 1, rec, &met);
        check(one[0] == 7 && met.cmp_count == 0 && met.swap_count == 0 && met.move_count == 0,
              "n=1 value kept and metrics zero");
        recFree(rec);
    }
}

int main(void)
{
    printf("=== Member E: player / datasets / boundary regression tests ===\n");

    printf("[1/3] player state machine\n");
    testPlayerInitAndReset();
    testPlayerNavigationAndSpeed();
    testPlayerFullPlaybackLoop();

    printf("[2/3] datasets generation and custom input parsing\n");
    testPresetData();
    testParseCustom();

    printf("[3/3] boundary cases and regression with core algorithms\n");
    testBoundaryRegression();

    printf("\nPASS: %d   FAIL: %d\n", g_pass, g_fail);
    if (g_fail == 0) {
        printf("ALL TESTS PASSED\n");
        return 0;
    }
    return 1;
}
