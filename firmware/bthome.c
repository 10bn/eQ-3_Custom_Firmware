/* SPDX-License-Identifier: MIT */
#include "bthome.h"

static uint8_t field_size(uint8_t tag)
{
    switch (tag) {
    case 0x00: case 0x01: case 0x11: case 0x1a:
    case 0x2c: case 0x2d: case 0x2e:
        return 1;
    case 0x02: case 0x03: case 0x0c: case 0x3f: case 0x45:
        return 2;
    case 0x05:
        return 3;
    default:
        return 0;
    }
}

uint8_t bthome_parse(const uint8_t *data, uint16_t length, observation_t *out)
{
    uint16_t i = 3;
    uint8_t tag, size, last = 0;
    observation_t sample = {OBS_NONE, 0, 0, 0, 0};

    if (!out) return 0;
    *out = sample;
    if (!data || length < 5 || length > 255 || data[0] != 0xd2 || data[1] != 0xfc)
        return 0;
    if (data[2] != 0x40 && data[2] != 0x44) return 0;
    sample.trigger_based = data[2] == 0x44;

    /* Only the documented subset, with ascending and unique object IDs.
       Reject a second measurement instead of taking a thermostat's target
       temperature for the current room temperature. */
    while (i < length) {
        tag = data[i];
        if (i != 3 && tag <= last) return 0;
        last = tag;
        ++i;
        size = field_size(tag);
        if (!size || size > length - i) return 0;
        if (tag == 0x00) {
            sample.has_id = 1;
            sample.id = data[i];
        } else if (tag == 0x02 || tag == 0x45) {
            int32_t temperature = (int32_t)data[i] + 256L * data[i + 1];
            if (sample.kind != OBS_NONE) return 0;
            if (temperature >= 32768L) temperature -= 65536L;
            if (tag == 0x45) temperature *= 10;
            if (temperature < -4000 || temperature > 8000) return 0;
            sample.kind = OBS_TEMPERATURE;
            sample.value = (int16_t)temperature;
        } else if (tag == 0x11 || tag == 0x1a || tag == 0x2d) {
            if (sample.kind != OBS_NONE || data[i] > 1) return 0;
            sample.kind = OBS_CONTACT;
            sample.value = data[i];
        }
        i += size;
    }
    if (sample.kind == OBS_NONE) return 0;
    *out = sample;
    return 1;
}
