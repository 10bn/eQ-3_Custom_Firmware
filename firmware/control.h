/* SPDX-License-Identifier: MIT */
#ifndef EQ3_CONTROL_H
#define EQ3_CONTROL_H

#include <stdint.h>

/* Test parameters. None of these are calibrated device settings. */
#define TRV_UNKNOWN 255u
#define TRV_CONTACTS 2u
#define TRV_DIRECT_MAX_S 900u
#define TRV_LOCAL_S 300u
#define TRV_ROOM_S 300u
#define TRV_POSITION_S 300u
#define TRV_WINDOW_S 600u
#define TRV_UNTIL_CLOSED UINT16_MAX
#define TRV_FROST_COLD 500
#define TRV_FROST_CLEAR 700

enum trv_mode {
    TRV_INHIBITED, TRV_FROST, TRV_WINDOW, TRV_STANDBY, TRV_DIRECT, TRV_ROOM, TRV_LOCAL
};

typedef struct {
    int16_t local_centi, room_centi, target_centi;
    uint16_t local_s, room_s, position_s, direct_s, window_s[TRV_CONTACTS];
    uint8_t frost, standby, requested, estimated;
} trv_t;

/* A software demand only. No operation here writes a peripheral or boots a chip. */
typedef struct {
    uint8_t mode;
    uint8_t demand_pct;    /* TRV_UNKNOWN means no motion request is available. */
    uint8_t estimated_pct; /* Last independent feedback, or TRV_UNKNOWN. */
} trv_result_t;

void trv_init(trv_t *c);
void trv_advance(trv_t *c, uint32_t elapsed_s);
void trv_local(trv_t *c, int16_t centi);
void trv_room(trv_t *c, int16_t centi);
void trv_feedback(trv_t *c, uint8_t valid, uint8_t raw_position);
uint8_t trv_setpoint(trv_t *c, int16_t centi, uint8_t standby);
/* Periodic senders time out. Trigger-only senders need an explicit close. */
uint8_t trv_contact(trv_t *c, uint8_t slot, uint8_t open, uint8_t trigger_only);
/* For an already validated command only. A retry is a new grant, never implicit. */
uint8_t trv_direct(trv_t *c, int16_t percent, uint32_t seconds);
void trv_cancel(trv_t *c);
void trv_read(const trv_t *c, trv_result_t *result);

#endif
