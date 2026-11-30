#include "store.h"

#include <stdlib.h>
#include <string.h>

struct store {
    record_t *records;
    size_t count;
    size_t capacity;
};

static int humidity_key(const record_t *record)
{
    return (int)record->reading.rh_pct;
}

int record_compare(const record_t *a, const record_t *b)
{
    int key_a = humidity_key(a);
    int key_b = humidity_key(b);
    return (key_a > key_b) - (key_a < key_b);
}

store_t *store_create(void)
{
    store_t *store = malloc(sizeof *store);
    if (store != NULL)
        *store = (store_t){0};
    return store;
}

bool store_insert(store_t *store, const record_t *record)
{
    if (store == NULL || record == NULL)
        return false;

    float humidity = record->reading.rh_pct;
    if (!(humidity >= 0.0f && humidity <= 100.0f))
        return false;

    if (store->count == store->capacity) {
        size_t limit = SIZE_MAX / sizeof *store->records;
        if (store->capacity > limit / 2)
            return false;
        size_t capacity = store->capacity ? 2 * store->capacity : 8;
        record_t *records = realloc(store->records, capacity * sizeof *records);
        if (records == NULL)
            return false;
        store->records = records;
        store->capacity = capacity;
    }

    size_t pos = store->count;
    while (pos > 0 && record_compare(&store->records[pos - 1], record) > 0)
        pos--;

    if (pos < store->count) {
        memmove(&store->records[pos + 1], &store->records[pos],
                (store->count - pos) * sizeof *store->records);
    }
    store->records[pos] = *record;
    store->count++;
    return true;
}

size_t store_find(const store_t *store, int key, store_visit_fn visit, void *context)
{
    size_t first = 0;
    size_t end = store->count;
    while (first < end) {
        size_t mid = first + (end - first) / 2;
        if (humidity_key(&store->records[mid]) < key)
            first = mid + 1;
        else
            end = mid;
    }

    size_t i = first;
    while (i < store->count && humidity_key(&store->records[i]) == key) {
        if (visit != NULL)
            visit(&store->records[i], context);
        i++;
    }
    return i - first;
}

void store_walk(const store_t *store, store_visit_fn visit, void *context)
{
    for (size_t i = 0; i < store->count; i++)
        visit(&store->records[i], context);
}

size_t store_count(const store_t *store)
{
    return store->count;
}

void store_destroy(store_t *store)
{
    if (store != NULL) {
        free(store->records);
        free(store);
    }
}
