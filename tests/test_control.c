/* SPDX-License-Identifier: MIT */
/* These exact checks run in the native executable and in the STM8 simulator. */
#include "control.h"
#include "bthome.h"
#include "group.h"
#ifndef __SDCC_stm8
#include <stdio.h>
#endif

static trv_t c;
static trv_result_t out;
static uint16_t checks;
#define CHECK(test) do { ++checks; if (!(test)) return __LINE__; } while (0)
#define EXPECT(mode_, pct_) do { \
    trv_read(&c, &out); \
    CHECK(out.mode == (mode_) && out.demand_pct == (pct_)); \
} while (0)

static void prepare(void)
{
    trv_init(&c);
    trv_local(&c, 1900);
    trv_feedback(&c, 1, 102);
}

static uint16_t commands(void)
{
    uint16_t n;

    trv_init(&c);
    EXPECT(TRV_INHIBITED, TRV_UNKNOWN);
    CHECK(out.estimated_pct == TRV_UNKNOWN);
    CHECK(!trv_direct(&c, 100, 30));
    trv_local(&c, 1900);
    EXPECT(TRV_INHIBITED, TRV_UNKNOWN);
    trv_feedback(&c, 1, 102);
    EXPECT(TRV_LOCAL, 50);
    CHECK(out.estimated_pct == 40);

    /* Each legal command must leave the measured position alone. */
    for (n = 0; n <= 100; ++n) {
        CHECK(trv_direct(&c, (int16_t)n, 60));
        EXPECT(TRV_DIRECT, n);
        CHECK(out.estimated_pct == 40);
    }
    trv_advance(&c, 59);
    CHECK(!trv_direct(&c, 101, 100));
    CHECK(!trv_direct(&c, -1, 100));
    CHECK(!trv_direct(&c, 42, 0));
    CHECK(!trv_direct(&c, 42, TRV_DIRECT_MAX_S + 1u));
    CHECK(!trv_direct(&c, 42, 65537UL));
    EXPECT(TRV_DIRECT, 100);
    trv_advance(&c, 1);
    EXPECT(TRV_LOCAL, 50);
    CHECK(c.requested == TRV_UNKNOWN);
    return 0;
}

static uint16_t timeouts(void)
{
    uint16_t n;
    prepare();
    CHECK(trv_direct(&c, 0, TRV_DIRECT_MAX_S));
    trv_cancel(&c);
    EXPECT(TRV_LOCAL, 50);
    CHECK(trv_direct(&c, 25, TRV_DIRECT_MAX_S));
    for (n = 0; n < 9; ++n) {
        trv_advance(&c, 100);
        trv_local(&c, 1900);
        trv_feedback(&c, 1, 0);
        if (n < 8) EXPECT(TRV_DIRECT, 25);
    }
    EXPECT(TRV_LOCAL, 50);
    CHECK(trv_direct(&c, 100, 120));
    trv_advance(&c, 110);
    CHECK(trv_direct(&c, 13, 30));
    trv_advance(&c, 29);
    EXPECT(TRV_DIRECT, 13);
    trv_advance(&c, 1);
    EXPECT(TRV_LOCAL, 50);
    CHECK(trv_direct(&c, 70, 60));
    trv_init(&c);
    EXPECT(TRV_INHIBITED, TRV_UNKNOWN);
    CHECK(!c.direct_s && c.requested == TRV_UNKNOWN);
    prepare();
    CHECK(trv_direct(&c, 70, 60));
    CHECK(!trv_setpoint(&c, 499, 0) && !trv_setpoint(&c, 3001, 0));
    CHECK(!trv_setpoint(&c, 2000, 2));
    EXPECT(TRV_DIRECT, 70);
    CHECK(trv_setpoint(&c, 2001, 0));
    EXPECT(TRV_LOCAL, 51);
    return 0;
}

static uint16_t positions(void)
{
    uint16_t n;
    uint8_t last;
    prepare();
    /* Independent feedback rounding over the full byte range. */
    last = 0;
    for (n = 0; n < 256; ++n) {
        trv_feedback(&c, 1, (uint8_t)n);
        trv_read(&c, &out);
        CHECK(out.estimated_pct >= last && out.estimated_pct <= 100);
        CHECK(out.estimated_pct <= last + 1);
        last = out.estimated_pct;
    }
    CHECK(last == 100);
    trv_feedback(&c, 1, 119);
    trv_read(&c, &out);
    CHECK(out.estimated_pct == 47);
    return 0;
}

