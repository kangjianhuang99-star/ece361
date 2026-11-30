#ifndef VENDING_SENSOR_H
#define VENDING_SENSOR_H

/* Read and timestamp cabinet temperature and relative humidity. */

#include <stdint.h>
#include <time.h>

typedef struct {
    time_t t;
    float temp_c;
    float rh_pct;
} reading_t;

/* Store the reading at now in r (non-null), rounded to 0.1 degrees C and
   0.1 %RH. Return 0 on success or the iom361 read error, leaving r unchanged on failure. */
int sensor_read(uint32_t *base, time_t now, reading_t *r);

#endif
