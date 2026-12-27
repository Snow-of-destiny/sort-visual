/*
 * 算法层断言测试：排序结果、统计口径、边界输入。
 * 不依赖界面，可直接编译为控制台程序运行。
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <limits.h>

#include "../core/sort.h"
#include "../core/recorder.h"
#include "../core/metrics.h"
#include "../datasets.h"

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

static void fillPattern(int* a, int n, int pattern, unsigned int seed)
{
    unsigned int s = seed != 0u ? seed : 1u;
    int i;

    for (i = 0; i < n; i++) {
        s = s * 1103515245u + 12345u;
        if (pattern == 0) {
            a[i] = (int)((s >> 16) % 90u) + 5;
        } else if (pattern == 1) {
            a[i] = i + 1;
        } else if (pattern == 2) {
            a[i] = n - i;
        } else if (pattern == 3) {
            a[i] = 42;
        } else {
            a[i] = (int)((s >> 16) % 3u) + 1;
        }
    }
}

static int isSortedArray(const int* a, int n)
{
    int i;
    for (i = 1; i < n; i++) {
        if (a[i - 1] > a[i]) {
            return 0;
        }
    }
    return 1;
}

static int cmpIntAsc(const void* a, const void* b)
{
    int x = *(const int*)a;
    int y = *(const int*)b;
    if (x < y) return -1;
    if (x > y) return 1;
    return 0;
}

typedef void (*SortFn)(int*, int, StepRecord*, Metric*);

static void scanMetric(const StepRecord* rec, int* cmp, int* swp, int* mv)
{
    int c = 0;
    int s = 0;
    int w = 0;
    int i;

    for (i = 0; i < rec->event_cnt; i++) {
        if (rec->events[i].kind == EV_COMPARE) {
            c++;
        } else if (rec->events[i].kind == EV_SWAP) {
            s++;
        } else if (rec->events[i].kind == EV_OVERWRITE) {
            w++;
        }
    }

    *cmp = c;
    *swp = s;
    *mv = s * 2 + w;
}

static void testOne(const char* name, SortFn fn, int n, int pattern, int withRec)
{
    int src[256];
    int a[256];
    int ref[256];
    Metric met;
    StepRecord* rec = 0;
    char label[160];

    fillPattern(src, n, pattern, (unsigned int)(n * 7 + pattern + 1));
    memcpy(a, src, (size_t)n * sizeof(int));
    memcpy(ref, src, (size_t)n * sizeof(int));
    qsort(ref, (size_t)n, sizeof(int), cmpIntAsc);

    if (withRec) {
        rec = recCreate(n);
        check(rec != 0, "recCreate");
    }

    met.cmp_count = -1;
    met.swap_count = -1;
    met.move_count = -1;
    fn(a, n, rec, &met);

    _snprintf(label, sizeof(label) - 1, "%s n=%d pattern=%d rec=%d sorted",
              name, n, pattern, withRec);
    label[sizeof(label) - 1] = 0;
    check(memcmp(a, ref, (size_t)n * sizeof(int)) == 0, label);

    if (withRec && rec != 0) {
        int c;
        int s;
        int w;

        scanMetric(rec, &c, &s, &w);
        _snprintf(label, sizeof(label) - 1, "%s n=%d metrics match events", name, n);
        label[sizeof(label) - 1] = 0;
        check(c == met.cmp_count && s == met.swap_count && w == met.move_count, label);

        check(rec->event_cnt > 0, "event count > 0");
        if (n > 0) {
            check(rec->snap_cnt > 0, "snapshot count > 0");
        }
        if (rec->snap_cnt > 0) {
            const int* last = rec->snaps[rec->snap_cnt - 1];
            _snprintf(label, sizeof(label) - 1, "%s n=%d final snapshot sorted", name, n);
            label[sizeof(label) - 1] = 0;
            check(isSortedArray(last, n), label);
        }
        recFree(rec);
    }
}

static void testBoundaries(SortFn fn, const char* name)
{
    int a[1];
    Metric met;
    StepRecord* rec;

    /* 空数组：不崩溃，仍产生 INIT/DONE */
    a[0] = 0;
    rec = recCreate(0);
    check(rec != 0, "recCreate(0)");
    fn(a, 0, rec, &met);
    check(rec->event_cnt >= 2, "n=0 events");
    check(met.cmp_count == 0 && met.swap_count == 0 && met.move_count == 0, "n=0 metrics zero");
    recFree(rec);

    fn(a, 0, 0, &met);
    check(met.cmp_count == 0, "n=0 rec=NULL");

    /* 单元素 */
    a[0] = 7;
    rec = recCreate(1);
    fn(a, 1, rec, &met);
    check(a[0] == 7, "n=1 value kept");
    check(met.cmp_count == 0 && met.swap_count == 0 && met.move_count == 0, "n=1 metrics zero");
    recFree(rec);

    (void)name;
}

