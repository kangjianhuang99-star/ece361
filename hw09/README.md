# ECE 361 Homework 9

Run these commands in `hw09/` on Ubuntu with GCC, Make, and Valgrind installed.

```sh
make
make test
make memcheck
make clean
```

The test program prints PASS or FAIL for each case and exits with a nonzero status if a test fails.

## Table 2

With 1000 buckets, the multiples of 10 produce only 100 possible remainders (0, 10, ..., 990), so each occupied bucket holds 10 of the 1000 keys.
With 1009 buckets, 10 and 1009 are relatively prime, so the remainders repeat only after 1009 steps and the first 1000 keys all occupy different buckets.
