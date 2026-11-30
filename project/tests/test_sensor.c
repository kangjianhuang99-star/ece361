#include <stdio.h>
#include "sensor.h"
#include "iom361_r4.h"

static int reads_as(uint32_t *base, float temp, float rh, float want_temp, float want_rh)
{
    reading_t r = {0};
    _iom361_set_sensor1(temp, rh);
    return sensor_read(base, 42, &r) == 0 && r.t == 42 &&
           r.temp_c == want_temp && r.rh_pct == want_rh;
}

int main(void)
{
    int rc;
    uint32_t *base = iom361_initialize(4, 3, &rc);
    if (base == NULL || rc != 0)
        return 1;

    reading_t previous = {17, 5.0f, 60.0f};
    int checks[] = {
        reads_as(base, 0, 0, 0, 0),
        reads_as(base, 100, 100, 100, 100),
        reads_as(base, 8, 60, 8, 60),
        reads_as(base, 6, 60, 6, 60),
        reads_as(base, -2.36f, 47.84f, -2.4f, 47.8f),
        sensor_read(NULL, 99, &previous) == 1 &&
            previous.t == 17 && previous.temp_c == 5.0f && previous.rh_pct == 60.0f
    };
    const char *names[] = {"zero", "upper humidity limit", "warm threshold",
                           "cool threshold", "rounding", "failed read preserves record"};
    int count = (int)(sizeof checks / sizeof checks[0]);
    int passed = 0;
    for (int i = 0; i < count; i++) {
        printf("%s %s\n", checks[i] ? "PASS" : "FAIL", names[i]);
        passed += checks[i];
    }
    printf("%d passed, %d failed\n", passed, count - passed);
    return passed == count ? 0 : 1;
}