static void testSpecific(void)
{
    int a[20];
    Metric met;
    StepRecord* rec;
    int i;

    /* 冒泡：已有序时提前结束，比较 n-1 次、交换 0 次 */
    for (i = 0; i < 20; i++) a[i] = i + 1;
    rec = recCreate(20);
    bubbleSort(a, 20, rec, &met);
    check(met.cmp_count == 19, "bubble sorted comparisons == n-1");
    check(met.swap_count == 0, "bubble sorted swaps == 0");
    recFree(rec);

    /* 插入：已有序时比较 n-1 次，每个元素各写回一次 */
    for (i = 0; i < 20; i++) a[i] = i + 1;
    rec = recCreate(20);
    insertSort(a, 20, rec, &met);
    check(met.cmp_count == 19, "insert sorted comparisons == n-1");
    check(met.move_count == 19, "insert sorted moves == n-1");
    check(met.swap_count == 0, "insert sorted swaps == 0");
    recFree(rec);

    /* 快速排序：全相同数组的比较次数必须非 0（预研问题的回归用例） */
    for (i = 0; i < 20; i++) a[i] = 42;
    rec = recCreate(20);
    quickSort(a, 20, rec, &met);
    check(met.cmp_count > 0, "quick all-equal comparisons > 0");
    check(isSortedArray(a, 20), "quick all-equal sorted");
    check(rec->snap_cnt > 0, "quick all-equal snapshots");
    recFree(rec);

    /* 归并：统计口径 = 2*交换 + 回写 */
    fillPattern(a, 20, 0, 99u);
    rec = recCreate(20);
    mergeSort(a, 20, rec, &met);
    check(met.swap_count == 0, "merge swaps == 0");
    {
        int c;
        int s;
        int w;
        scanMetric(rec, &c, &s, &w);
        check(c == met.cmp_count, "merge comparisons match");
        check(w == met.move_count, "merge moves match");
    }
    recFree(rec);
}

static void testRecorder(void)
{
    int a[8] = {4, 2, 6, 1, 3, 5, 7, 0};
    StepRecord* rec = recCreate(8);
    Metric met;
    int i;

    bubbleSort(a, 8, rec, &met);

    for (i = 0; i < rec->event_cnt; i++) {
        check(rec->events[i].snap >= -1, "event snap index");
        check(rec->events[i].snap < rec->snap_cnt, "event snap in range");
        check(rec->events[i].note[0] != 0, "event has note");
    }

    check(recSnapshotAt(rec, -1) == 0, "snapshot at -1 is NULL");
    check(recSnapshotAt(rec, rec->event_cnt) == 0, "snapshot at end is NULL");
    check(recSnapshotAt(rec, 0) != 0, "snapshot at 0 exists");

    recFree(rec);
}

