#ifndef VENDING_AUX_H
#define VENDING_AUX_H

/* Keep a stack of coin, sale, and jam events for service diagnostics. */

#include <stdbool.h>
#include <stddef.h>

typedef enum {
    AUX_QUARTER,
    AUX_DOLLAR,
    AUX_SALE,
    AUX_JAM
} aux_kind_t;

typedef struct {
    int tick;
    aux_kind_t kind;
} aux_event_t;

typedef struct aux aux_t;

/* Create an empty stack with room for eight events, or return NULL on failure. */
aux_t *aux_create(void);

/* Copy an event onto the stack, doubling capacity as needed.
   Return 0, or -1 for a null stack or allocation failure, preserving old data. */
int aux_push(aux_t *stack, aux_event_t event);

/* Remove the newest event, optionally copying it into event.
   Return 0, or -1 for a null or empty stack, preserving the output on failure. */
int aux_pop(aux_t *stack, aux_event_t *event);

/* Optionally copy the newest event without removing it.
   Return 0, or -1 for a null or empty stack. */
int aux_peek(const aux_t *stack, aux_event_t *event);

/* Optionally copy the event depth positions below the top.
   Depth zero is newest. Return 0, or -1 for a null stack or invalid depth.
   Leave the stack unchanged, and preserve output on failure. */
int aux_peek_at(const aux_t *stack, size_t depth, aux_event_t *event);

/* Return the number of events, or zero for NULL. */
size_t aux_count(const aux_t *stack);

/* Return the allocated event capacity, or zero for NULL. */
size_t aux_capacity(const aux_t *stack);

/* Return whether the stack is null or empty. */
bool aux_is_empty(const aux_t *stack);

/* Destroy the stack and its event storage. Accepts NULL. */
void aux_destroy(aux_t *stack);

/* Return an event kind's display name, or INVALID for an invalid kind. */
const char *aux_event_name(aux_kind_t kind);

#endif
