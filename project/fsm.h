#ifndef VENDING_FSM_H
#define VENDING_FSM_H

/* Choose the vending machine state and actions from input events. */

typedef enum {
    IDLE,
    ACCEPTING,
    DISPENSING,
    CHANGE,
    JAM
} state_t;

#endif