static void testDatasets(void)
{
    int a[200];
    int out[200];
    int n = 0;
    wchar_t err[160];

    generateData(a, 20, DATASET_ASC, 1u);
    check(isSortedArray(a, 20), "ascending preset sorted");
    check(a[0] < a[19], "ascending preset increasing");

    generateData(a, 20, DATASET_DESC, 1u);
    check(a[0] > a[19], "descending preset decreasing");

    generateData(a, 20, DATASET_EQUAL, 1u);
    check(a[0] == 42 && a[19] == 42, "equal preset");

    check(parseCustom(L"5,2,9,1,5,6", out, 200, &n, err, 160) == 0 && n == 6,
          "parse comma list");
    check(out[0] == 5 && out[3] == 1, "parse values");

    check(parseCustom(L"5 2 9 1", out, 200, &n, err, 160) == 0 && n == 4,
          "parse space list");

    check(parseCustom(L"5，2，9，1", out, 200, &n, err, 160) == 0 && n == 4,
          "parse fullwidth comma");

    check(parseCustom(L"", out, 200, &n, err, 160) == 1, "parse empty rejected");
    check(parseCustom(L"5,x,9", out, 200, &n, err, 160) == 2, "parse invalid rejected");
    check(parseCustom(L"5,1000", out, 200, &n, err, 160) == 4, "parse range rejected");

    {
        wchar_t big[2048];
        int k;
        int pos = 0;
        for (k = 0; k < 205; k++) {
            if (k > 0) big[pos++] = L',';
            big[pos++] = L'1';
        }
        big[pos] = 0;
        check(parseCustom(big, out, 200, &n, err, 160) == 3, "parse too many rejected");
    }
}

static int snapshotsFollowEvents(SortFn fn, const int* src, int n)
{
    int a[64];
    int exp[64];
    Metric met;
    StepRecord* rec;
    const int* prev = 0;
    const int* cur;
    const StepEvent* e;
    int i;
    int ok = 1;

    memcpy(a, src, (size_t)n * sizeof(int));
    rec = recCreate(n);
    if (rec == 0) {
        return 0;
    }

    fn(a, n, rec, &met);
    for (i = 0; i < rec->event_cnt && ok; i++) {
        e = &rec->events[i];
        cur = recSnapshotAt(rec, i);
        if (cur == 0) {
            ok = 0;
            break;
        }

        if (i == 0) {
            if (e->kind != EV_INIT ||
                memcmp(cur, src, (size_t)n * sizeof(int)) != 0) {
                ok = 0;
            }
        } else if (prev != 0) {
            memcpy(exp, prev, (size_t)n * sizeof(int));
            if (e->kind == EV_SWAP) {
                if (e->i < 0 || e->i >= n || e->j < 0 || e->j >= n) {
                    ok = 0;
                } else {
                    int t = exp[e->i];
                    exp[e->i] = exp[e->j];
                    exp[e->j] = t;
                }
            } else if (e->kind == EV_OVERWRITE) {
                if (e->i < 0 || e->i >= n || cur[e->i] != e->value) {
                    ok = 0;
                } else {
                    exp[e->i] = e->value;
                }
            }
            if (ok && memcmp(exp, cur, (size_t)n * sizeof(int)) != 0) {
                ok = 0;
            }
        }
        prev = cur;
    }

    recFree(rec);
    return ok;
}