static uint16_t failures(void)
{
    /* A transient loss between reads must cancel the override. */
    prepare();
    CHECK(trv_direct(&c, 80, 60));
    trv_feedback(&c, 0, 255);
    EXPECT(TRV_INHIBITED, TRV_UNKNOWN);
    CHECK(out.estimated_pct == TRV_UNKNOWN);
    trv_feedback(&c, 1, 119);
    EXPECT(TRV_LOCAL, 50);
    CHECK(trv_direct(&c, 80, 60));
    trv_local(&c, -32767);
    trv_local(&c, 1910);
    EXPECT(TRV_LOCAL, 45);
    return 0;
}

static uint16_t freshness(void)
{
    prepare();
    trv_room(&c, 2100);
    EXPECT(TRV_ROOM, 0);
    trv_advance(&c, 299);
    trv_local(&c, 1800);
    trv_feedback(&c, 1, 0);
    EXPECT(TRV_ROOM, 0);
    trv_advance(&c, 1);
    EXPECT(TRV_LOCAL, 100);
    trv_room(&c, 32767);
    EXPECT(TRV_LOCAL, 100);
    trv_room(&c, 1999);
    EXPECT(TRV_ROOM, 1);
    trv_advance(&c, 299);
    EXPECT(TRV_INHIBITED, TRV_UNKNOWN);
    CHECK(out.estimated_pct == TRV_UNKNOWN);
    prepare();
    CHECK(trv_direct(&c, 33, 900));
    trv_advance(&c, 65537UL);
    EXPECT(TRV_INHIBITED, TRV_UNKNOWN);
    CHECK(!c.direct_s && !c.local_s && !c.position_s);
    prepare();
    trv_advance(&c, 250);
    trv_local(&c, 1900);
    CHECK(trv_direct(&c, 70, 120));
    trv_advance(&c, 50);
    EXPECT(TRV_INHIBITED, TRV_UNKNOWN);
    trv_feedback(&c, 1, 0);
    EXPECT(TRV_LOCAL, 50);
    CHECK(trv_direct(&c, 0, 60));
    trv_room(&c, -1);
    trv_room(&c, 1800);
    EXPECT(TRV_ROOM, 100);
    CHECK(!c.direct_s);
    trv_advance(&c, UINT32_MAX);
    EXPECT(TRV_INHIBITED, TRV_UNKNOWN);
    return 0;
}

static uint16_t windows(void)
{
    /* Two independent contacts, including a lost close event. */
    prepare();
    CHECK(!trv_contact(&c, 2, 1, 0));
    CHECK(!trv_contact(&c, 0, 2, 0));
    CHECK(trv_direct(&c, 70, 60));
    CHECK(trv_contact(&c, 0, 1, 0));
    EXPECT(TRV_WINDOW, 0);
    CHECK(!trv_direct(&c, 60, 120));
    CHECK(trv_contact(&c, 1, 1, 0) && trv_contact(&c, 0, 0, 0));
    EXPECT(TRV_WINDOW, 0);
    CHECK(trv_contact(&c, 1, 0, 0));
    EXPECT(TRV_LOCAL, 50);
    CHECK(trv_contact(&c, 0, 1, 0));
    trv_advance(&c, TRV_WINDOW_S - 1);
    trv_local(&c, 1900);
    trv_feedback(&c, 1, 0);
    EXPECT(TRV_WINDOW, 0);
    trv_advance(&c, 1);
    EXPECT(TRV_LOCAL, 50);
    return 0;
}

static uint16_t frost(void)
{
    prepare();
    /* Frost latches independently of the selected temperature source. */
    CHECK(trv_direct(&c, 0, 60));
    trv_room(&c, 2300);
    trv_local(&c, 500);
    EXPECT(TRV_FROST, 100);
    CHECK(!trv_direct(&c, 0, 60));
    trv_local(&c, 699);
    EXPECT(TRV_FROST, 100);
    trv_local(&c, 700);
    EXPECT(TRV_ROOM, 0);
    CHECK(trv_setpoint(&c, 2000, 1));
    EXPECT(TRV_STANDBY, 0);
    CHECK(!trv_direct(&c, 1, 60));
    CHECK(trv_contact(&c, 0, 1, 0));
    trv_room(&c, -100);
    EXPECT(TRV_FROST, 100);
    trv_local(&c, 8100);
    EXPECT(TRV_INHIBITED, TRV_UNKNOWN);
    trv_local(&c, 800);
    EXPECT(TRV_FROST, 100);
    trv_room(&c, 700);
    EXPECT(TRV_WINDOW, 0);
    CHECK(trv_contact(&c, 0, 0, 0));
    EXPECT(TRV_STANDBY, 0);
    return 0;
}

