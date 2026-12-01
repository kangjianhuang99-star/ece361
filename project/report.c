#include "report.h"

#include <stdlib.h>

typedef struct {
    record_t *records;
    size_t count;
} collection_t;

static void collect_record(const record_t *record, void *context)
{
    collection_t *collection = context;
    collection->records[collection->count++] = *record;
}

static int compare_time(const void *a, const void *b)
{
    const record_t *first = a;
    const record_t *second = b;
    return (first->reading.t > second->reading.t) -
           (first->reading.t < second->reading.t);
}

int report_build(const store_t *store, report_t *report)
{
    if (report == NULL)
        return -1;

    report_t result = {0};
    size_t count = store_count(store);
    if (count == 0) {
        *report = result;
        return 0;
    }
    if (count > SIZE_MAX / sizeof(record_t))
        return -1;
    record_t *records = malloc(count * sizeof *records);
    if (records == NULL)
        return -1;
    collection_t collection = {records, 0};
    store_walk(store, collect_record, &collection);
    qsort(records, count, sizeof *records, compare_time);

    for (size_t i = 0; i < count; i++) {
        state_t state = records[i].state;
        if ((unsigned)state > JAM) {
            free(records);
            return -1;
        }
        if (i + 1 < count) {
            if (records[i].reading.t == records[i + 1].reading.t &&
                state != records[i + 1].state) {
                free(records);
                return -1;
            }
            double ticks = difftime(records[i + 1].reading.t, records[i].reading.t);
            result.ticks[state] += ticks;
            result.total_ticks += ticks;
        }
    }
    free(records);

    if (result.total_ticks > 0.0) {
        for (int state = IDLE; state <= JAM; state++)
            result.percent[state] = 100.0 * result.ticks[state] / result.total_ticks;
    }
    *report = result;
    return 0;
}

int report_print(FILE *output, const report_t *report)
{
    if (output == NULL || report == NULL)
        return -1;
    for (int state = IDLE; state <= JAM; state++) {
        if (fprintf(output, "%s ticks=%.0f percent=%.2f%%\n",
                    fsm_state_name((state_t)state), report->ticks[state],
                    report->percent[state]) < 0)
            return -1;
    }
    if (fprintf(output, "TOTAL ticks=%.0f\n", report->total_ticks) < 0)
        return -1;
    return 0;
}
