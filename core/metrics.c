#include "metrics.h"

void resetMetric(Metric* m)
{
    m->cmp_count = 0;
    m->swap_count = 0;
}
