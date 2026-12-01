#include <stdio.h>
#include <math.h>
#include "store.h"

typedef struct {
    time_t timestamps[4];
    size_t count;
} observed_t;

static void collect(const record_t *record, void *context)
{
    observed_t *observed = context;
    if (observed->count < 4)
        observed->timestamps[observed->count] = record->reading.t;
    observed->count++;
}

static bool check_growth(store_t *store)
{
    for (int i = 99; i >= 0; i--) {
        record_t record = {{i, 5.0f, (float)i}, IDLE, 0};
        if (!store_insert(store, &record))
            return false;
        size_t expected = (size_t)(100 - i);
        if ((expected == 1 || expected == 2 || expected == 100) &&
            (store_count(store) != expected || store_height(store) != expected))
            return false;
    }

    return store_count(store) == 100 &&
           store_find(store, 0, NULL, NULL) == 1 &&
           store_find(store, 99, NULL, NULL) == 1;
}

static bool empty_tree(void)
{
    store_t *store = store_create();
    if (store == NULL)
        return false;
    observed_t observed = {0};
    store_walk(store, collect, &observed);
    bool ok = store_count(store) == 0 && store_height(store) == 0 &&
              store_find(store, 45, NULL, NULL) == 0 && observed.count == 0;
    store_destroy(store);
    store_destroy(NULL);
    return ok;
}

typedef struct {
    size_t count;
    bool correct;
} duplicate_audit_t;

static void audit_duplicate(const record_t *record, void *context)
{
    duplicate_audit_t *audit = context;
    size_t i = audit->count;
    float humidity = i % 2 == 0 ? 45.2f : 45.7f;
    audit->correct = audit->correct &&
        record->reading.t == (time_t)(i / 2) &&
        record->reading.temp_c == (float)i && record->reading.rh_pct == humidity &&
        record->state == (state_t)(i % 5) && record->status == (uint32_t)i;
    audit->count++;
}

static bool duplicate_bucket(void)
{
    store_t *store = store_create();
    if (store == NULL)
        return false;
    for (int i = 0; i < 100; i++) {
        float humidity = i % 2 == 0 ? 45.2f : 45.7f;
        record_t record = {{i / 2, (float)i, humidity}, (state_t)(i % 5), (uint32_t)i};
        if (!store_insert(store, &record)) {
            store_destroy(store);
            return false;
        }
    }
    duplicate_audit_t audit = {0, true};
    size_t found = store_find(store, 45, audit_duplicate, &audit);
    bool ok = found == 100 && audit.count == 100 && audit.correct &&
              store_count(store) == 100 && store_height(store) == 1;
    store_destroy(store);
    return ok;
}

typedef struct {
    int previous_key;
    size_t count;
    bool sorted;
} order_audit_t;

static void audit_order(const record_t *record, void *context)
{
    order_audit_t *audit = context;
    int key = (int)record->reading.rh_pct;
    audit->sorted = audit->sorted && key >= audit->previous_key;
    audit->previous_key = key;
    audit->count++;
}

static bool balanced_height(void)
{
    store_t *store = store_create();
    if (store == NULL)
        return false;
    const int keys[] = {50, 25, 75, 10, 40, 60, 90};
    bool ok = true;
    for (size_t i = 0; i < sizeof keys / sizeof keys[0]; i++) {
        record_t record = {{(time_t)i, 5.0f, (float)keys[i]}, IDLE, 0};
        if (!store_insert(store, &record)) {
            ok = false;
            break;
        }
    }
    order_audit_t audit = {-1, 0, true};
    store_walk(store, audit_order, &audit);
    ok = ok && store_count(store) == 7 && store_height(store) == 3 &&
         audit.count == 7 && audit.sorted &&
         store_find(store, 10, NULL, NULL) == 1 &&
         store_find(store, 90, NULL, NULL) == 1 &&
         store_find(store, 55, NULL, NULL) == 0;
    store_destroy(store);
    return ok;
}

static bool invalid_humidity(void)
{
    store_t *store = store_create();
    if (store == NULL)
        return false;
    record_t record = {{1, 5.0f, 100.0f}, IDLE, 0};
    bool ok = store_insert(store, &record);
    const float invalid[] = {-0.1f, 100.1f, NAN, INFINITY};
    for (size_t i = 0; i < sizeof invalid / sizeof invalid[0]; i++) {
        record.reading.rh_pct = invalid[i];
        if (store_insert(store, &record))
            ok = false;
    }
    ok = ok && store_count(store) == 1 && store_height(store) == 1 &&
         store_find(store, 100, NULL, NULL) == 1;
    store_destroy(store);
    return ok;
}

int main(void)
{
    store_t *empty = store_create();
    store_t *store = store_create();
    if (empty == NULL || store == NULL) {
        store_destroy(empty);
        store_destroy(store);
        return 1;
    }

    record_t a = {{1, 5.0f, 45.2f}, IDLE, 0};
    record_t b = {{2, 5.0f, 45.7f}, ACCEPTING, 1};
    record_t c = {{3, 5.0f, 46.0f}, IDLE, 0};
    record_t d = {{4, 5.0f, 44.9f}, IDLE, 0};
    bool inserted = store_count(store) == 0 && store_insert(store, &c) &&
                    store_count(store) == 1 && store_insert(store, &a) &&
                    store_insert(store, &b) && store_insert(store, &d);

    observed_t matches = {0};
    size_t found = store_find(store, 45, collect, &matches);
    observed_t walk = {0};
    store_walk(store, collect, &walk);

    bool checks[] = {
        record_compare(&a, &b) == 0,
        record_compare(&d, &a) < 0 && record_compare(&a, &d) > 0,
        record_compare(&b, &c) < 0 && record_compare(&c, &c) == 0,
        inserted && store_count(store) == 4,
        found == 2 && matches.count == 2 &&
            matches.timestamps[0] == 1 && matches.timestamps[1] == 2,
        store_find(store, 43, NULL, NULL) == 0,
        walk.count == 4 && walk.timestamps[0] == 4 &&
            walk.timestamps[1] == 1 && walk.timestamps[2] == 2 &&
            walk.timestamps[3] == 3,
        check_growth(empty),
        empty_tree(),
        duplicate_bucket(),
        balanced_height(),
        invalid_humidity()
    };
    const char *names[] = {"same key", "neighboring keys", "exact boundary",
                           "insert and count", "find duplicates", "missing key",
                           "ordered walk", "count and height at 1, 2, 100",
                           "walk and destroy empty tree", "100 duplicates share one node",
                           "balanced tree height", "invalid humidity preserves tree"};
    int count = (int)(sizeof checks / sizeof checks[0]);
    int passed = 0;
    for (int i = 0; i < count; i++) {
        printf("%s %s\n", checks[i] ? "PASS" : "FAIL", names[i]);
        passed += checks[i];
    }
    printf("%d passed, %d failed\n", passed, count - passed);

    store_destroy(store);
    store_destroy(empty);
    return passed == count ? 0 : 1;
}
