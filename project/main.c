#include <stdio.h>

#include "iom361_r4.h"

int main(void)
{
    int rc;
    if (iom361_initialize(4, 3, &rc) == NULL || rc != 0) {
        fprintf(stderr, "iom361 initialization failed (code %d)\n", rc);
        return 1;
    }

    puts("Vending machine");
    return 0;
}
