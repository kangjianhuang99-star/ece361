#include "store.h"

#include <stdlib.h>

struct record_link {
    record_t record;
    struct record_link *next;
};

struct node {
    struct record_link *first;
    struct record_link *last;
    struct node *leftChild;
    struct node *rightChild;
};

struct store {
    struct node *root;
    size_t count;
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

    struct node *current = store->root;
    struct node *parent = NULL;
    int comparison = 0;
    while (current != NULL) {
        comparison = record_compare(record, &current->first->record);
        if (comparison == 0)
            break;
        parent = current;
        if (comparison < 0)
            current = current->leftChild;
        else
            current = current->rightChild;
    }

    struct record_link *entry = malloc(sizeof *entry);
    if (entry == NULL)
        return false;
    *entry = (struct record_link){*record, NULL};

    if (current != NULL) {
        current->last->next = entry;
        current->last = entry;
    } else {
        struct node *node = malloc(sizeof *node);
        if (node == NULL) {
            free(entry);
            return false;
        }
        *node = (struct node){entry, entry, NULL, NULL};
        if (parent == NULL)
            store->root = node;
        else if (comparison < 0)
            parent->leftChild = node;
        else
            parent->rightChild = node;
    }
    store->count++;
    return true;
}

size_t store_find(const store_t *store, int key, store_visit_fn visit, void *context)
{
    if (store == NULL)
        return 0;
    const struct node *current = store->root;
    while (current != NULL) {
        int node_key = humidity_key(&current->first->record);
        if (key == node_key) {
            size_t count = 0;
            for (const struct record_link *entry = current->first;
                 entry != NULL; entry = entry->next) {
                if (visit != NULL)
                    visit(&entry->record, context);
                count++;
            }
            return count;
        }
        if (key < node_key)
            current = current->leftChild;
        else
            current = current->rightChild;
    }
    return 0;
}

static void walk_nodes(const struct node *node, store_visit_fn visit, void *context)
{
    if (node == NULL)
        return;
    walk_nodes(node->leftChild, visit, context);
    for (const struct record_link *entry = node->first; entry != NULL; entry = entry->next)
        visit(&entry->record, context);
    walk_nodes(node->rightChild, visit, context);
}

void store_walk(const store_t *store, store_visit_fn visit, void *context)
{
    if (store != NULL && visit != NULL)
        walk_nodes(store->root, visit, context);
}

size_t store_count(const store_t *store)
{
    return store == NULL ? 0 : store->count;
}

static size_t node_height(const struct node *current)
{
    if (current == NULL)
        return 0;
    size_t left = node_height(current->leftChild);
    size_t right = node_height(current->rightChild);
    if (left > right)
        return 1 + left;
    return 1 + right;
}

size_t store_height(const store_t *store)
{
    return store == NULL ? 0 : node_height(store->root);
}

static void destroy_nodes(struct node *current)
{
    if (current == NULL)
        return;
    destroy_nodes(current->leftChild);
    destroy_nodes(current->rightChild);
    struct record_link *entry = current->first;
    while (entry != NULL) {
        struct record_link *next = entry->next;
        free(entry);
        entry = next;
    }
    free(current);
}

void store_destroy(store_t *store)
{
    if (store != NULL) {
        destroy_nodes(store->root);
        free(store);
    }
}
