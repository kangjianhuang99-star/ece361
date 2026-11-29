#include "ht.h"
#include <stdlib.h>

struct node {
    int key;
    size_t count;
    struct node *next;
};

struct ht {
    size_t nbuckets;
    size_t size;
    struct node **buckets;
};

ht_t *ht_create(size_t nbuckets)
{
    if (nbuckets == 0)
        return NULL;

    ht_t *t = malloc(sizeof *t);
    if (t == NULL)
        return NULL;

    t->buckets = calloc(nbuckets, sizeof *t->buckets);
    if (t->buckets == NULL) {
        free(t);
        return NULL;
    }

    t->nbuckets = nbuckets;
    t->size = 0;
    return t;
}

void ht_destroy(ht_t *t)
{
    if (t == NULL)
        return;

    for (size_t i = 0; i < t->nbuckets; i++) {
        struct node *p = t->buckets[i];
        while (p != NULL) {
            struct node *next = p->next;
            free(p);
            p = next;
        }
    }
    free(t->buckets);
    free(t);
}

int ht_add(ht_t *t, int key)
{
    if (t == NULL)
        return -1;

    size_t index = (size_t)key % t->nbuckets;
    for (struct node *p = t->buckets[index]; p != NULL; p = p->next) {
        if (p->key == key) {
            p->count++;
            return 0;
        }
    }

    struct node *p = malloc(sizeof *p);
    if (p == NULL)
        return -1;

    p->key = key;
    p->count = 1;
    p->next = t->buckets[index];
    t->buckets[index] = p;
    t->size++;
    return 0;
}

size_t ht_count(const ht_t *t, int key)
{
    if (t == NULL)
        return 0;

    size_t index = (size_t)key % t->nbuckets;
    for (const struct node *p = t->buckets[index]; p != NULL; p = p->next) {
        if (p->key == key)
            return p->count;
    }
    return 0;
}

size_t ht_size(const ht_t *t)
{
    return t == NULL ? 0 : t->size;
}

size_t ht_longest_chain(const ht_t *t)
{
    if (t == NULL)
        return 0;

    size_t longest = 0;
    for (size_t i = 0; i < t->nbuckets; i++) {
        size_t length = 0;
        for (const struct node *p = t->buckets[i]; p != NULL; p = p->next)
            length++;
        if (length > longest)
            longest = length;
    }
    return longest;
}
