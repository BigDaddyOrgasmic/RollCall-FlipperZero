#pragma once

#include <stdbool.h>
#include <stdint.h>

/** True when a decode is a new press rather than a repeat of the last frame. */
bool rc_is_new_press(
    bool have_last,
    uint64_t fp,
    uint64_t last_fp,
    uint32_t now,
    uint32_t last_tick,
    uint32_t gap_ms);

/** Fingerprint from a 32-bit parcel hash and a bit count, with no zero low byte. */
uint64_t rc_fingerprint(uint32_t hash, uint16_t bits);
