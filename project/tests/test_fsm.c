#include <stdio.h>
#include <string.h>
#include "fsm.h"

static event_t tick(machine_t *machine, time_t t, float temp, uint32_t switches)
{
    reading_t reading = {t, temp, 60.0f};
    return fsm_tick(machine, &reading, switches);
}

static void start_sale(machine_t *machine)
{
    fsm_init(machine);
    tick(machine, 0, 5.0f, 2);
    tick(machine, 1, 5.0f, 0);
    tick(machine, 2, 5.0f, 1);
    tick(machine, 3, 5.0f, 0);
    tick(machine, 4, 5.0f, 1);
}

static bool exact_sale(void)
{
    machine_t machine;
    start_sale(&machine);
    if (machine.state != DISPENSING || machine.credit_cents != 150 ||
        fsm_leds(&machine) != 1)
        return false;
    event_t event = tick(&machine, 5, 5.0f, 4);
    return event == E_DROP_EXACT && machine.state == IDLE &&
           machine.credit_cents == 0 && fsm_leds(&machine) == 0;
}

static bool overpaid_sale(void)
{
    machine_t machine;
    fsm_init(&machine);
    tick(&machine, 0, 5.0f, 2);
    tick(&machine, 1, 5.0f, 0);
    tick(&machine, 2, 5.0f, 2);
    tick(&machine, 3, 5.0f, 4);
    if (machine.state != CHANGE || machine.credit_cents != 50 ||
        fsm_leds(&machine) != 2)
        return false;
    tick(&machine, 4, 5.0f, 0);
    return machine.state == IDLE && machine.credit_cents == 0;
}

static bool jam_and_reset(void)
{
    machine_t machine;
    start_sale(&machine);
    tick(&machine, 8, 5.0f, 0);
    if (machine.state != DISPENSING)
        return false;
    tick(&machine, 9, 5.0f, 0);
    if (machine.state != JAM || fsm_leds(&machine) != 4 ||
        machine.credit_cents != 150)
        return false;
    tick(&machine, 10, 5.0f, 8);
    if (machine.state != CHANGE || machine.credit_cents != 150)
        return false;
    tick(&machine, 11, 5.0f, 0);
    return machine.state == IDLE && machine.credit_cents == 0;
}

static bool press_edges(void)
{
    machine_t machine;
    fsm_init(&machine);
    tick(&machine, 0, 5.0f, 1);
    tick(&machine, 1, 5.0f, 1);
    if (machine.credit_cents != 25)
        return false;
    tick(&machine, 2, 5.0f, 0);
    tick(&machine, 3, 5.0f, 1);
    return machine.credit_cents == 50;
}

static bool temperature_boundaries(void)
{
    machine_t machine;
    fsm_init(&machine);
    tick(&machine, 0, 8.0f, 2);
    if (machine.state != ACCEPTING || machine.credit_cents != 100)
        return false;
    tick(&machine, 1, 8.1f, 0);
    if (machine.state != CHANGE || fsm_leds(&machine) != 6)
        return false;
    tick(&machine, 2, 7.0f, 0);
    tick(&machine, 3, 8.0f, 2);
    if (machine.state != IDLE || machine.credit_cents != 0 ||
        !machine.temperature_lock || !machine.coin_rejected)
        return false;
    tick(&machine, 4, 6.1f, 0);
    if (!machine.temperature_lock)
        return false;
    tick(&machine, 5, 6.0f, 2);
    return machine.state == ACCEPTING && machine.credit_cents == 100 &&
           !machine.temperature_lock && fsm_leds(&machine) == 0;
}

static bool warm_during_dispense(void)
{
    machine_t machine;
    start_sale(&machine);
    tick(&machine, 5, 8.1f, 4);
    if (machine.state != JAM || machine.credit_cents != 150 ||
        fsm_leds(&machine) != 4)
        return false;
    tick(&machine, 6, 7.0f, 8);
    if (machine.state != CHANGE || fsm_leds(&machine) != 6)
        return false;
    tick(&machine, 7, 7.0f, 0);
    return machine.state == IDLE && machine.temperature_lock &&
           machine.credit_cents == 0 && fsm_leds(&machine) == 4;
}

