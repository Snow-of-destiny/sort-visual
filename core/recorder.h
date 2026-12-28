#ifndef RECORDER_H
#define RECORDER_H

#include <wchar.h>

/* 交互演示允许的最大元素个数（与界面 5–200 的上限留出余量） */
#define REC_MAX_ITEMS 256
/* 单次排序最多录制的事件数：超出后停止录制，避免内存无上限增长 */
#define REC_MAX_EVENTS 200000
/* 事件停止后仍保留最后一份快照，因此快照数上限最多比事件数多 1 */
#define REC_MAX_SNAPSHOTS (REC_MAX_EVENTS + 1)

/* 一次可观察的排序动作 */
typedef enum {
    EV_INIT = 0,     /* 载入初始数组 */
    EV_COMPARE,      /* 比较两个下标 */
    EV_SWAP,         /* 交换两个下标 */
    EV_OVERWRITE,    /* 向主数组写入一个位置（插入移位、归并回写） */
    EV_PIVOT,        /* 标记快速排序的基准值 */
    EV_MARK_SORTED,  /* 标记一个下标或一段区间已有序 */
    EV_DONE          /* 排序完成 */
} EventKind;

/* 步骤事件：界面、日志与测试共同消费的数据 */
typedef struct {
    EventKind kind;
    int i;              /* 主下标，未使用为 -1 */
    int j;              /* 次下标 / 区间终点，未使用为 -1 */
    int value;          /* 写入值、比较值等辅助数值 */
    int pivot;          /* 基准值下标，-1 表示无 */
    int snap;           /* 当前步骤对应的快照下标，-1 表示无快照 */
    wchar_t note[120];  /* 当前步骤的中文说明 */
} StepEvent;

/* 一次排序的完整事件记录 */
typedef struct {
    StepEvent* events;
    int event_cnt;
    int event_cap;

    int** snaps;        /* 每一步的数组快照（仅在数组真正改变时新增） */
    int snap_cnt;
    int snap_cap;

    int n;              /* 数组长度 */
    int truncated;      /* 是否因超过 REC_MAX_EVENTS 而截断 */
    int failed;         /* 是否因内存分配失败而中止（UI 不得显示为完成） */
} StepRecord;

StepRecord* recCreate(int n);
void recFree(StepRecord* rec);

/* 保存一份当前数组快照，返回快照下标；rec 为 NULL 时直接返回 -1（大数组基准测试） */
int recSnapshot(StepRecord* rec, const int* arr);

/* 追加一个事件，自动关联到最近一次快照；rec 为 NULL 时直接返回 */
void recEvent(StepRecord* rec, EventKind kind, int i, int j,
              int value, int pivot, const wchar_t* note);

/* 取某个事件对应的数组快照，越界或不存在时返回 NULL */
const int* recSnapshotAt(const StepRecord* rec, int eventIndex);

int recIsTruncated(const StepRecord* rec);

#endif
