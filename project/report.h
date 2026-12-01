#ifndef VENDING_REPORT_H
#define VENDING_REPORT_H

/* Report elapsed ticks and percentage of time in each machine state. */

#include <stdio.h>
#include "store.h"

typedef struct {
    double ticks[JAM + 1];
    double percent[JAM + 1];
    double total_ticks;
} report_t;

/* Build time totals from the store, using timestamps in chronological order.
   Equal timestamps must agree on state. Empty histories have all-zero totals.
   Return 0, or -1 on invalid data or allocation failure, preserving output. */
int report_build(const store_t *store, report_t *report);

/* Print all five states and the total. Return 0, or -1 on invalid arguments
   or an output error. Both pointers must refer to valid objects. */
int report_print(FILE *output, const report_t *report);

#endif
