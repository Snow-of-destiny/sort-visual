#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <wchar.h>

#include "sort.h"
#include "recorder.h"
#include "metrics.h"

/* ------------------------------------------------------------------ */
/* 录制辅助                                                            */
/* ------------------------------------------------------------------ */

static void emit(StepRecord* rec, EventKind kind, int i, int j,
                 int value, int pivot, const wchar_t* fmt, ...)
{
    wchar_t note[120];
    va_list ap;

    if (rec == 0 || rec->truncated) {
        return;
    }

    note[0] = 0;
    if (fmt != 0) {
        va_start(ap, fmt);
        _vsnwprintf(note, 119, fmt, ap);
        va_end(ap);
        note[119] = 0;
    }

    recEvent(rec, kind, i, j, value, pivot, note);
}

static void takeShot(StepRecord* rec, const int* arr)
{
    if (rec != 0) {
        recSnapshot(rec, arr);
    }
}

static void emitDone(StepRecord* rec, const Metric* met)
{
    emit(rec, EV_DONE, -1, -1, 0, -1,
         L"排序完成：共比较 %d 次，交换 %d 次，移动 %d 次",
         met->cmp_count, met->swap_count, met->move_count);
}

static void swapValue(int* a, int* b)
{
    int t = *a;
    *a = *b;
    *b = t;
}

/* ------------------------------------------------------------------ */
/* 冒泡排序                                                            */
/* ------------------------------------------------------------------ */

void bubbleSort(int* arr, int n, StepRecord* rec, Metric* met)
{
    int i;
    int j;

    resetMetric(met);
    if (arr == 0 || n < 0) {
        return;
    }

    takeShot(rec, arr);
    emit(rec, EV_INIT, -1, -1, 0, -1, L"载入 %d 个元素，开始冒泡排序", n);

    if (n <= 1) {
        if (n == 1) {
            emit(rec, EV_MARK_SORTED, 0, 0, arr[0], -1, L"只有一个元素，天然有序");
        }
        emitDone(rec, met);
        return;
    }

    for (i = 0; i < n - 1; i++) {
        int swapped = 0;

        for (j = 0; j < n - 1 - i; j++) {
            met->cmp_count++;
            emit(rec, EV_COMPARE, j, j + 1, arr[j], -1,
                 L"比较 a[%d]=%d 与 a[%d]=%d", j, arr[j], j + 1, arr[j + 1]);

            if (arr[j] > arr[j + 1]) {
                int left = arr[j];
                int right = arr[j + 1];

                swapValue(&arr[j], &arr[j + 1]);
                met->swap_count++;
                met->move_count += 2;
                takeShot(rec, arr);
                emit(rec, EV_SWAP, j, j + 1, left, -1,
                     L"逆序，交换 a[%d]=%d 与 a[%d]=%d", j, left, j + 1, right);
                swapped = 1;
            }
        }

        emit(rec, EV_MARK_SORTED, n - 1 - i, n - 1 - i, arr[n - 1 - i], -1,
             L"第 %d 轮结束，a[%d]=%d 已就位", i + 1, n - 1 - i, arr[n - 1 - i]);

        if (!swapped) {
            if (n - 2 - i >= 0) {
                emit(rec, EV_MARK_SORTED, 0, n - 2 - i, 0, -1,
                     L"本轮没有发生交换，剩余 %d 个元素已经有序", n - 1 - i);
            }
            break;
        }
    }

    emitDone(rec, met);
}

/* ------------------------------------------------------------------ */
/* 选择排序                                                            */
/* ------------------------------------------------------------------ */

void selectSort(int* arr, int n, StepRecord* rec, Metric* met)
{
    int i;
    int j;

    resetMetric(met);
    if (arr == 0 || n < 0) {
        return;
    }

    takeShot(rec, arr);
    emit(rec, EV_INIT, -1, -1, 0, -1, L"载入 %d 个元素，开始选择排序", n);

    if (n <= 1) {
        if (n == 1) {
            emit(rec, EV_MARK_SORTED, 0, 0, arr[0], -1, L"只有一个元素，天然有序");
        }
        emitDone(rec, met);
        return;
    }

    for (i = 0; i < n - 1; i++) {
        int minIdx = i;

        for (j = i + 1; j < n; j++) {
            met->cmp_count++;
            emit(rec, EV_COMPARE, minIdx, j, arr[minIdx], -1,
                 L"在未排序区比较 a[%d]=%d 与 a[%d]=%d", minIdx, arr[minIdx], j, arr[j]);
            if (arr[j] < arr[minIdx]) {
                minIdx = j;
            }
        }

        if (minIdx != i) {
            int oldI = arr[i];
            int oldMin = arr[minIdx];

            swapValue(&arr[i], &arr[minIdx]);
            met->swap_count++;
            met->move_count += 2;
            takeShot(rec, arr);
            emit(rec, EV_SWAP, i, minIdx, oldI, -1,
                 L"最小值在 a[%d]=%d，与 a[%d]=%d 交换", minIdx, oldMin, i, oldI);
        }

        emit(rec, EV_MARK_SORTED, i, i, arr[i], -1,
             L"a[%d]=%d 已就位", i, arr[i]);
    }

    emit(rec, EV_MARK_SORTED, n - 1, n - 1, arr[n - 1], -1,
         L"a[%d]=%d 已就位", n - 1, arr[n - 1]);
    emitDone(rec, met);
}

