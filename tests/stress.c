/* SPDX-License-Identifier: MIT */
/* Repeatable combinations of simulated control events. Host only. */
#include "control.h"
#include <stdio.h>
#include <stdlib.h>

static uint32_t seed = 0x31a51u;

static uint32_t draw(uint32_t limit)
{
    seed = seed * 1664525u + 1013904223u;
    return (seed >> 8) % limit;
}

#define VERIFY(v) do { if (!(v)) { \
    fprintf(stderr, "Event %lu failed at line %d\n", (unsigned long)i, __LINE__); \
    return EXIT_FAILURE; \
} } while (0)

int main(void)
{
    trv_t c;
    trv_result_t out;
    uint32_t i;
    uint32_t counts[TRV_LOCAL + 1] = {0};
    uint16_t before;
    uint8_t mode, choice, slot;
    int16_t value;
    trv_init(&c);
    for (i = 0; i < 100000; ++i) {
        uint32_t tick = draw(12);
        before = c.direct_s;
        trv_advance(&c, tick);
        choice = (uint8_t)draw(20);
        switch (choice) {
        case 0:
            trv_cancel(&c);
            break;
        case 1:
            value = (int16_t)(500 + draw(2501));
            trv_setpoint(&c, value, draw(8) == 0);
            break;
        case 2:
        case 3:
            slot = (uint8_t)draw(2);
            trv_contact(&c, slot, (uint8_t)(draw(4) == 0), (uint8_t)(choice == 3));
            break;
        case 4:
        case 5:
        case 6:
            trv_room(&c, (int16_t)draw(3501) - 500);
            break;
        case 7:
        case 8:
        case 9:
            trv_local(&c, (int16_t)draw(3501) - 500);
            break;
        case 10:
        case 11:
        case 12:
            slot = (uint8_t)(draw(12) != 0);
            trv_feedback(&c, slot, (uint8_t)draw(256));
            break;
        case 13:
            if (draw(10) == 0) trv_init(&c);
            break;
        case 14:
            trv_advance(&c, draw(2) ? 300 : UINT32_MAX);
            break;
        default:
            value = (int16_t)draw(105) - 2;
            trv_direct(&c, value, draw(950));
            break;
        }
        trv_read(&c, &out);
        mode = out.mode;
        VERIFY(mode <= TRV_LOCAL);
        ++counts[mode];
        VERIFY(out.demand_pct <= 100 || out.demand_pct == TRV_UNKNOWN);
        VERIFY((out.estimated_pct == TRV_UNKNOWN) == (c.position_s == 0));
        VERIFY(out.estimated_pct <= 100 || out.estimated_pct == TRV_UNKNOWN);
        VERIFY((c.direct_s == 0) == (c.requested == TRV_UNKNOWN));
        VERIFY(c.direct_s <= TRV_DIRECT_MAX_S);
        if (choice < 15 && tick >= before) VERIFY(c.direct_s == 0);
        if (!c.local_s || !c.position_s) {
            VERIFY(mode == TRV_INHIBITED && out.demand_pct == TRV_UNKNOWN);
        } else if (c.local_centi <= TRV_FROST_COLD ||
                   (c.room_s && c.room_centi <= TRV_FROST_COLD) || c.frost) {
            VERIFY(mode == TRV_FROST && out.demand_pct == 100);
        } else if (c.window_s[0] || c.window_s[1]) {
            VERIFY(mode == TRV_WINDOW && out.demand_pct == 0);
        } else if (c.standby) {
            VERIFY(mode == TRV_STANDBY && out.demand_pct == 0);
        } else if (c.direct_s) {
            VERIFY(mode == TRV_DIRECT && out.demand_pct == c.requested);
        } else {
            VERIFY(mode == (c.room_s ? TRV_ROOM : TRV_LOCAL));
        }
        VERIFY((mode == TRV_DIRECT) == (c.direct_s != 0));
    }
    for (mode = 0; mode <= TRV_LOCAL; ++mode) VERIFY(counts[mode] > 0);
    puts("Host stress test passed: 100000 events, all seven modes visited");
    return 0;
}
