/* SPDX-License-Identifier: MIT */
#ifndef EQ3_GROUP_H
#define EQ3_GROUP_H

#include "control.h"

/* In-memory model. Never send raw structs over a link. */
typedef struct {
    uint32_t revision;
    uint16_t room, writer;
    int16_t target_centi;
    uint8_t standby;
} room_change_t;

typedef struct {
    uint16_t self;
    room_change_t latest;
} group_t;

void group_init(group_t *g, uint16_t room_id, uint16_t device_id);
uint8_t group_edit(group_t *g, trv_t *c, int16_t target_centi, uint8_t standby);
uint8_t group_receive(group_t *g, trv_t *c, const room_change_t *update);

#endif
