#pragma once
#include <stdint.h>

// Animated decorations for special days, drawn into a 64x64 RGB888 frame.
// All motion is a pure function of t_ms, so there is no state to keep.

void celebrate_balloons(uint32_t t_ms, uint8_t *out);      // birthday, behind the number
void celebrate_butterflies(uint32_t t_ms, uint8_t *out);   // birthday, in front of the number
void celebrate_hearts(uint32_t t_ms, uint8_t *out);        // anniversary, behind the number

// Strength (0..1) of the "lub-dub" heartbeat at this moment.
float celebrate_beat(uint32_t t_ms);

// Rainbow used by the balloons and the birthday caption (index wraps around).
const uint8_t *celebrate_color(uint32_t index);