static bool coins_when_busy(void)
{
    machine_t machine;
    start_sale(&machine);
    tick(&machine, 5, 5.0f, 2);
    if (machine.state != DISPENSING || machine.credit_cents != 150 ||
        !machine.coin_rejected || fsm_leds(&machine) != 3)
        return false;
    tick(&machine, 6, 5.0f, 0);
    return !machine.coin_rejected && machine.credit_cents == 150;
}

static bool drop_at_deadline(void)
{
    machine_t machine;
    start_sale(&machine);
    tick(&machine, 9, 5.0f, 4);
    return machine.state == IDLE && machine.credit_cents == 0;
}

static bool late_drop(void)
{
    machine_t machine;
    start_sale(&machine);
    tick(&machine, 10, 5.0f, 4);
    return machine.state == JAM && machine.credit_cents == 150;
}

static bool both_coins(void)
{
    machine_t machine;
    fsm_init(&machine);
    tick(&machine, 0, 5.0f, 3);
    if (machine.credit_cents != 125 || machine.state != ACCEPTING)
        return false;
    tick(&machine, 1, 5.0f, 0);
    tick(&machine, 2, 5.0f, 3);
    tick(&machine, 3, 5.0f, 4);
    return machine.state == CHANGE && machine.credit_cents == 100;
}

static bool switches_outside_sale(void)
{
    machine_t machine;
    fsm_init(&machine);
    tick(&machine, 0, 5.0f, 12);
    if (machine.state != IDLE || machine.credit_cents != 0)
        return false;
    start_sale(&machine);
    tick(&machine, 9, 5.0f, 0);
    tick(&machine, 10, 5.0f, 7);
    return machine.state == JAM && machine.credit_cents == 150 &&
           machine.coin_rejected && fsm_leds(&machine) == 6;
}

static bool reject_while_changing(void)
{
    machine_t machine;
    start_sale(&machine);
    tick(&machine, 5, 9.0f, 0);
    tick(&machine, 6, 5.0f, 8);
    tick(&machine, 7, 5.0f, 2);
    return machine.state == IDLE && machine.credit_cents == 0 &&
           machine.coin_rejected && fsm_leds(&machine) == 2;
}

static bool warm_start_and_held_coin(void)
{
    machine_t machine;
    fsm_init(&machine);
    tick(&machine, 0, 23.5f, 2);
    if (!machine.temperature_lock || machine.credit_cents != 0)
        return false;
    tick(&machine, 1, 7.0f, 2);
    tick(&machine, 2, 6.0f, 2);
    if (machine.temperature_lock || machine.credit_cents != 0)
        return false;
    tick(&machine, 3, 6.0f, 0);
    tick(&machine, 4, 6.0f, 2);
    return machine.credit_cents == 100;
}

static bool table_bounds(void)
{
    action_t action;
    if (fsm_step((state_t)-1, E_NONE, &action) != JAM || action != A_NONE ||
        fsm_step(IDLE, (event_t)-1, &action) != JAM || action != A_NONE ||
        fsm_step(IDLE, EVENT_COUNT, NULL) != JAM)
        return false;
    return fsm_step(ACCEPTING, E_READY, &action) == DISPENSING &&
           action == A_START_MOTOR &&
           strcmp(fsm_state_name(JAM), "JAM") == 0;
}

int main(void)
{
    bool (*const tests[])(void) = {
        exact_sale, overpaid_sale, jam_and_reset, press_edges,
        temperature_boundaries, warm_during_dispense, coins_when_busy,
        drop_at_deadline, late_drop, both_coins, switches_outside_sale,
        reject_while_changing, warm_start_and_held_coin, table_bounds
    };
    const char *names[] = {
        "exact price sale", "overpayment and change", "timeout reset and refund",
        "coin press edges", "temperature boundaries and hysteresis",
        "overheat stops dispensing", "coins returned while dispensing",
        "drop at five seconds", "drop after deadline", "simultaneous coins",
        "unexpected drop and reset", "coins returned while changing",
        "warm startup and held coin", "table bounds and action"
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
