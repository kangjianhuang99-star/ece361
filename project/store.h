#ifndef VENDING_STORE_H
#define VENDING_STORE_H

/* Store each reading and machine status by relative humidity. */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "fsm.h"
#include "sensor.h"

typedef struct {
    reading_t reading;
    state_t state;
    uint32_t status;
} record_t;

typedef struct store store_t;
typedef void (*store_visit_fn)(const record_t *record, void *context);

/* Compare records with humidity in [0, 100]. Return -1, 0, or 1 by key order. */
int record_compare(const record_t *a, const record_t *b);

/* Create an empty store or return NULL on allocation failure. */
store_t *store_create(void);

/* Copy a record into the store. Return false for invalid input or allocation failure. */
bool store_insert(store_t *store, const record_t *record);

/* Visit each record in the given humidity bucket and return the number found.
   A NULL callback only counts matches. Records are borrowed during each call.
   Do not modify the store from the callback. */
size_t store_find(const store_t *store, int key, store_visit_fn visit, void *context);

/* Visit all records in key order with a non-null callback.
   Records are borrowed during each call. Do not modify the store from the callback. */
void store_walk(const store_t *store, store_visit_fn visit, void *context);

/* Return the total record count, including records with duplicate keys. */
size_t store_count(const store_t *store);

/* Return the number of tree nodes on the longest root-to-leaf path.
   An empty tree or NULL has height zero. Duplicate records share a node. */
size_t store_height(const store_t *store);

/* Release the store and all its records. Accepts NULL. */
void store_destroy(store_t *store);

#endif