/* ------------------------------------------------------------------ */
/* 插入排序                                                            */
/* ------------------------------------------------------------------ */

void insertSort(int* arr, int n, StepRecord* rec, Metric* met)
{
    int i;

    resetMetric(met);
    if (arr == 0 || n < 0) {
        return;
    }

    takeShot(rec, arr);
    emit(rec, EV_INIT, -1, -1, 0, -1, L"载入 %d 个元素，开始插入排序", n);

    if (n <= 1) {
        if (n == 1) {
            emit(rec, EV_MARK_SORTED, 0, 0, arr[0], -1, L"只有一个元素，天然有序");
        }
        emitDone(rec, met);
        return;
    }

    for (i = 1; i < n; i++) {
        int key = arr[i];
        int j = i - 1;

        while (j >= 0) {
            met->cmp_count++;
            emit(rec, EV_COMPARE, j, i, arr[j], -1,
                 L"比较 a[%d]=%d 与待插入值 %d", j, arr[j], key);

            if (arr[j] <= key) {
                break;
            }

            arr[j + 1] = arr[j];
            met->move_count++;
            takeShot(rec, arr);
            emit(rec, EV_OVERWRITE, j + 1, -1, arr[j + 1], -1,
                 L"a[%d]=%d 后移一位到 a[%d]", j, arr[j + 1], j + 1);
            j--;
        }

        arr[j + 1] = key;
        met->move_count++;
        takeShot(rec, arr);
        emit(rec, EV_OVERWRITE, j + 1, -1, key, -1,
             L"将待插入值 %d 写入 a[%d]", key, j + 1);
        emit(rec, EV_MARK_SORTED, 0, i, key, -1,
             L"前 %d 个元素已保持有序", i + 1);
    }

    emitDone(rec, met);
}

/* ------------------------------------------------------------------ */
/* 快速排序（中间元素为基准，Lomuto 划分）                              */
/* ------------------------------------------------------------------ */

static void quickRec(int* arr, int left, int right, StepRecord* rec, Metric* met)
{
    int mid;
    int pivotValue;
    int i;
    int j;
    int p;

    while (left < right) {
        mid = left + (right - left) / 2;
        pivotValue = arr[mid];

        if (mid != right) {
            int a = arr[mid];

            swapValue(&arr[mid], &arr[right]);
            met->swap_count++;
            met->move_count += 2;
            takeShot(rec, arr);
            emit(rec, EV_SWAP, mid, right, a, -1,
                 L"选取中间元素 a[%d]=%d 为基准，移到区间末尾", mid, a);
        }

        emit(rec, EV_PIVOT, right, -1, pivotValue, right,
             L"以 a[%d]=%d 作为基准值 pivot", right, pivotValue);

        i = left - 1;
        for (j = left; j < right; j++) {
            met->cmp_count++;
            emit(rec, EV_COMPARE, j, right, arr[j], -1,
                 L"比较 a[%d]=%d 与基准值 %d", j, arr[j], pivotValue);

            if (arr[j] < pivotValue) {
                i++;
                if (i != j) {
                    int a = arr[i];
                    int b = arr[j];

                    swapValue(&arr[i], &arr[j]);
                    met->swap_count++;
                    met->move_count += 2;
                    takeShot(rec, arr);
                    emit(rec, EV_SWAP, i, j, a, -1,
                         L"%d 小于基准值，交换 a[%d]=%d 与 a[%d]=%d", b, i, a, j, b);
                }
            }
        }

        if (i + 1 != right) {
            int a = arr[i + 1];
            int b = arr[right];

            swapValue(&arr[i + 1], &arr[right]);
            met->swap_count++;
            met->move_count += 2;
            takeShot(rec, arr);
            emit(rec, EV_SWAP, i + 1, right, a, -1,
                 L"基准值归位，交换 a[%d]=%d 与 a[%d]=%d", i + 1, a, right, b);
        }

        p = i + 1;
        emit(rec, EV_MARK_SORTED, p, p, arr[p], -1,
             L"基准值 a[%d]=%d 已就位，左小右大", p, arr[p]);

        /*
         * 只对较小的一侧递归，较大的一侧继续用循环处理。
         * 左右规模相近（左侧至多比右侧多 1 个）时仍先处理左侧，
         * 保持常见演示的事件顺序；其余情况先处理较小侧。
         * 这样最坏情况下递归栈深度也为 O(log n)，不会被全相同或
         * 极端偏斜的输入拖到 O(n) 层而耗尽栈空间。
         */
        if (p - left <= right - p + 1) {
            quickRec(arr, left, p - 1, rec, met);
            left = p + 1;
        } else {
            quickRec(arr, p + 1, right, rec, met);
            right = p - 1;
        }
    }

    if (left == right) {
        emit(rec, EV_MARK_SORTED, left, left, arr[left], -1,
             L"区间只剩一个元素，a[%d]=%d 已就位", left, arr[left]);
    }
}

