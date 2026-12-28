/* SPDX-License-Identifier: MIT */
#ifndef EQ3_BTHOME_H
#define EQ3_BTHOME_H

#include <stdint.h>

enum observation_kind { OBS_NONE, OBS_TEMPERATURE, OBS_CONTACT };
typedef struct {
    uint8_t kind;
    int16_t value; /* Hundredths of a degree Celsius, or 0 closed / 1 open. */
    uint8_t has_id, id, trigger_based;
} observation_t;

/* Offline parser for service data starting with D2 FC. No source authentication. */
uint8_t bthome_parse(const uint8_t *data, uint16_t length, observation_t *out);

#endif
