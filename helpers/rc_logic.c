#include "rc_logic.h"

bool rc_is_new_press(
    bool have_last,
    uint64_t fp,
    uint64_t last_fp,
    uint32_t now,
    uint32_t last_tick,
    uint32_t gap_ms) {
    if(!have_last) return true;
    if(fp != last_fp) return true;
    return (uint32_t)(now - last_tick) > gap_ms;
}

uint64_t rc_fingerprint(uint32_t hash, uint16_t bits) {
    /* Mix the length in so a 24 bit and a 32 bit parcel with the same hash
     * stay distinct, and never leave the low byte empty. */
    uint64_t h = 1469598103934665603ULL ^ ((uint64_t)bits << 40);
    h ^= hash;
    h *= 1099511628211ULL;
    return h ^ (h >> 29);
}
