#include "aux.h"

#include <stdint.h>
#include <stdlib.h>

enum { AUX_START = 8 };

struct aux {
    aux_event_t *data;
    size_t count;
    size_t capacity;
};

aux_t *aux_create(void)
{
    aux_t *s = malloc(sizeof *s);
    if (s == NULL)
        return NULL;

    s->data = malloc(AUX_START * sizeof *s->data);
    if (s->data == NULL) {
        free(s);
        return NULL;
    }

    s->count = 0;
    s->capacity = AUX_START;
    return s;
}

void aux_destroy(aux_t *s)
{
    if (s != NULL) {
        free(s->data);
        free(s);
    }
}

int aux_push(aux_t *s, aux_event_t event)
{
    if (s == NULL)
        return -1;

    if (s->count == s->capacity) {
        if (s->capacity > SIZE_MAX / sizeof *s->data / 2)
            return -1;

        size_t new_capacity = s->capacity * 2;
        aux_event_t *new_data = realloc(s->data, new_capacity * sizeof *s->data);
        if (new_data == NULL)
            return -1;

        s->data = new_data;
        s->capacity = new_capacity;
    }

    s->data[s->count] = event;
    s->count++;
    return 0;
}

int aux_pop(aux_t *s, aux_event_t *event)
{
    if (aux_peek(s, event) == -1)
        return -1;
    s->count--;
    return 0;
}

int aux_peek(const aux_t *s, aux_event_t *event)
{
    return aux_peek_at(s, 0, event);
}

int aux_peek_at(const aux_t *s, size_t depth, aux_event_t *event)
{
    if (s == NULL || depth >= s->count)
        return -1;
    if (event != NULL)
        *event = s->data[s->count - 1 - depth];
    return 0;
}

size_t aux_count(const aux_t *s)
{
    return s == NULL ? 0 : s->count;
}

size_t aux_capacity(const aux_t *s)
{
    return s == NULL ? 0 : s->capacity;
}

bool aux_is_empty(const aux_t *s)
{
    return aux_count(s) == 0;
}

const char *aux_event_name(aux_kind_t kind)
{
    static const char *const names[] = {"QUARTER", "DOLLAR", "SALE", "JAM"};
    return (unsigned)kind <= AUX_JAM ? names[kind] : "INVALID";
}
