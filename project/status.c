#include "status.h"
#include "bits.h"

uint32_t status_pack(status_t status)
{
    uint32_t word = 0;
    word = set_field(word, STATUS_STATE_POS, STATUS_STATE_WIDTH, status.state);
    word = set_field(word, STATUS_MOTOR_POS, STATUS_FLAG_WIDTH, status.motor);
    word = set_field(word, STATUS_COIN_RETURN_POS, STATUS_FLAG_WIDTH, status.coin_return);
    word = set_field(word, STATUS_OUT_OF_SERVICE_POS, STATUS_FLAG_WIDTH,
                     status.out_of_service);
    word = set_field(word, STATUS_CREDIT_POS, STATUS_FLAG_WIDTH, status.credit_nonzero);
    return word;
}

status_t status_unpack(uint32_t word)
{
    status_t status;
    status.state = (state_t)get_field(word, STATUS_STATE_POS, STATUS_STATE_WIDTH);
    status.motor = get_field(word, STATUS_MOTOR_POS, STATUS_FLAG_WIDTH) != 0;
    status.coin_return = get_field(word, STATUS_COIN_RETURN_POS, STATUS_FLAG_WIDTH) != 0;
    status.out_of_service =
        get_field(word, STATUS_OUT_OF_SERVICE_POS, STATUS_FLAG_WIDTH) != 0;
    status.credit_nonzero = get_field(word, STATUS_CREDIT_POS, STATUS_FLAG_WIDTH) != 0;
    return status;
}
