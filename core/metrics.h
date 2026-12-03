#ifndef METRICS_H
#define METRICS_H

typedef struct {
    int cmp_count;
    int swap_count;
} Metric;

void resetMetric(Metric* m);

#endif
