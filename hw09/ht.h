#ifndef HT_H
#define HT_H

#include <stddef.h>

typedef struct ht ht_t;

/* Takes a bucket count and returns an empty table, or NULL for zero buckets
   or allocation failure. The caller owns the returned table. */
ht_t *ht_create(size_t nbuckets);

/* Takes a table returned by ht_create or NULL. Frees all of its storage
   and returns nothing. Passing NULL does nothing. */
void ht_destroy(ht_t *t);

/* Takes a live table or NULL and a nonnegative key. Adds one occurrence.
   Returns 0 on success or -1 for NULL or allocation failure, with no change. */
int ht_add(ht_t *t, int key);

/* Takes a live table or NULL and a nonnegative key. Returns the number
   of times the key was added, or zero for a missing key or NULL table. */
size_t ht_count(const ht_t *t, int key);

/* Takes a live table or NULL and returns its number of distinct keys,
   or zero for NULL. */
size_t ht_size(const ht_t *t);

/* Takes a live table or NULL and returns the largest number of nodes
   in any bucket, or zero for an empty table or NULL. */
size_t ht_longest_chain(const ht_t *t);

#endif
