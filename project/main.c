#include <stdio.h>
#include <stdint.h>
#include <time.h>
#include "sensor.h"
#include "scenario.h"
#include "fsm.h"
#include "store.h"
#include "status.h"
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

static int replay(uint32_t *base, const scenario_t *scenario, store_t *store)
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

        fsm_tick(&machine, &reading, switches);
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

        if (tick == last_tick)
            break;
    }
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s scenario.txt\n", argv[0]);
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
    int result = replay(base, &scenario, store);
    store_destroy(store);
    if (fflush(stdout) == EOF)
        result = 1;
    return result;
}
