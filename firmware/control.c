/* SPDX-License-Identifier: MIT */
#include "control.h"

static uint16_t remaining(uint16_t s, uint32_t elapsed)
{
    return elapsed >= s ? 0u : (uint16_t)(s - (uint16_t)elapsed);
}

static uint8_t plausible(int16_t centi)
{
    return centi >= -4000 && centi <= 8000;
}

static uint8_t any_open(const trv_t *c)
{
    uint8_t i;
    for (i = 0; i < TRV_CONTACTS; ++i)
        if (c->window_s[i]) return 1;
    return 0;
}

void trv_cancel(trv_t *c)
{
    c->direct_s = 0;
    c->requested = TRV_UNKNOWN;
}

/* Cancel on the event itself. A short fault between two reads must still count. */
static void reconcile(trv_t *c)
{
    if ((c->local_s && c->local_centi <= TRV_FROST_COLD) ||
        (c->room_s && c->room_centi <= TRV_FROST_COLD))
        c->frost = 1;
    else if (c->local_s && c->local_centi >= TRV_FROST_CLEAR &&
             (!c->room_s || c->room_centi >= TRV_FROST_CLEAR))
        c->frost = 0;

    if (!c->local_s || !c->position_s || c->frost || any_open(c) ||
        c->standby || !c->direct_s)
        trv_cancel(c);
}

void trv_init(trv_t *c)
{
    uint8_t i;
    c->local_centi = c->room_centi = 0;
    c->target_centi = 2000;
    c->local_s = c->room_s = c->position_s = 0;
    for (i = 0; i < TRV_CONTACTS; ++i) c->window_s[i] = 0;
    c->standby = c->frost = 0;
    c->estimated = TRV_UNKNOWN;
    trv_cancel(c);
}

void trv_advance(trv_t *c, uint32_t elapsed_s)
{
    uint8_t i;
    c->local_s = remaining(c->local_s, elapsed_s);
    c->room_s = remaining(c->room_s, elapsed_s);
    c->position_s = remaining(c->position_s, elapsed_s);
    c->direct_s = remaining(c->direct_s, elapsed_s);
    for (i = 0; i < TRV_CONTACTS; ++i) {
        if (c->window_s[i] != TRV_UNTIL_CLOSED)
            c->window_s[i] = remaining(c->window_s[i], elapsed_s);
    }
    reconcile(c);
}

void trv_local(trv_t *c, int16_t centi)
{
    c->local_centi = centi;
    c->local_s = plausible(centi) ? TRV_LOCAL_S : 0u;
    reconcile(c);
}

void trv_room(trv_t *c, int16_t centi)
{
    c->room_centi = centi;
    c->room_s = plausible(centi) ? TRV_ROOM_S : 0u;
    reconcile(c);
}

void trv_feedback(trv_t *c, uint8_t valid, uint8_t raw_position)
{
    c->position_s = valid == 1 ? TRV_POSITION_S : 0u;
    c->estimated = c->position_s ?
        (uint8_t)(((uint16_t)raw_position * 100u + 127u) / 255u) : TRV_UNKNOWN;
    reconcile(c);
}

uint8_t trv_setpoint(trv_t *c, int16_t centi, uint8_t standby)
{
    if (centi < 500 || centi > 3000 || standby > 1) return 0;
    c->target_centi = centi;
    c->standby = standby;
    trv_cancel(c);
    return 1;
}

uint8_t trv_contact(trv_t *c, uint8_t slot, uint8_t open, uint8_t trigger_only)
{
    if (slot >= TRV_CONTACTS || open > 1 || trigger_only > 1) return 0;
    c->window_s[slot] = open ? (trigger_only ? TRV_UNTIL_CLOSED : TRV_WINDOW_S) : 0u;
    reconcile(c);
    return 1;
}

uint8_t trv_direct(trv_t *c, int16_t percent, uint32_t seconds)
{
    if (percent < 0 || percent > 100 || !seconds || seconds > TRV_DIRECT_MAX_S)
        return 0;
    c->requested = (uint8_t)percent;
    c->direct_s = (uint16_t)seconds;
    reconcile(c);
    return c->direct_s != 0;
}

static uint8_t proportional(int16_t error_centi)
{
    /* An explicit bench reference with no hidden integrator. */
    if (error_centi <= 0) return 0;
    if (error_centi >= 200) return 100;
    return (uint8_t)((error_centi + 1) / 2);
}

void trv_read(const trv_t *c, trv_result_t *result)
{
    result->estimated_pct = c->position_s ? c->estimated : TRV_UNKNOWN;
    if (!c->local_s || !c->position_s) {
        result->mode = TRV_INHIBITED;
        result->demand_pct = TRV_UNKNOWN;
    } else if (c->frost) {
        result->mode = TRV_FROST;
        result->demand_pct = 100;
    } else if (c->standby || any_open(c)) {
        result->mode = any_open(c) ? TRV_WINDOW : TRV_STANDBY;
        result->demand_pct = 0;
    } else if (c->direct_s) {
        result->mode = TRV_DIRECT;
        result->demand_pct = c->requested;
    } else {
        int16_t temp = c->room_s ? c->room_centi : c->local_centi;
        result->mode = c->room_s ? TRV_ROOM : TRV_LOCAL;
        result->demand_pct = proportional(c->target_centi - temp);
    }
}
