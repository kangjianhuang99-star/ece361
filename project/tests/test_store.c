#include <stdio.h>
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
    }

    return store_count(store) == 100 &&
           store_find(store, 0, NULL, NULL) == 1 &&
           store_find(store, 99, NULL, NULL) == 1;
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
        check_growth(empty)
    };
    const char *names[] = {"same key", "neighboring keys", "exact boundary",
                           "insert and count", "find duplicates", "missing key",
                           "ordered walk", "grow to 100 records"};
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
