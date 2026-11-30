#include <stdio.h>
#include "status.h"

static bool check_state(state_t state)
{
    for (unsigned flags = 0; flags < 16; flags++) {
        status_t original = {
            state, (flags & 1u) != 0, (flags & 2u) != 0,
            (flags & 4u) != 0, (flags & 8u) != 0
        };
        uint32_t word = status_pack(original);
        uint32_t expected = (uint32_t)state + flags * 8u;
        status_t decoded = status_unpack(word);
        if (word != expected || (word & 0xFFFFFF80u) != 0 ||
            decoded.state != original.state || decoded.motor != original.motor ||
            decoded.coin_return != original.coin_return ||
            decoded.out_of_service != original.out_of_service ||
            decoded.credit_nonzero != original.credit_nonzero)
            return false;
    }
    return true;
}

int main(void)
{
    status_t dispensing = {DISPENSING, true, false, false, true};
    status_t jam = {JAM, false, false, true, false};
    status_t decoded = status_unpack(0xFFFFFFCAu);
    bool checks[] = {
        check_state(IDLE),
        check_state(ACCEPTING),
        check_state(DISPENSING),
        check_state(CHANGE),
        check_state(JAM),
        status_pack(dispensing) == 0x4Au,
        status_pack(jam) == 0x24u,
        decoded.state == DISPENSING && decoded.motor && !decoded.coin_return &&
            !decoded.out_of_service && decoded.credit_nonzero &&
            status_pack(decoded) == 0x4Au
    };
    const char *names[] = {"IDLE round trip", "ACCEPTING round trip",
                           "DISPENSING round trip", "CHANGE round trip",
                           "JAM round trip", "dispensing layout",
                           "jam layout", "unused bits ignored"};
    int count = (int)(sizeof checks / sizeof checks[0]);
    int passed = 0;
    for (int i = 0; i < count; i++) {
        printf("%s %s\n", checks[i] ? "PASS" : "FAIL", names[i]);
        passed += checks[i];
    }
    printf("%d passed, %d failed\n", passed, count - passed);
    return passed == count ? 0 : 1;
}
