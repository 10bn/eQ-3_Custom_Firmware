/* SPDX-License-Identifier: MIT */
/* A fully synthetic room. No device discovery or I/O. */
#include <stdio.h>
#include "control.h"
#include "bthome.h"
#include "group.h"

static trv_t left, right;
static unsigned seconds;

static void advance(unsigned dt)
{
    seconds += dt;
    trv_advance(&left, dt);
    trv_advance(&right, dt);
}

static void show_one(const trv_t *c)
{
    static const char *names[] = {"STOP", "Frost", "Window", "Standby", "Direct", "Room", "Local"};
    trv_result_t result;
    trv_read(c, &result);
    printf("%-8s ", names[result.mode]);
    if (result.demand_pct == TRV_UNKNOWN) printf(" -- ");
    else printf("%3u%%", (unsigned)result.demand_pct);
    if (result.estimated_pct == TRV_UNKNOWN) printf(" /  --    ");
    else printf(" / %3u%%   ", (unsigned)result.estimated_pct);
}

static void show(const char *event)
{
    printf("%3us  ", seconds);
    show_one(&left);
    show_one(&right);
    puts(event);
}

int main(void)
{
    static const uint8_t room_temp[] = {0xd2, 0xfc, 0x40, 0, 1, 2, 0xd0, 0x07};
    static const uint8_t window[] = {0xd2, 0xfc, 0x44, 0x2d, 1};
    observation_t sample;
    group_t a, b;
    trv_init(&left);
    trv_init(&right);
    group_init(&a, 1, 1);
    group_init(&b, 1, 2);
    puts("SIMULATION ONLY    Each column shows demand / estimated position");
    puts("Time  Radiator A             Radiator B             Event");
    show("Boot without feedback");
    trv_local(&left, 1950);
    trv_local(&right, 2050);
    trv_feedback(&left, 1, 102);
    trv_feedback(&right, 1, 51);
    if (!group_edit(&a, &left, 2100, 0) || !group_receive(&b, &right, &a.latest)) return 1;
    show("Shared target 21 C, local readings 19.5 and 20.5 C");
    if (!trv_direct(&left, 70, 60)) return 1;
    show("A receives 70% for 60 s");
    advance(59);
    show("No feedback change");
    advance(1);
    show("A returns to local control");
    if (!bthome_parse(room_temp, sizeof room_temp, &sample) || sample.kind != OBS_TEMPERATURE)
        return 1;
    trv_room(&left, sample.value);
    trv_room(&right, sample.value);
    show("Same BLE sample, 20 C");
    advance(20);
    if (!bthome_parse(window, sizeof window, &sample) || sample.kind != OBS_CONTACT)
        return 1;
    trv_contact(&left, 0, (uint8_t)sample.value, sample.trigger_based);
    trv_contact(&right, 0, (uint8_t)sample.value, sample.trigger_based);
    show("Open window");
    advance(10);
    trv_local(&left, 450);
    show("A detects local frost risk");
    advance(30);
    trv_contact(&left, 0, 0, 1);
    trv_contact(&right, 0, 0, 1);
    show("Window closed, A still cold");
    trv_local(&left, 1950);
    trv_local(&right, 2050);
    trv_feedback(&left, 1, 102);
    trv_feedback(&right, 1, 51);
    show("Frost cleared");
    advance(240);
    show("Room sample expires");
    advance(60);
    show("No fresh local measurements");
    return 0;
}
