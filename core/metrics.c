#include "metrics.h"

void resetMetric(Metric* m)
{
    if (!m) return;
    m->cmp_count = 0;
    m->swap_count = 0;
    m->move_count=0;
}
