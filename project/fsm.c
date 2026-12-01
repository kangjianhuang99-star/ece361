#include "fsm.h"
#include <stddef.h>

typedef struct {
    state_t next;
    action_t action;
} transition_t;

enum {
    PRICE_CENTS = 150,
    DROP_SECONDS = 5,
    CHANGE_SECONDS = 1,
    SW_QUARTER = 1u,
    SW_DOLLAR = 2u,
    SW_DROP = 4u,
    SW_RESET = 8u
};

static const transition_t transitions[JAM + 1][EVENT_COUNT] = {
    [IDLE] = {
        {IDLE, A_NONE}, {ACCEPTING, A_ADD_CREDIT}, {DISPENSING, A_START_MOTOR},
        {IDLE, A_NONE}, {IDLE, A_NONE}, {IDLE, A_NONE},
        {IDLE, A_NONE}, {IDLE, A_NONE}, {IDLE, A_NONE}
    },
    [ACCEPTING] = {
        {ACCEPTING, A_NONE}, {ACCEPTING, A_ADD_CREDIT}, {DISPENSING, A_START_MOTOR},
        {ACCEPTING, A_NONE}, {ACCEPTING, A_NONE}, {ACCEPTING, A_NONE},
        {ACCEPTING, A_NONE}, {ACCEPTING, A_NONE}, {CHANGE, A_REFUND}
    },
    [DISPENSING] = {
        {DISPENSING, A_NONE}, {DISPENSING, A_NONE}, {DISPENSING, A_NONE},
        {IDLE, A_COMPLETE_SALE}, {CHANGE, A_RETURN_CHANGE}, {JAM, A_JAM},
        {DISPENSING, A_NONE}, {DISPENSING, A_NONE}, {JAM, A_JAM}
    },
    [CHANGE] = {
        {CHANGE, A_NONE}, {CHANGE, A_NONE}, {CHANGE, A_NONE},
        {CHANGE, A_NONE}, {CHANGE, A_NONE}, {CHANGE, A_NONE},
        {IDLE, A_CLEAR_CREDIT}, {CHANGE, A_NONE}, {CHANGE, A_NONE}
    },
    [JAM] = {
        {JAM, A_NONE}, {JAM, A_NONE}, {JAM, A_NONE},
        {JAM, A_NONE}, {JAM, A_NONE}, {JAM, A_NONE},
        {JAM, A_NONE}, {CHANGE, A_REFUND}, {JAM, A_NONE}
    }
};

void fsm_init(machine_t *machine)
{
    *machine = (machine_t){.state = IDLE};
}

state_t fsm_step(state_t state, event_t event, action_t *action)
{
    if (action != NULL)
        *action = A_NONE;
    if ((unsigned)state > JAM || (unsigned)event >= EVENT_COUNT)
        return JAM;

    transition_t transition = transitions[state][event];
    if (action != NULL)
        *action = transition.action;
    return transition.next;
}

static event_t next_event(const machine_t *machine, const reading_t *reading,
                          uint32_t switches, uint32_t pressed, unsigned coins)
{
    if (machine->temperature_lock &&
        (machine->state == ACCEPTING || machine->state == DISPENSING))
        return E_WARM;

    if (machine->state == JAM && (pressed & SW_RESET) != 0)
        return E_RESET;

    if (machine->state == DISPENSING) {
        double elapsed = difftime(reading->t, machine->state_since);
        if (elapsed <= DROP_SECONDS && (switches & SW_DROP) != 0)
            return machine->credit_cents == PRICE_CENTS ? E_DROP_EXACT : E_DROP_CHANGE;
        if (elapsed >= DROP_SECONDS)
            return E_TIMEOUT;
    }

    if (machine->state == CHANGE &&
        difftime(reading->t, machine->state_since) >= CHANGE_SECONDS)
        return E_CHANGE_DONE;

    if (!machine->temperature_lock &&
        (machine->state == IDLE || machine->state == ACCEPTING) && coins != 0)
        return machine->credit_cents + coins >= PRICE_CENTS ? E_READY : E_CREDIT;

    return E_NONE;
}

event_t fsm_tick(machine_t *machine, const reading_t *reading, uint32_t switches)
{
    uint32_t pressed = switches & ~machine->previous_switches;
    machine->previous_switches = switches;
    unsigned coins = 0;
    if ((pressed & SW_QUARTER) != 0)
        coins += 25;
    if ((pressed & SW_DOLLAR) != 0)
        coins += 100;

    if (reading->temp_c > 8.0f)
        machine->temperature_lock = true;
    else if (reading->temp_c <= 6.0f)
        machine->temperature_lock = false;

    bool accepting = (machine->state == IDLE || machine->state == ACCEPTING) &&
                     !machine->temperature_lock;
    machine->coin_rejected = coins != 0 && !accepting;

    event_t event = next_event(machine, reading, switches, pressed, coins);
    action_t action;
    state_t next = fsm_step(machine->state, event, &action);

    switch (action) {
    case A_ADD_CREDIT:
    case A_START_MOTOR:
        machine->credit_cents += coins;
        break;
    case A_COMPLETE_SALE:
    case A_RETURN_CHANGE:
        machine->credit_cents -= PRICE_CENTS;
        break;
    case A_CLEAR_CREDIT:
        machine->credit_cents = 0;
        break;
    case A_NONE:
    case A_JAM:
    case A_REFUND:
        break;
    }

    if (next != machine->state)
        machine->state_since = reading->t;
    machine->state = next;
    return event;
}

uint32_t fsm_leds(const machine_t *machine)
{
    uint32_t leds = 0;
    if (machine->state == DISPENSING)
        leds |= 1u;
    if (machine->state == CHANGE || machine->coin_rejected)
        leds |= 2u;
    if (machine->temperature_lock || machine->state == JAM)
        leds |= 4u;
    return leds;
}

const char *fsm_state_name(state_t state)
{
    static const char *const names[] = {"IDLE", "ACCEPTING", "DISPENSING", "CHANGE", "JAM"};
    if ((unsigned)state > JAM)
        return "INVALID";
    return names[state];
}
