#ifndef SORT_H
#define SORT_H
#include "recorder.h"
#include "metrics.h"

void bubbleSort(int* arr, int n, StepRecord* rec, Metric* met);
void selectSort(int* arr, int n, StepRecord* rec, Metric* met);
void insertSort(int* arr, int n, StepRecord* rec, Metric* met);
void quickSort(int* arr, int n, StepRecord* rec, Metric* met);
void mergeSort(int* arr, int n, StepRecord* rec, Metric* met);

#endif
