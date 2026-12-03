#ifndef RECORDER_H
#define RECORDER_H

typedef struct {
    int** steps;
    int step_cnt;
    int arr_len;
} StepRecord;

StepRecord* createRecord(int len);
void saveStep(StepRecord* rec, int* arr);
void printAllSteps(StepRecord* rec);
void freeRecord(StepRecord* rec);

#endif
