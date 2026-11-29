#include "../ht.h"
#include <stdio.h>
#include <stdlib.h>

static int report(const char *name, int passed)
{
    printf("%s  %s\n", passed ? "PASS" : "FAIL", name);
    return passed ? 0 : 1;
}

static int zero_buckets(void)
{
    ht_t *t = ht_create(0);
    int passed = t == NULL;
    ht_destroy(t);
    return passed;
}

static int empty_table(void)
{
    ht_t *t = ht_create(10);
    int passed = t != NULL && ht_size(t) == 0 && ht_count(t, 5) == 0
                 && ht_longest_chain(t) == 0;
    ht_destroy(t);
    return passed;
}

static int repeated_key(void)
{
    ht_t *t = ht_create(10);
    int passed = t != NULL && ht_add(t, 5) == 0 && ht_add(t, 5) == 0
                 && ht_add(t, 5) == 0 && ht_count(t, 5) == 3
                 && ht_size(t) == 1 && ht_longest_chain(t) == 1;
    ht_destroy(t);
    return passed;
}

static int collision(void)
{
    ht_t *t = ht_create(10);
    int passed = t != NULL && ht_add(t, 5) == 0 && ht_add(t, 15) == 0
                 && ht_add(t, 5) == 0 && ht_count(t, 5) == 2
                 && ht_count(t, 15) == 1 && ht_count(t, 25) == 0
                 && ht_size(t) == 2 && ht_longest_chain(t) == 2;
    ht_destroy(t);
    return passed;
}

static int table_row(size_t buckets, int step, size_t expected_longest)
{
    ht_t *t = ht_create(buckets);
    if (t == NULL)
        return 0;

    int passed = 1;
    for (int i = 1; i <= 1000; i++) {
        if (ht_add(t, i * step) != 0)
            passed = 0;
    }
    for (int i = 1; i <= 1000; i++) {
        if (ht_count(t, i * step) != 1)
            passed = 0;
    }
    passed = passed && ht_size(t) == 1000
             && ht_longest_chain(t) == expected_longest;
    ht_destroy(t);
    return passed;
}

static int null_table(void)
{
    ht_destroy(NULL);
    return ht_add(NULL, 0) == -1 && ht_count(NULL, 0) == 0
           && ht_size(NULL) == 0 && ht_longest_chain(NULL) == 0;
}

int main(void)
{
    int failures = 0;
    failures += report("zero buckets", zero_buckets());
    failures += report("empty table", empty_table());
    failures += report("same key added three times", repeated_key());
    failures += report("colliding keys 5 and 15, missing key 25", collision());
    failures += report("Table 2 row 1: longest chain 100", table_row(10, 1, 100));
    failures += report("Table 2 row 2: longest chain 1", table_row(1000, 1, 1));
    failures += report("Table 2 row 3: longest chain 10", table_row(1000, 10, 10));
    failures += report("Table 2 row 4: longest chain 1", table_row(1009, 10, 1));
    failures += report("NULL table arguments", null_table());
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
