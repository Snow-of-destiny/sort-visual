#ifndef SORT_H
#define SORT_H

#include "recorder.h"
#include "metrics.h"

/*
 * 五种排序算法统一接口。
 * rec 为 NULL 时只排序、只计数，不录制事件（用于大数组基准测试）。
 * met 必须非 NULL。
 */
void bubbleSort(int* arr, int n, StepRecord* rec, Metric* met);
void selectSort(int* arr, int n, StepRecord* rec, Metric* met);
void insertSort(int* arr, int n, StepRecord* rec, Metric* met);
void quickSort(int* arr, int n, StepRecord* rec, Metric* met);
void mergeSort(int* arr, int n, StepRecord* rec, Metric* met);

#endif
