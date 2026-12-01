#include <stdio.h>
#include <stdint.h>
#include <time.h>
#include <string.h>
#include "sensor.h"
#include "scenario.h"
#include "fsm.h"
#include "store.h"
#include "status.h"
#include "aux.h"
#include "report.h"
#include "iom361_r4.h"

static int write_outputs(uint32_t *base, state_t state, uint32_t leds)
{
    int rc;
    static const uint8_t colors[JAM + 1][3] = {
        [IDLE] = {0, 255, 0},
        [ACCEPTING] = {0, 0, 255},
        [DISPENSING] = {255, 255, 0},
        [CHANGE] = {0, 255, 255},
        [JAM] = {255, 0, 0}
    };
    iom361_writeReg(base, LEDS_REG, leds, &rc);
    if (rc != 0)
        return rc;

    uint32_t rgb = build_rgb_reg(1, colors[state][0], colors[state][1], colors[state][2]);
    iom361_writeReg(base, RGB_LED_REG, rgb, &rc);
    return rc;
}

static int record_events(aux_t *history, int tick, uint32_t pressed,
                         event_t event, bool entered_jam)
{
    if ((pressed & 1u) != 0 && aux_push(history, (aux_event_t){tick, AUX_QUARTER}) != 0)
        return 1;
    if ((pressed & 2u) != 0 && aux_push(history, (aux_event_t){tick, AUX_DOLLAR}) != 0)
        return 1;
    if ((event == E_DROP_EXACT || event == E_DROP_CHANGE) &&
        aux_push(history, (aux_event_t){tick, AUX_SALE}) != 0)
        return 1;
    if (entered_jam && aux_push(history, (aux_event_t){tick, AUX_JAM}) != 0)
        return 1;
    return 0;
}

static int print_history(const aux_t *history)
{
    if (fflush(stdout) == EOF)
        return 1;
    for (size_t depth = 0; depth < 5; depth++) {
        aux_event_t event;
        if (aux_peek_at(history, depth, &event) != 0)
            break;
        if (fprintf(stderr, "history tick=%d event=%s\n",
                    event.tick, aux_event_name(event.kind)) < 0)
            return 1;
    }
    return 0;
}

static int replay(uint32_t *base, const scenario_t *scenario, store_t *store,
                   aux_t *history, bool report_only)
{
    int last_tick = scenario->lines[scenario->count - 1].tick;
    intmax_t start = (intmax_t)scenario->start;
    machine_t machine;
    fsm_init(&machine);

    for (int tick = 0; ; tick++) {
        const scenario_line_t *line = scenario_at(scenario, tick);
        if (line != NULL) {
            _iom361_set_sensor1(line->temp_c, line->rh_pct);
            _iom361_set_switches(line->switches);
        }

        time_t now = (time_t)(start + tick);
        reading_t reading;
        int rc = sensor_read(base, now, &reading);
        if (rc != 0) {
            fprintf(stderr, "Sensor read failed: %d\n", rc);
            return 1;
        }

        uint32_t switches = iom361_readReg(base, SWITCHES_REG, &rc);
        if (rc != 0) {
            fprintf(stderr, "Switch read failed: %d\n", rc);
            return 1;
        }

        uint32_t pressed = switches & ~machine.previous_switches;
        state_t before = machine.state;
        event_t event = fsm_tick(&machine, &reading, switches);
        bool entered_jam = before != JAM && machine.state == JAM;
        if (record_events(history, tick, pressed, event, entered_jam) != 0) {
            fprintf(stderr, "Cannot store event history\n");
            return 1;
        }
        uint32_t leds = fsm_leds(&machine);
        rc = write_outputs(base, machine.state, leds);
        if (rc != 0) {
            fprintf(stderr, "Output write failed: %d\n", rc);
            return 1;
        }

        status_t status = {
            machine.state, (leds & 1u) != 0, (leds & 2u) != 0,
            (leds & 4u) != 0, machine.credit_cents != 0
        };
        record_t record = {reading, machine.state, status_pack(status)};
        if (!store_insert(store, &record)) {
            fprintf(stderr, "Cannot store reading\n");
            return 1;
        }

        if (!report_only) {
            struct tm *utc = gmtime(&reading.t);
            char timestamp[32];
            if (utc == NULL || strftime(timestamp, sizeof timestamp,
                                        "%Y-%m-%d %H:%M:%S", utc) == 0) {
                fprintf(stderr, "Time formatting failed\n");
                return 1;
            }

            if (printf("%s state=%s temp=%.1f rh=%.1f leds=0x%x status=0x%08x\n",
                       timestamp, fsm_state_name(machine.state),
                       reading.temp_c, reading.rh_pct, (unsigned)leds,
                       (unsigned)record.status) < 0)
                return 1;

            if (entered_jam && print_history(history) != 0)
                return 1;
        }

        if (tick == last_tick)
            break;
    }
    return 0;
}

int main(int argc, char *argv[])
{
    bool report_only = argc == 3 && strcmp(argv[2], "--report") == 0;
    if (argc != 2 && !report_only) {
        fprintf(stderr, "Usage: %s scenario.txt [--report]\n", argv[0]);
        return 1;
    }

    scenario_t scenario;
    int rc = scenario_load(argv[1], &scenario);
    if (rc != 0) {
        if (rc > 0)
            fprintf(stderr, "Invalid scenario at line %d\n", rc);
        else
            fprintf(stderr, "Cannot load scenario: %s\n", argv[1]);
        return 1;
    }

    int last_tick = scenario.lines[scenario.count - 1].tick;
    intmax_t start = (intmax_t)scenario.start;
    if (start > INTMAX_MAX - last_tick) {
        fprintf(stderr, "Scenario time is out of range\n");
        return 1;
    }
    time_t end = (time_t)(start + last_tick);
    if ((intmax_t)end != start + last_tick) {
        fprintf(stderr, "Scenario time is out of range\n");
        return 1;
    }

    uint32_t *base = iom361_initialize(4, 3, &rc);
    if (base == NULL || rc != 0) {
        fprintf(stderr, "Initialization failed: %d\n", rc);
        return 1;
    }
    iom361_set_display(false);

    store_t *store = store_create();
    if (store == NULL) {
        fprintf(stderr, "Cannot create reading store\n");
        return 1;
    }
    aux_t *history = aux_create();
    if (history == NULL) {
        fprintf(stderr, "Cannot create event history\n");
        store_destroy(store);
        return 1;
    }
    int result = replay(base, &scenario, store, history, report_only);
    if (result == 0 && report_only) {
        report_t report;
        if (report_build(store, &report) != 0) {
            fprintf(stderr, "Cannot build state time report\n");
            result = 1;
        } else if (report_print(stdout, &report) != 0) {
            fprintf(stderr, "Cannot write state time report\n");
            result = 1;
        }
    }
    aux_destroy(history);
    store_destroy(store);
    if (fflush(stdout) == EOF)
        result = 1;
    return result;
}
