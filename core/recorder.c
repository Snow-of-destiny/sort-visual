#include <stdlib.h>
#include <string.h>
#include "recorder.h"

#define INIT_CAP 128

static int growEvents(StepRecord* rec)
{
    int newCap;
    StepEvent* p;

    if (rec->event_cnt < rec->event_cap) {
        return 1;
    }

    newCap = rec->event_cap * 2;
    if (newCap > REC_MAX_EVENTS) {
        newCap = REC_MAX_EVENTS;
    }
    if (newCap <= rec->event_cap) {
        return 0;
    }

    p = (StepEvent*)realloc(rec->events, (size_t)newCap * sizeof(StepEvent));
    if (p == 0) {
        return 0;
    }

    rec->events = p;
    rec->event_cap = newCap;
    return 1;
}

static int growSnaps(StepRecord* rec)
{
    int newCap;
    int** p;

    if (rec->snap_cnt < rec->snap_cap) {
        return 1;
    }

    newCap = rec->snap_cap * 2;
    if (newCap > REC_MAX_SNAPSHOTS) {
        newCap = REC_MAX_SNAPSHOTS;
    }
    if (newCap <= rec->snap_cap) {
        return 0;
    }

    p = (int**)realloc(rec->snaps, (size_t)newCap * sizeof(int*));
    if (p == 0) {
        return 0;
    }

    rec->snaps = p;
    rec->snap_cap = newCap;
    return 1;
}

StepRecord* recCreate(int n)
{
    StepRecord* rec;

    if (n < 0 || n > REC_MAX_ITEMS) {
        return 0;
    }

    rec = (StepRecord*)calloc(1, sizeof(StepRecord));
    if (rec == 0) {
        return 0;
    }

    rec->n = n;
    rec->event_cap = INIT_CAP;
    rec->snap_cap = INIT_CAP;
    rec->events = (StepEvent*)malloc((size_t)rec->event_cap * sizeof(StepEvent));
    rec->snaps = (int**)malloc((size_t)rec->snap_cap * sizeof(int*));

    if (rec->events == 0 || rec->snaps == 0) {
        free(rec->events);
        free(rec->snaps);
        free(rec);
        return 0;
    }

    return rec;
}

void recFree(StepRecord* rec)
{
    int i;

    if (rec == 0) {
        return;
    }

    for (i = 0; i < rec->snap_cnt; i++) {
        free(rec->snaps[i]);
    }

    free(rec->snaps);
    free(rec->events);
    free(rec);
}

int recSnapshot(StepRecord* rec, const int* arr)
{
    int* copy;

    if (rec == 0 || arr == 0 || rec->n <= 0 || rec->truncated) {
        return (rec != 0 && rec->snap_cnt > 0) ? rec->snap_cnt - 1 : -1;
    }

    if (!growSnaps(rec)) {
        rec->truncated = 1;
        return rec->snap_cnt > 0 ? rec->snap_cnt - 1 : -1;
    }

    copy = (int*)malloc((size_t)rec->n * sizeof(int));
    if (copy == 0) {
        rec->truncated = 1;
        return rec->snap_cnt > 0 ? rec->snap_cnt - 1 : -1;
    }

    memcpy(copy, arr, (size_t)rec->n * sizeof(int));
    rec->snaps[rec->snap_cnt] = copy;
    rec->snap_cnt++;
    return rec->snap_cnt - 1;
}

void recEvent(StepRecord* rec, EventKind kind, int i, int j,
              int value, int pivot, const wchar_t* note)
{
    StepEvent* e;
    int k;

    if (rec == 0 || rec->truncated) {
        return;
    }

    if (rec->event_cnt >= REC_MAX_EVENTS) {
        rec->truncated = 1;
        return;
    }

    if (!growEvents(rec)) {
        rec->truncated = 1;
        return;
    }

    e = &rec->events[rec->event_cnt];
    e->kind = kind;
    e->i = i;
    e->j = j;
    e->value = value;
    e->pivot = pivot;
    e->snap = rec->snap_cnt > 0 ? rec->snap_cnt - 1 : -1;

    if (note != 0) {
        for (k = 0; k < 119 && note[k] != 0; k++) {
            e->note[k] = note[k];
        }
        e->note[k] = 0;
    } else {
        e->note[0] = 0;
    }

    rec->event_cnt++;
}

const int* recSnapshotAt(const StepRecord* rec, int eventIndex)
{
    int idx;

    if (rec == 0 || eventIndex < 0 || eventIndex >= rec->event_cnt) {
        return 0;
    }

    idx = rec->events[eventIndex].snap;
    if (idx < 0 || idx >= rec->snap_cnt) {
        return 0;
    }

    return rec->snaps[idx];
}

int recIsTruncated(const StepRecord* rec)
{
    return (rec != 0 && rec->truncated) ? 1 : 0;
}
