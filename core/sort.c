#include <stdlib.h>
#include "sort.h"
#include "recorder.h"
#include "metrics.h"

// 冒泡排序
void bubbleSort(int* arr, int n, StepRecord* rec, Metric* met)
{
    resetMetric(met);

    recordEvent(rec, EVENT_INIT, -1, -1, -1);
    saveStep(rec, arr);

    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - 1 - i; j++) {
            met->cmp_count++;
            recordEvent(rec, EVENT_COMPARE, j, j + 1, -1);

            if (arr[j] > arr[j + 1]) {
                int t = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = t;

                met->swap_count++;
                recordEvent(rec, EVENT_SWAP, j, j + 1, -1);
                saveStep(rec, arr);
            }
        }
    }
}

// 选择排序
void selectionSort(int* arr, int n, StepRecord* rec, Metric* met)
{
    resetMetric(met);

    recordEvent(rec, EVENT_INIT, -1, -1, -1);
    saveStep(rec, arr);

    for (int i = 0; i < n - 1; i++) {
        int minIdx = i;

        for (int j = i + 1; j < n; j++) {
            met->cmp_count++;
            recordEvent(rec, EVENT_COMPARE, minIdx, j, -1);

            if (arr[j] < arr[minIdx]) {
                minIdx = j;
            }
        }

        if (minIdx != i) {
            int t = arr[i];
            arr[i] = arr[minIdx];
            arr[minIdx] = t;

            met->swap_count++;
            recordEvent(rec, EVENT_SWAP, i, minIdx, -1);
            saveStep(rec, arr);
        }
    }
}

// 插入排序
void insertionSort(int* arr, int n, StepRecord* rec, Metric* met)
{
    resetMetric(met);

    recordEvent(rec, EVENT_INIT, -1, -1, -1);
    saveStep(rec, arr);

    for (int i = 1; i < n; i++) {
        int key = arr[i];
        int j = i - 1;

        while (j >= 0) {
            met->cmp_count++;
            recordEvent(rec, EVENT_COMPARE, j, i, -1);

            if (arr[j] <= key) {
                break;
            }

            arr[j + 1] = arr[j];
            met->move_count++;
            recordEvent(rec, EVENT_MOVE, j + 1, j, -1);
            j--;
        }

        arr[j + 1] = key;
        met->move_count++;
        recordEvent(rec, EVENT_MOVE, j + 1, i, -1);
        saveStep(rec, arr);
    }
}

// 快速排序
static int partition(int* arr, int left, int right,
                     StepRecord* rec, Metric* met)
{
    int pivot = arr[right];
    int i = left - 1;

    recordEvent(rec, EVENT_PIVOT, -1, right, pivot);

    for (int j = left; j < right; j++) {
        // 每次条件求值都计数，包括 arr[j] >= pivot 的情况
        met->cmp_count++;
        recordEvent(rec, EVENT_COMPARE, j, right, pivot);

        if (arr[j] < pivot) {
            i++;

            int t = arr[i];
            arr[i] = arr[j];
            arr[j] = t;

            met->swap_count++;
            recordEvent(rec, EVENT_SWAP, i, j, pivot);
            saveStep(rec, arr);
        }
    }

    int t = arr[i + 1];
    arr[i + 1] = arr[right];
    arr[right] = t;

    met->swap_count++;
    recordEvent(rec, EVENT_SWAP, i + 1, right, pivot);
    saveStep(rec, arr);

    return i + 1;
}

static void quickSortRec(int* arr, int left, int right,
                         StepRecord* rec, Metric* met)
{
    if (left >= right) {
        return;
    }

    int p = partition(arr, left, right, rec, met);
    quickSortRec(arr, left, p - 1, rec, met);
    quickSortRec(arr, p + 1, right, rec, met);
}

void quickSort(int* arr, int n, StepRecord* rec, Metric* met)
{
    resetMetric(met);

    recordEvent(rec, EVENT_INIT, -1, -1, -1);
    saveStep(rec, arr);

    quickSortRec(arr, 0, n - 1, rec, met);
}

// 归并排序
static void merge(int* arr, int* tmp, int left, int mid, int right,
                  StepRecord* rec, Metric* met)
{
    int i = left;
    int j = mid + 1;
    int k = left;

    while (i <= mid && j <= right) {
        met->cmp_count++;
        recordEvent(rec, EVENT_COMPARE, i, j, -1);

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

    for (int p = left; p <= right; p++) {
        arr[p] = tmp[p];
        met->move_count++;
        recordEvent(rec, EVENT_MOVE, p, -1, -1);
    }

    saveStep(rec, arr);
}

static void mergeSortRec(int* arr, int* tmp, int left, int right,
                         StepRecord* rec, Metric* met)
{
    if (left >= right) {
        return;
    }

    int mid = left + (right - left) / 2;
    mergeSortRec(arr, tmp, left, mid, rec, met);
    mergeSortRec(arr, tmp, mid + 1, right, rec, met);
    merge(arr, tmp, left, mid, right, rec, met);
}

void mergeSort(int* arr, int n, StepRecord* rec, Metric* met)
{
    resetMetric(met);

    int* tmp = (int*)malloc((size_t)n * sizeof(int));
    if (tmp == NULL) {
        return;
    }

    recordEvent(rec, EVENT_INIT, -1, -1, -1);
    saveStep(rec, arr);

    mergeSortRec(arr, tmp, 0, n - 1, rec, met);

    free(tmp);
}