void quickSort(int* arr, int n, StepRecord* rec, Metric* met)
{
    resetMetric(met);
    if (arr == 0 || n < 0) {
        return;
    }

    takeShot(rec, arr);
    emit(rec, EV_INIT, -1, -1, 0, -1, L"载入 %d 个元素，开始快速排序", n);

    if (n <= 1) {
        if (n == 1) {
            emit(rec, EV_MARK_SORTED, 0, 0, arr[0], -1, L"只有一个元素，天然有序");
        }
        emitDone(rec, met);
        return;
    }

    quickRec(arr, 0, n - 1, rec, met);
    emitDone(rec, met);
}

/* ------------------------------------------------------------------ */
/* 归并排序                                                            */
/* ------------------------------------------------------------------ */

static void mergeRec(int* arr, int* tmp, int left, int right,
                     StepRecord* rec, Metric* met)
{
    int mid;
    int i;
    int j;
    int k;
    int p;

    if (left >= right) {
        return;
    }

    mid = left + (right - left) / 2;
    mergeRec(arr, tmp, left, mid, rec, met);
    mergeRec(arr, tmp, mid + 1, right, rec, met);

    i = left;
    j = mid + 1;
    k = left;

    while (i <= mid && j <= right) {
        met->cmp_count++;
        emit(rec, EV_COMPARE, i, j, arr[i], -1,
             L"归并区间 [%d,%d]：比较左段 a[%d]=%d 与右段 a[%d]=%d",
             left, right, i, arr[i], j, arr[j]);

        if (arr[i] <= arr[j]) {
            tmp[k++] = arr[i++];
        } else {
            tmp[k++] = arr[j++];
        }
    }

    while (i <= mid) {
        tmp[k++] = arr[i++];
    }
    while (j <= right) {
        tmp[k++] = arr[j++];
    }

    for (p = left; p <= right; p++) {
        arr[p] = tmp[p];
        met->move_count++;
        takeShot(rec, arr);
        emit(rec, EV_OVERWRITE, p, -1, arr[p], -1,
             L"合并结果写回 a[%d]=%d", p, arr[p]);
    }
}

void mergeSort(int* arr, int n, StepRecord* rec, Metric* met)
{
    int* tmp;

    resetMetric(met);
    if (arr == 0 || n < 0) {
        return;
    }

    takeShot(rec, arr);
    emit(rec, EV_INIT, -1, -1, 0, -1, L"载入 %d 个元素，开始归并排序", n);

    if (n <= 1) {
        if (n == 1) {
            emit(rec, EV_MARK_SORTED, 0, 0, arr[0], -1, L"只有一个元素，天然有序");
        }
        emitDone(rec, met);
        return;
    }

    tmp = (int*)malloc((size_t)n * sizeof(int));
    if (tmp == 0) {
        if (rec != 0) {
            rec->failed = 1;
        }
        emit(rec, EV_DONE, -1, -1, 0, -1, L"内存不足，排序中止");
        return;
    }

    mergeRec(arr, tmp, 0, n - 1, rec, met);
    free(tmp);

    emit(rec, EV_MARK_SORTED, 0, n - 1, 0, -1, L"所有区间合并完成");
    emitDone(rec, met);
}
