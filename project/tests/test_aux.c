#include <stdio.h>
#include "aux.h"

static bool push_events(aux_t *stack, size_t total)
{
    for (size_t i = aux_count(stack); i < total; i++) {
        aux_event_t event = {(int)i, (aux_kind_t)(i % 4)};
        if (aux_push(stack, event) != 0)
            return false;
    }
    return true;
}

static bool empty_stack(void)
{
    aux_t *stack = aux_create();
    if (stack == NULL)
        return false;
    bool ok = aux_count(stack) == 0 && aux_is_empty(stack) &&
              aux_capacity(stack) == 8;
    aux_destroy(stack);
    return ok;
}

static bool empty_outputs(void)
{
    aux_t *stack = aux_create();
    if (stack == NULL)
        return false;
    aux_event_t event = {99, AUX_SALE};
    bool ok = aux_pop(stack, &event) == -1 && event.tick == 99 &&
              event.kind == AUX_SALE && aux_peek(stack, &event) == -1 &&
              event.tick == 99 && event.kind == AUX_SALE;
    aux_destroy(stack);
    return ok;
}

static bool lifo(void)
{
    aux_t *stack = aux_create();
    if (stack == NULL)
        return false;
    aux_event_t event;
    bool ok = aux_push(stack, (aux_event_t){1, AUX_QUARTER}) == 0 &&
              aux_push(stack, (aux_event_t){2, AUX_DOLLAR}) == 0 &&
              aux_peek(stack, &event) == 0 && event.tick == 2 &&
              event.kind == AUX_DOLLAR && aux_count(stack) == 2 &&
              aux_pop(stack, &event) == 0 && event.tick == 2 &&
              aux_pop(stack, &event) == 0 && event.tick == 1 &&
              event.kind == AUX_QUARTER && aux_is_empty(stack);
    aux_destroy(stack);
    return ok;
}

static bool capacity_doubles(void)
{
    aux_t *stack = aux_create();
    if (stack == NULL)
        return false;
    bool ok = push_events(stack, 8) && aux_capacity(stack) == 8 &&
              push_events(stack, 9) && aux_capacity(stack) == 16 &&
              push_events(stack, 17) && aux_capacity(stack) == 32 &&
              aux_count(stack) == 17;
    aux_destroy(stack);
    return ok;
}

static bool lifo_after_growth(void)
{
    aux_t *stack = aux_create();
    if (stack == NULL)
        return false;
    bool ok = push_events(stack, 33);
    for (int i = 32; ok && i >= 0; i--) {
        aux_event_t event;
        ok = aux_pop(stack, &event) == 0 && event.tick == i &&
             event.kind == (aux_kind_t)(i % 4);
    }
    ok = ok && aux_is_empty(stack);
    aux_destroy(stack);
    return ok;
}

static bool nondestructive_history(void)
{
    aux_t *stack = aux_create();
    if (stack == NULL)
        return false;
    bool ok = push_events(stack, 12);
    for (size_t depth = 0; ok && depth < 5; depth++) {
        aux_event_t event;
        ok = aux_peek_at(stack, depth, &event) == 0 &&
             event.tick == 11 - (int)depth;
    }
    aux_event_t event = {99, AUX_SALE};
    ok = ok && aux_count(stack) == 12 &&
         aux_peek_at(stack, 12, &event) == -1 &&
         event.tick == 99 && event.kind == AUX_SALE;
    aux_destroy(stack);
    return ok;
}

static bool destroy_nonempty(void)
{
    aux_t *stack = aux_create();
    if (stack == NULL)
        return false;
    bool ok = push_events(stack, 20);
    aux_destroy(stack);
    aux_destroy(NULL);
    return ok;
}

int main(void)
{
    bool (*const tests[])(void) = {
        empty_stack, empty_outputs, lifo, capacity_doubles,
        lifo_after_growth, nondestructive_history, destroy_nonempty
    };
    const char *names[] = {
        "empty stack and initial capacity", "empty pop and peek preserve output",
        "last in first out", "capacity doubles at 9 and 17",
        "LIFO after growth", "history peek keeps all events", "destroy nonempty stack"
    };
    int count = (int)(sizeof tests / sizeof tests[0]);
    int passed = 0;
    for (int i = 0; i < count; i++) {
        bool ok = tests[i]();
        printf("%s %s\n", ok ? "PASS" : "FAIL", names[i]);
        passed += ok;
    }
    printf("%d passed, %d failed\n", passed, count - passed);
    return passed == count ? 0 : 1;
}