static uint16_t sensor_vectors(void)
{
    /* Service data includes the 16-bit UUID, excludes AD length and AD type. */
    static const uint8_t room[] = {0xd2,0xfc,0x40,0,9,1,97,2,0xc4,9,3,0xbf,0x13};
    static const uint8_t cold[] = {0xd2,0xfc,0x40,2,0x9c,0xff};
    static const uint8_t tenths[] = {0xd2,0xfc,0x40,0x45,0x11,1};
    static const uint8_t open[] = {0xd2,0xfc,0x44,0,10,1,99,5,0,1,2,0x2d,1,0x3f,0,1};
    static const uint8_t closed[] = {0xd2,0xfc,0x44,0x11,0};
    static const uint8_t door[] = {0xd2,0xfc,0x40,0x1a,1};
    static const uint8_t repeated[] = {0xd2,0xfc,0x40,2,0x23,8,2,0x56,8};
    static const uint8_t mixed[] = {0xd2,0xfc,0x40,2,0x23,8,0x11,1};
    static const uint8_t unsupported[] = {0xd2,0xfc,0x40,0x2d,0,0xfe};
    static const uint8_t invalid[] = {0xd2,0xfc,0x40,0x2d,2};
    static const uint8_t out_of_range[] = {0xd2,0xfc,0x40,0x45,0xff,0x7f};
    static const uint8_t other_format[] = {0xd2,0xfc,0x41,0x02,0xc4,0x09};
    static const uint8_t other_uuid[] = {0xfc,0xd2,0x40,0x2d,1};
    observation_t obs;
    uint8_t n;

    prepare();
    CHECK(bthome_parse(room, sizeof room, &obs));
    CHECK(!obs.trigger_based && obs.kind == OBS_TEMPERATURE && obs.value == 2500 && obs.has_id && obs.id == 9);
    trv_room(&c, obs.value);
    EXPECT(TRV_ROOM, 0);
    CHECK(bthome_parse(tenths, sizeof tenths, &obs));
    CHECK(obs.kind == OBS_TEMPERATURE && obs.value == 2730 && !obs.has_id);
    CHECK(bthome_parse(open, sizeof open, &obs));
    CHECK(obs.kind == OBS_CONTACT && obs.value == 1 && obs.id == 10);
    CHECK(trv_contact(&c, 1, (uint8_t)obs.value, obs.trigger_based));
    EXPECT(TRV_WINDOW, 0);
    CHECK(obs.trigger_based);
    trv_advance(&c, UINT32_MAX);
    trv_local(&c, 1900);
    trv_feedback(&c, 1, 0);
    EXPECT(TRV_WINDOW, 0);
    CHECK(!trv_contact(&c, 1, 0, 2));
    EXPECT(TRV_WINDOW, 0);
    CHECK(bthome_parse(closed, sizeof closed, &obs));
    CHECK(obs.kind == OBS_CONTACT && !obs.value);
    CHECK(trv_contact(&c, 1, (uint8_t)obs.value, obs.trigger_based));
    EXPECT(TRV_LOCAL, 50);
    CHECK(bthome_parse(door, sizeof door, &obs) && obs.kind == OBS_CONTACT && obs.value);
    CHECK(bthome_parse(cold, sizeof cold, &obs) && obs.value == -100);
    trv_room(&c, obs.value);
    EXPECT(TRV_FROST, 100);

    for (n = 0; n < sizeof cold; ++n) {
        CHECK(!bthome_parse(cold, n, &obs));
        CHECK(obs.kind == OBS_NONE);
    }
    CHECK(!bthome_parse(cold, sizeof cold, 0));
    CHECK(!bthome_parse(0, 0, &obs));
    CHECK(!bthome_parse(room, sizeof room - 1, &obs));
    CHECK(!bthome_parse(repeated, sizeof repeated, &obs));
    CHECK(!bthome_parse(mixed, sizeof mixed, &obs));
    CHECK(!bthome_parse(invalid, sizeof invalid, &obs));
    CHECK(!bthome_parse(unsupported, sizeof unsupported, &obs));
    CHECK(!bthome_parse(out_of_range, sizeof out_of_range, &obs));
    CHECK(!bthome_parse(other_uuid, sizeof other_uuid, &obs));
    CHECK(!bthome_parse(other_format, sizeof other_format, &obs));
    CHECK(obs.kind == OBS_NONE);
    return 0;
}

