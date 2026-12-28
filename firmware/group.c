/* SPDX-License-Identifier: MIT */
#include "group.h"

void group_init(group_t *g, uint16_t room_id, uint16_t device_id)
{
    g->self = device_id;
    g->latest.room = room_id;
    g->latest.revision = 0;
    g->latest.writer = 0;
    g->latest.standby = 0;
    g->latest.target_centi = 0;
}

uint8_t group_edit(group_t *g, trv_t *c, int16_t target_centi, uint8_t standby)
{
    if (!g->self || !g->latest.room || g->latest.revision == UINT32_MAX) return 0;
    if (!trv_setpoint(c, target_centi, standby)) return 0;
    ++g->latest.revision;
    g->latest.writer = g->self;
    g->latest.target_centi = target_centi;
    g->latest.standby = standby;
    return 1;
}

uint8_t group_receive(group_t *g, trv_t *c, const room_change_t *update)
{
    if (!g->self || !g->latest.room || update->room != g->latest.room ||
        !update->writer || update->writer == g->self || !update->revision) return 0;
    /* Concurrent edits converge on the greater writer ID. Neither the order
       of delivery nor a duplicate can revive an older setting. */
    if (update->revision < g->latest.revision ||
        (update->revision == g->latest.revision && update->writer <= g->latest.writer))
        return 0;
    if (!trv_setpoint(c, update->target_centi, update->standby)) return 0;
    g->latest = *update;
    return 1;
}
