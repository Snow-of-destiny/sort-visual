#ifndef METRICS_H
#define METRICS_H

/*
 * 统计口径（与设计文档 4.3 节一致）：
 *   cmp_count  —— 元素比较次数，每求值一次“a[i] 与 a[j] 的大小关系”计 1；
 *   swap_count —— 交换次数，任意两个位置互换计 1；
 *   move_count —— 对主数组的写入次数：一次交换计 2，插入移位、归并回写各计 1。
 *                 辅助数组（归并 tmp）的内部操作不计入，保证界面逐步统计与最终统计一致。
 */
typedef struct {
    int cmp_count;
    int swap_count;
    int move_count;
} Metric;

void resetMetric(Metric* m);

#endif
