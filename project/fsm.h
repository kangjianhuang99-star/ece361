#ifndef VENDING_FSM_H
#define VENDING_FSM_H

/* Choose the vending machine state and actions from input events. */

#include <stdbool.h>
#include <stdint.h>
#include "sensor.h"

typedef enum {
    IDLE,
    ACCEPTING,
    DISPENSING,
    CHANGE,
    JAM
} state_t;

typedef enum {
    E_NONE,
    E_CREDIT,
    E_READY,
    E_DROP_EXACT,
    E_DROP_CHANGE,
    E_TIMEOUT,
    E_CHANGE_DONE,
    E_RESET,
    E_WARM,
    EVENT_COUNT
} event_t;

typedef enum {
    A_NONE,
    A_ADD_CREDIT,
    A_START_MOTOR,
    A_COMPLETE_SALE,
    A_RETURN_CHANGE,
    A_CLEAR_CREDIT,
    A_JAM,
    A_REFUND
} action_t;

typedef struct {
    state_t state;
    unsigned credit_cents;
    bool temperature_lock;
    bool coin_rejected;
    uint32_t previous_switches;
    time_t state_since;
} machine_t;

/* Initialize a non-null machine in IDLE with zero credit and switches off. */
void fsm_init(machine_t *machine);

/* Look up a state/event transition and optionally return its action.
   Invalid indices return JAM and A_NONE. */
state_t fsm_step(state_t state, event_t event, action_t *action);

/* Process one reading and switch word, in increasing timestamp order.
   Both pointers must be non-null. Return the event used in the transition table. */
event_t fsm_tick(machine_t *machine, const reading_t *reading, uint32_t switches);

/* Return the three output LED bits for a non-null machine. */
uint32_t fsm_leds(const machine_t *machine);

/* Return a display name for a state, or INVALID for an invalid state. */
const char *fsm_state_name(state_t state);

#endif
