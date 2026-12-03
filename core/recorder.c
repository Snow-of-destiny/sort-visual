#include "recorder.h"
#include <stdio.h>
#include <stdlib.h>

StepRecord* createRecord(int len)
{
    StepRecord* rec = (StepRecord*)malloc(sizeof(StepRecord));
    rec->steps = NULL;
    rec->step_cnt = 0;
    rec->arr_len = len;
    return rec;
}

void saveStep(StepRecord* rec, int* arr)
{
    rec->steps = (int**)realloc(rec->steps, (rec->step_cnt + 1) * sizeof(int*));
    int* copy = (int*)malloc(rec->arr_len * sizeof(int*));
    for (int i = 0; i < rec->arr_len; i++)
    {
        copy[i] = arr[i];
    }
    rec->steps[rec->step_cnt++] = copy;
}
void printAllSteps(StepRecord* rec)
{
    for (int k = 1; k < rec->step_cnt; k++)
    {
        printf("¡¾µÚ%d´Î½»»»¡¿:",k);
		for (int i = 0; i < rec->arr_len; i++)
        {
            printf("%d ", rec->steps[k][i]);
        }
        printf("\n");
    }
}

void freeRecord(StepRecord* rec)
{
    for (int k = 0; k < rec->step_cnt; k++)
    {
        free(rec->steps[k]);
    }
    free(rec->steps);
    free(rec);
}
