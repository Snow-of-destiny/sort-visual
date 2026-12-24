#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "recorder.h"

#define INIT_STEP_CAP 16

StepRecord* createRecord(int len)
{
    StepRecord* rec = (StepRecord*)malloc(sizeof(StepRecord));
    if (rec == NULL) {
        return NULL;
    }

    rec->arr_len = len;
    rec->step_cnt = 0;
    rec->step_cap = INIT_STEP_CAP;

    rec->steps = (int**)malloc((size_t)rec->step_cap * sizeof(int*));
    rec->events = (StepEvent*)malloc((size_t)rec->step_cap * sizeof(StepEvent));

    rec->event_cnt = 0;
    rec->event_cap = rec->step_cap;

    if (rec->steps == NULL || rec->events == NULL) {
        free(rec->steps);
        free(rec->events);
        free(rec);
        return NULL;
    }

    return rec;
}

void recordEvent(StepRecord* rec, EventKind kind, int i, int j, int pivot)
{
    if (rec == NULL) {
        return;
    }

    if (rec->event_cnt >= rec->event_cap) {
        int new_cap = rec->event_cap * 2;

        StepEvent* p = (StepEvent*)realloc(
            rec->events,
            (size_t)new_cap * sizeof(StepEvent)
        );

        if (p == NULL) {
            return;
        }

        rec->events = p;
        rec->event_cap = new_cap;
    }

    rec->events[rec->event_cnt].kind = kind;
    rec->events[rec->event_cnt].i = i;
    rec->events[rec->event_cnt].j = j;
    rec->events[rec->event_cnt].pivot = pivot;
    rec->event_cnt++;
}

void saveStep(StepRecord* rec, int* arr)
{
    // 关键：rec == NULL 时直接不录制
    if (rec == NULL || arr == NULL || rec->arr_len <= 0) {
        return;
    }

    if (rec->step_cnt >= rec->step_cap) {
        int new_cap = rec->step_cap * 2;

        int** p_steps = (int**)realloc(
            rec->steps,
            (size_t)new_cap * sizeof(int*)
        );

        if (p_steps == NULL) {
            return;
        }

        rec->steps = p_steps;
        rec->step_cap = new_cap;
    }

    int* snapshot = (int*)malloc((size_t)rec->arr_len * sizeof(int));
    if (snapshot == NULL) {
        return;
    }

    memcpy(snapshot, arr, (size_t)rec->arr_len * sizeof(int));
    rec->steps[rec->step_cnt++] = snapshot;
}

void printAllSteps(StepRecord* rec)
{
    if (rec == NULL) {
        return;
    }

    for (int s = 0; s < rec->step_cnt; s++) {
        printf("step %d: ", s);

        for (int i = 0; i < rec->arr_len; i++) {
            printf("%d ", rec->steps[s][i]);
        }

        if (s < rec->event_cnt) {
            const StepEvent* e = &rec->events[s];
            printf(" [event=%d i=%d j=%d pivot=%d]",
                   e->kind, e->i, e->j, e->pivot);
        }

        printf("\n");
    }
}

void freeRecord(StepRecord* rec)
{
    if (rec == NULL) {
        return;
    }

    for (int i = 0; i < rec->step_cnt; i++) {
        free(rec->steps[i]);
    }

    free(rec->steps);
    free(rec->events);
    free(rec);
}

