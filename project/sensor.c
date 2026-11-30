#include "sensor.h"
#include "iom361_r4.h"

#include <math.h>

int sensor_read(uint32_t *base, time_t now, reading_t *r)
{
    if (r == NULL)
        return 1;

    int rc;
    uint32_t raw_temp = iom361_readReg(base, TEMP_REG, &rc);
    if (rc != 0)
        return rc;

    uint32_t raw_rh = iom361_readReg(base, HUMID_REG, &rc);
    if (rc != 0)
        return rc;

    const uint32_t mask = 0xFFFFFu;
    const double scale = 1048576.0;
    double temp_c = (raw_temp & mask) / scale * 200.0 - 50.0;
    double rh_pct = (raw_rh & mask) / scale * 100.0;

    r->t = now;
    r->temp_c = (float)(round(temp_c * 10.0) / 10.0);
    r->rh_pct = (float)(round(rh_pct * 10.0) / 10.0);
    return 0;
}