static uint16_t group_vectors(void)
{
    group_t a, b;
    trv_t second;
    room_change_t old, newer;
    trv_result_t feedback;
    prepare();
    trv_init(&second);
    trv_local(&second, 2050);
    trv_feedback(&second, 1, 0);
    group_init(&a, 7, 1);
    group_init(&b, 7, 2);
    CHECK(!group_receive(&a, &c, &b.latest));
    CHECK(group_edit(&a, &c, 2100, 0));
    old = a.latest;
    CHECK(group_receive(&b, &second, &a.latest));
    EXPECT(TRV_LOCAL, 100);
    trv_read(&second, &feedback);
    CHECK(second.target_centi == 2100 && feedback.demand_pct == 25);
    CHECK(trv_direct(&second, 18, 30));
    CHECK(!group_receive(&b, &second, &old) && second.direct_s == 30);
    CHECK(group_edit(&a, &c, 2200, 0));
    CHECK(group_receive(&b, &second, &a.latest) && !second.direct_s);

    /* A and B make different edits before receiving one another's change. */
    CHECK(group_edit(&a, &c, 2300, 0));
    CHECK(group_edit(&b, &second, 1600, 1));
    newer = a.latest;
    CHECK(!group_receive(&b, &second, &newer));
    CHECK(group_receive(&a, &c, &b.latest));
    CHECK(c.target_centi == 1600 && c.standby == 1);
    EXPECT(TRV_STANDBY, 0);
    CHECK(!group_receive(&b, &second, &old));
    CHECK(!group_receive(&a, &c, &b.latest));
    CHECK(group_edit(&a, &c, 2250, 0));
    newer = a.latest;
    newer.room = 8;
    CHECK(!group_receive(&b, &second, &newer));
    newer = a.latest;
    newer.target_centi = 5000;
    CHECK(!group_receive(&b, &second, &newer));
    CHECK(second.target_centi == 1600);
    CHECK(group_receive(&b, &second, &a.latest));
    CHECK(second.target_centi == c.target_centi && !second.standby);
    CHECK(!group_edit(&a, &c, 499, 0));
    a.latest.revision = UINT32_MAX;
    CHECK(!group_edit(&a, &c, 2000, 0));
    group_init(&a, 0, 1);
    CHECK(!group_edit(&a, &c, 2000, 0));
    return 0;
}

static uint16_t vectors(void)
{
    uint16_t line = commands();
    if (line) return line;
    line = timeouts();
    if (line) return line;
    line = positions();
    if (line) return line;
    line = failures();
    if (line) return line;
    line = freshness();
    if (line) return line;
    line = windows();
    if (line) return line;
    line = frost();
    if (line) return line;
    line = sensor_vectors();
    if (line) return line;
    return group_vectors();
}

#ifdef __SDCC_stm8
/* Simulator only. A breakpoint at the function entry preserves the report. */
volatile uint8_t test_report[5];

void test_finished(void)
{
    test_report[0] = 0;
}

void main(void)
{
    uint16_t line = vectors();
    test_report[1] = (uint8_t)(line >> 8);
    test_report[2] = (uint8_t)line;
    test_report[3] = (uint8_t)(checks >> 8);
    test_report[4] = (uint8_t)checks;
    test_report[0] = 0xa5;
    test_finished();
    for (;;) { (void)test_report[0]; }
}
#else
int main(void)
{
    uint16_t line = vectors();
    if (line) {
        fprintf(stderr, "Check failed on line %u\n", (unsigned)line);
        return 1;
    }
    printf("Control checks passed: %u\n", (unsigned)checks);
    return 0;
}
#endif