static void testCoreHardening(void)
{
    static SortFn fns[5] = {bubbleSort, selectSort, insertSort, quickSort, mergeSort};
    static const char* names[5] = {"bubble", "select", "insert", "quick", "merge"};
    int sample[12] = {7, -2, 9, 7, 0, 4, -2, 11, 3, 7, 5, 1};
    int extremes[12] = {INT_MIN, INT_MAX, -1, 0, 1, INT_MIN,
                        INT_MAX, 42, -42, 0, 1, -1};
    int a[12];
    int b[12];
    int ref[12];
    int i;
    int k;
    char label[128];
    Metric met;
    Metric met2;
    StepRecord* rec;
    int all[256];

    for (k = 0; k < 5; k++) {
        _snprintf(label, sizeof(label) - 1,
                  "%s snapshots follow EV_SWAP/EV_OVERWRITE transitions", names[k]);
        label[sizeof(label) - 1] = 0;
        check(snapshotsFollowEvents(fns[k], sample, 12), label);
    }

    for (k = 0; k < 5; k++) {
        memcpy(a, extremes, sizeof(a));
        memcpy(ref, extremes, sizeof(ref));
        qsort(ref, 12, sizeof(int), cmpIntAsc);
        rec = recCreate(12);
        fns[k](a, 12, rec, &met);

        _snprintf(label, sizeof(label) - 1, "%s INT_MIN/INT_MAX sorted", names[k]);
        label[sizeof(label) - 1] = 0;
        check(memcmp(a, ref, sizeof(a)) == 0, label);

        _snprintf(label, sizeof(label) - 1, "%s extremes metrics match events", names[k]);
        label[sizeof(label) - 1] = 0;
        {
            int c;
            int s;
            int w;
            scanMetric(rec, &c, &s, &w);
            check(c == met.cmp_count && s == met.swap_count && w == met.move_count, label);
        }
        recFree(rec);

        memcpy(b, extremes, sizeof(b));
        fns[k](b, 12, 0, &met2);
        _snprintf(label, sizeof(label) - 1, "%s extremes no-record sorted", names[k]);
        label[sizeof(label) - 1] = 0;
        check(memcmp(b, ref, sizeof(b)) == 0, label);
        _snprintf(label, sizeof(label) - 1, "%s record flag does not change metrics", names[k]);
        label[sizeof(label) - 1] = 0;
        check(met2.cmp_count == met.cmp_count &&
              met2.swap_count == met.swap_count &&
              met2.move_count == met.move_count, label);
    }

    /* 记录器边界与截断：真实走到 20 万事件上限后再追加一次。 */
    check(recCreate(-1) == 0, "recCreate negative rejected");
    check(recCreate(REC_MAX_ITEMS + 1) == 0, "recCreate over max rejected");
    rec = recCreate(REC_MAX_ITEMS);
    check(rec != 0, "recCreate max accepted");
    recFree(rec);

    check(recSnapshot(0, sample) == -1, "recSnapshot NULL rec");
    recEvent(0, EV_COMPARE, 0, 1, 0, -1, L"x");
    check(recIsTruncated(0) == 0, "recEvent NULL rec is harmless");

    rec = recCreate(4);
    check(recSnapshot(rec, sample) == 0, "recorder initial snapshot");
    for (i = 0; i < REC_MAX_EVENTS + 5; i++) {
        recEvent(rec, EV_COMPARE, 0, 1, 0, -1, L"x");
    }
    check(recIsTruncated(rec) == 1, "recorder truncated at event limit");
    check(rec->event_cnt == REC_MAX_EVENTS, "recorder event count capped");
    check(recSnapshot(rec, sample) == rec->snap_cnt - 1,
          "recorder reuses last snapshot after truncation");
    recFree(rec);

    /* 全相同数组是快排最坏划分：固定检验统计口径，并确保不栈溢出。 */
    for (i = 0; i < 256; i++) all[i] = 42;
    quickSort(all, 256, 0, &met);
    check(isSortedArray(all, 256), "quick n=256 all-equal sorted");
    check(met.cmp_count == 256 * 255 / 2, "quick n=256 all-equal comparisons");
    check(met.swap_count == 2 * (256 - 1), "quick n=256 all-equal swaps");
    check(met.move_count == 4 * (256 - 1), "quick n=256 all-equal moves");
}

int main(void)
{
    static SortFn fns[5] = {bubbleSort, selectSort, insertSort, quickSort, mergeSort};
    static const char* names[5] = {"bubble", "select", "insert", "quick", "merge"};
    static const int sizes[6] = {0, 1, 2, 5, 20, 60};
    int f;
    int s;
    int p;

    printf("=== Sort Visualizer core tests ===\n");

    for (f = 0; f < 5; f++) {
        for (s = 0; s < 6; s++) {
            for (p = 0; p < 5; p++) {
                testOne(names[f], fns[f], sizes[s], p, sizes[s] <= 60);
            }
        }
        testOne(names[f], fns[f], 200, 0, 1);
        testOne(names[f], fns[f], 200, 3, 1);
        testBoundaries(fns[f], names[f]);
    }

    testSpecific();
    testRecorder();
    testDatasets();
    testCoreHardening();

    printf("\nPASS: %d   FAIL: %d\n", g_pass, g_fail);
    if (g_fail == 0) {
        printf("ALL TESTS PASSED\n");
        return 0;
    }

    return 1;
}
