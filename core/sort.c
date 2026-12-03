#include<stdlib.h>
#include "sort.h"
#include "recorder.h"
#include "metrics.h"
//冒泡排序 
void bubbleSort(int* arr, int n, StepRecord* rec, Metric* met)
{
    resetMetric(met);
    for (int i = 0; i < n - 1; i++)
    {
        for (int j = 0; j < n - 1 - i; j++)
        {
            met->cmp_count++;
            if (arr[j] > arr[j + 1])
            {
                int t = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = t;
                met->swap_count++;
                saveStep(rec, arr);
            }
        }
    }
}
//选择排序 
void selectSort(int* arr, int n, StepRecord* rec, Metric* met)
{
    met->cmp_count = 0;
    met->swap_count= 0;
    saveStep(rec, arr);

    for(int i = 0; i < n - 1; i++)
    {
        int minIdx = i;
        for(int j = i + 1; j < n; j++)
        {
            met->cmp_count++;
            if(arr[j] < arr[minIdx])
            {
                minIdx = j;
            }
        }
        if(minIdx != i)
        {
            int t = arr[i];
            arr[i] = arr[minIdx];
            arr[minIdx] = t;
            met->swap_count++;
        }
        saveStep(rec, arr);
    }
}

// 直接插入排序
void insertSort(int* arr, int n, StepRecord* rec, Metric* met)
{
    met->cmp_count = 0;
    met->swap_count = 0;
    saveStep(rec, arr);

    for(int i = 1; i < n; i++)
    {
        int key = arr[i];
        int j = i - 1;
        while(j >= 0)
        {
            met->cmp_count++;
            if(arr[j] > key)
            {
                arr[j + 1] = arr[j];
                // 这里我们和小组约定：移位不算swap，只计数比较
                j--;
            }
            else
            {
                break;
            }
        }
        arr[j + 1] = key;
        saveStep(rec, arr);
    }
}

// 快排内部递归函数
static void qs(int* a, int l, int r, StepRecord* rec, Metric* met)
{
    if(l >= r) return;
    int i = l, j = r;
    int pivot = a[(l + r) / 2];
    while(i <= j)
    {
        while(a[i] < pivot)
        {
            met->cmp_count++;
            i++;
        }
        while(a[j] > pivot)
        {
            met->cmp_count++;
            j--;
        }
        if(i <= j)
        {
            int t = a[i];
            a[i] = a[j];
            a[j] = t;
            met->swap_count++;
            i++;
            j--;
        }
    }
    saveStep(rec, a);
    qs(a, l, j, rec, met);
    qs(a, i, r, rec, met);
}
void quickSort(int* arr, int n, StepRecord* rec, Metric* met)
{
    met->cmp_count = 0;
    met->swap_count = 0;
    saveStep(rec, arr);
    qs(arr, 0, n - 1, rec, met);
}

// 归并排序内部
static void merge(int* a, int l, int mid, int r, StepRecord* rec, Metric* met)
{
    int len = r - l + 1;
    int* tmp = (int*)malloc(len * sizeof(int));
    int i = l, j = mid + 1, k = 0;
    while(i <= mid && j <= r)
    {
        met->cmp_count++;
        if(a[i] <= a[j])
            tmp[k++] = a[i++];
        else
            tmp[k++] = a[j++];
    }
    while(i <= mid) tmp[k++] = a[i++];
    while(j <= r) tmp[k++] = a[j++];

    for(int p = 0; p < len; p++)
        a[l + p] = tmp[p];
    free(tmp);
    saveStep(rec, a);
}
static void ms(int* a, int l, int r, StepRecord* rec, Metric* met)
{
    if(l >= r) return;
    int mid = (l + r) / 2;
    ms(a, l, mid, rec, met);
    ms(a, mid + 1, r, rec, met);
    merge(a, l, mid, r, rec, met);
}
void mergeSort(int* arr, int n, StepRecord* rec, Metric* met)
{
    met->cmp_count = 0;
    met->swap_count = 0;
    saveStep(rec, arr);
    ms(arr, 0, n - 1, rec, met);
}
