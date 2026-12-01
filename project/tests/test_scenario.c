#include <stdio.h>
#include "scenario.h"

int main(void)
{
    scenario_t scenario = {0};
    int rc = scenario_load("scenarios/normal.txt", &scenario);
    const scenario_line_t *held = scenario_at(&scenario, 9);
    int valid = rc == 0 && scenario.start == (time_t)1791273600 && scenario.count > 0;
    int holding = held != NULL && held->tick == 8 && held->temp_c == 5.0f &&
                  held->rh_pct == 60.0f && held->switches == 0;
    int checks[] = {
        valid,
        holding,
        scenario_at(&scenario, -1) == NULL,
        scenario_load("tests/scenario_invalid/no_start.txt", &scenario) == 1,
        scenario_load("tests/scenario_invalid/missing_field.txt", &scenario) == 2,
        scenario_load("tests/scenario_invalid/duplicate_tick.txt", &scenario) == 3,
        scenario_load("tests/scenario_invalid/nonfinite.txt", &scenario) == 2
    };
    const char *names[] = {"load comments and blank lines", "hold values between lines",
                           "no negative tick", "reject missing start",
                           "reject missing field", "reject duplicate tick",
                           "reject nonfinite sensor value"};
    int count = (int)(sizeof checks / sizeof checks[0]);
    int passed = 0;
    for (int i = 0; i < count; i++) {
        printf("%s %s\n", checks[i] ? "PASS" : "FAIL", names[i]);
        passed += checks[i];
    }
    printf("%d passed, %d failed\n", passed, count - passed);
    return passed == count ? 0 : 1;
}
