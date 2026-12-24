#ifndef RECORDER_H
#define RECORDER_H

typedef enum {
    EVENT_INIT = 0,
    EVENT_COMPARE,
    EVENT_SWAP,
    EVENT_MOVE,
    EVENT_PIVOT
} EventKind;

typedef struct {
    EventKind kind;
    int i;
    int j;
    int pivot;
} StepEvent;

typedef struct {
    int **steps;       // 每一步保存的数组快照
    int step_cnt;      // 当前快照数量
    int step_cap;      // steps 的容量
    int arr_len;       // 数组长度

    StepEvent *events; // 事件流，和 steps 一一对应
    int event_cnt;
    int event_cap;
} StepRecord;

StepRecord* createRecord(int len);
void saveStep(StepRecord* rec, int* arr);
void recordEvent(StepRecord* rec, EventKind kind, int i, int j, int pivot);
void printAllSteps(StepRecord* rec);
void freeRecord(StepRecord* rec);

#endif
