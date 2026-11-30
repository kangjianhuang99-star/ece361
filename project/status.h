#ifndef VENDING_STATUS_H
#define VENDING_STATUS_H

#include <stdbool.h>
#include <stdint.h>

#include "fsm.h"

typedef struct {
    state_t state;
    bool motor;
    bool coin_return;
    bool out_of_service;
    bool credit_nonzero;
} status_t;

enum {
    STATUS_STATE_POS = 0,
    STATUS_STATE_WIDTH = 3,
    STATUS_MOTOR_POS = 3,
    STATUS_COIN_RETURN_POS = 4,
    STATUS_OUT_OF_SERVICE_POS = 5,
    STATUS_CREDIT_POS = 6,
    STATUS_FLAG_WIDTH = 1
};

/* Pack a status with state IDLE through JAM. All unused bits become zero. */
uint32_t status_pack(status_t status);

/* Decode the fields of a status word, ignoring unused bits.
   State encodings 5 through 7 are preserved and are not valid machine states. */
status_t status_unpack(uint32_t word);

#endif
