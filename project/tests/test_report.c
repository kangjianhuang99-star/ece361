#include <math.h>
#include <stdio.h>
#include <string.h>
#include "report.h"

static int calculate(const record_t *records, size_t count, report_t *report)
{
    store_t *store = store_create();
    if (store == NULL)
        return -2;
    for (size_t i = 0; i < count; i++) {
        if (!store_insert(store, &records[i])) {
            store_destroy(store);
            return -2;
        }
    }
    int result = report_build(store, report);
    store_destroy(store);
    return result;
}

static bool empty_report(void)
{
    report_t report;
    if (calculate(NULL, 0, &report) != 0 || report.total_ticks != 0)
        return false;
    for (int state = IDLE; state <= JAM; state++) {
        if (report.ticks[state] != 0 || report.percent[state] != 0)
            return false;
    }
    return true;
}

static bool single_reading(void)
{
    record_t record = {{42, 5.0f, 60.0f}, DISPENSING, 0};
    report_t report;
    return calculate(&record, 1, &report) == 0 && report.total_ticks == 0 &&
           report.ticks[DISPENSING] == 0 && report.percent[DISPENSING] == 0;
}

static bool chronological_order(void)
{
    record_t records[] = {
        {{0, 5.0f, 90.0f}, IDLE, 0},
        {{2, 5.0f, 10.0f}, ACCEPTING, 0},
        {{6, 5.0f, 70.0f}, DISPENSING, 0},
        {{9, 5.0f, 20.0f}, DISPENSING, 0}
    };
    report_t report;
    return calculate(records, 4, &report) == 0 && report.total_ticks == 9 &&
           report.ticks[IDLE] == 2 && report.ticks[ACCEPTING] == 4 &&
           report.ticks[DISPENSING] == 3 &&
           fabs(report.percent[ACCEPTING] - 100.0 * 4.0 / 9.0) < 1e-8;
}

static bool final_state_and_missing_states(void)
{
    record_t records[] = {
        {{0, 5.0f, 90.0f}, IDLE, 0},
        {{3, 5.0f, 20.0f}, ACCEPTING, 0},
        {{6, 5.0f, 40.0f}, ACCEPTING, 0},
        {{9, 5.0f, 10.0f}, DISPENSING, 0},
        {{12, 5.0f, 70.0f}, DISPENSING, 0}
    };
    report_t report;
    return calculate(records, 5, &report) == 0 && report.total_ticks == 12 &&
           report.ticks[IDLE] == 3 && report.ticks[ACCEPTING] == 6 &&
           report.ticks[DISPENSING] == 3 && report.percent[DISPENSING] == 25 &&
           report.ticks[CHANGE] == 0 && report.percent[CHANGE] == 0 &&
           report.ticks[JAM] == 0 && report.percent[JAM] == 0;
}

static bool identical_timestamp_states(void)
{
    record_t records[] = {
        {{0, 5.0f, 20.0f}, IDLE, 0},
        {{0, 5.0f, 30.0f}, IDLE, 0},
        {{5, 5.0f, 90.0f}, ACCEPTING, 0},
        {{5, 5.0f, 10.0f}, ACCEPTING, 0},
        {{10, 5.0f, 50.0f}, ACCEPTING, 0}
    };
    report_t report;
    return calculate(records, 5, &report) == 0 && report.total_ticks == 10 &&
           report.ticks[IDLE] == 5 && report.ticks[ACCEPTING] == 5;
}

static bool conflicting_timestamp_states(void)
{
    record_t records[] = {
        {{0, 5.0f, 20.0f}, IDLE, 0},
        {{0, 5.0f, 30.0f}, ACCEPTING, 0}
    };
    report_t report = {.ticks = {321}, .total_ticks = 123};
    return calculate(records, 2, &report) == -1 &&
           report.total_ticks == 123 && report.ticks[IDLE] == 321;
}

static bool invalid_state(void)
{
    record_t record = {{42, 5.0f, 60.0f}, (state_t)99, 0};
    report_t report = {.total_ticks = 123};
    return calculate(&record, 1, &report) == -1 && report.total_ticks == 123;
}

static bool output_format(void)
{
    const char *expected =
        "IDLE ticks=0 percent=0.00%\n"
        "ACCEPTING ticks=0 percent=0.00%\n"
        "DISPENSING ticks=0 percent=0.00%\n"
        "CHANGE ticks=0 percent=0.00%\n"
        "JAM ticks=0 percent=0.00%\n"
        "TOTAL ticks=0\n";
    FILE *file = tmpfile();
    if (file == NULL)
        return false;
    report_t report = {0};
    int result = report_print(file, &report);
    rewind(file);
    char text[512] = {0};
    size_t count = fread(text, 1, sizeof text - 1, file);
    bool ok = result == 0 && count == strlen(expected) &&
              strcmp(text, expected) == 0 && !ferror(file);
    fclose(file);
    return ok;
}

int main(void)
{
    bool (*const tests[])(void) = {
        empty_report, single_reading, chronological_order,
        final_state_and_missing_states, identical_timestamp_states,
        conflicting_timestamp_states, invalid_state, output_format
    };
    const char *names[] = {
        "empty report", "single reading has zero duration",
        "timestamp order independent of humidity",
        "final interval and states never entered", "equal timestamps do not add time",
        "conflicting timestamps preserve output", "invalid state preserves output",
        "all five states printed in order"
    };
    int count = (int)(sizeof tests / sizeof tests[0]);
    int passed = 0;
    for (int i = 0; i < count; i++) {
        bool ok = tests[i]();
        printf("%s %s\n", ok ? "PASS" : "FAIL", names[i]);
        passed += ok;
    }
    printf("%d passed, %d failed\n", passed, count - passed);
    return passed == count ? 0 : 1;
}
