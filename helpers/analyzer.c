#include "analyzer.h"
#include <string.h>

/* Line separator for the hard-wrapped detail strings, so a rewrap is one edit. */
#define RC_WRAP "\n"

const char* rc_class_label(RcCodeClass cls) {
    switch(cls) {
    case RcCodeStatic:
        return "Fixed";
    case RcCodeDynamic:
        return "Rolling";
    default:
        return "Unknown";
    }
}

const char* rc_health_label(RcHealth h) {
    switch(h) {
    case RcHealthHealthy:
        return "HEALTHY";
    case RcHealthLikely:
        return "LIKELY OK";
    case RcHealthCaution:
        return "CAUTION";
    case RcHealthAtRisk:
        return "AT RISK";
    default:
        return "UNKNOWN";
    }
}

/* Count distinct fingerprints among the captures. */
static uint8_t rc_unique(const RcCapture* caps, uint8_t n) {
    uint8_t u = 0;
    for(uint8_t i = 0; i < n; i++) {
        bool seen = false;
        for(uint8_t j = 0; j < i; j++) {
            if(caps[j].fingerprint == caps[i].fingerprint) {
                seen = true;
                break;
            }
        }
        if(!seen) u++;
    }
    return u;
}

void rc_analyze(const RcCapture* caps, uint8_t n, RcVerdict* out) {
    memset(out, 0, sizeof(*out));
    out->presses = n;

    if(n == 0) {
        out->health = RcHealthUnknown;
        strcpy(out->letter, "?");
        strcpy(out->protocol, "No signal");
        out->cls = RcCodeUnknown;
        strcpy(out->headline, "Nothing decoded");
        strcpy(
            out->detail,
            "No remote was decoded on this band." RC_WRAP RC_WRAP
            "- Hold the fob close to the Flipper" RC_WRAP
            "- Check the frequency (315 US /" RC_WRAP "  433.92 EU are most common)" RC_WRAP
            "- If it still fails, switch the" RC_WRAP "  modulation to FM in Settings.");
        out->meter = 0;
        out->unique = 0;
        return;
    }

    /* Representative protocol = the most recent capture (fobs are consistent). */
    const RcCapture* last = &caps[n - 1];
    strncpy(out->protocol, last->protocol, sizeof(out->protocol) - 1);
    out->cls = last->cls;
    out->unique = rc_unique(caps, n);

    if(out->cls == RcCodeDynamic) {
        if(n >= 2 && out->unique == n) {
            out->health = RcHealthHealthy;
            strcpy(out->letter, "A");
            strcpy(out->headline, "Rolling code confirmed");
            snprintf(
                out->detail,
                sizeof(out->detail),
                "%s is a rolling code, and every" RC_WRAP
                "press produced a DIFFERENT parcel" RC_WRAP
                "(%d presses, %d unique codes)." RC_WRAP RC_WRAP
                "A recorded press is useless to a" RC_WRAP
                "replay attacker - the code has" RC_WRAP
                "already rolled forward. This is" RC_WRAP
                "how a healthy remote should behave.",
                out->protocol,
                out->presses,
                out->unique);
            out->meter = 100;
        } else if(n >= 2 && out->unique >= 2) {
            out->health = RcHealthLikely;
            strcpy(out->letter, "B");
            strcpy(out->headline, "Rolling, codes advancing");
            snprintf(
                out->detail,
                sizeof(out->detail),
                "%s is a rolling code and the" RC_WRAP
                "parcel changed across presses" RC_WRAP
                "(%d presses, %d unique codes)." RC_WRAP RC_WRAP
                "Some presses repeated - likely the" RC_WRAP
                "same press captured twice. Press a" RC_WRAP
                "few more times with a short pause" RC_WRAP
                "to see a clean climb.",
                out->protocol,
                out->presses,
                out->unique);
            out->meter = 78;
        } else if(n >= 2 && out->unique == 1) {
            out->health = RcHealthCaution;
            strcpy(out->letter, "C");
            strcpy(out->headline, "Rolling, but code held still");
            snprintf(
                out->detail,
                sizeof(out->detail),
                "%s is a rolling protocol, but the" RC_WRAP
                "SAME parcel came back on all %d" RC_WRAP
                "presses." RC_WRAP RC_WRAP
                "Usually just too-fast presses (the" RC_WRAP
                "fob resends its last frame). Wait" RC_WRAP
                "~1s between presses and retest. If" RC_WRAP
                "it never changes, the fob may be" RC_WRAP
                "faulty or a static clone.",
                out->protocol,
                out->presses);
            out->meter = 40;
        } else {
            /* single press of a dynamic protocol */
            out->health = RcHealthLikely;
            strcpy(out->letter, "B");
            strcpy(out->headline, "Rolling protocol detected");
            snprintf(
                out->detail,
                sizeof(out->detail),
                "%s is a rolling-code protocol." RC_WRAP RC_WRAP
                "Only one press was captured, so the" RC_WRAP
                "roll hasn't been observed yet. Press" RC_WRAP
                "the remote 2-3 more times to confirm" RC_WRAP
                "the code climbs each time.",
                out->protocol);
            out->meter = 68;
        }
    } else if(out->cls == RcCodeStatic) {
        out->health = RcHealthAtRisk;
        strcpy(out->letter, "F");
        strcpy(out->headline, "Fixed code - replayable");
        snprintf(
            out->detail,
            sizeof(out->detail),
            "%s is a STATIC fixed code. The same" RC_WRAP
            "parcel is sent every single press" RC_WRAP
            "(%d presses, %d unique code%s)." RC_WRAP RC_WRAP
            "Anyone who records one press can" RC_WRAP
            "replay it later to trigger your" RC_WRAP
            "remote. Consider upgrading to a" RC_WRAP
            "rolling-code receiver where it" RC_WRAP
            "guards something that matters.",
            out->protocol,
            out->presses,
            out->unique,
            out->unique == 1 ? "" : "s");
        out->meter = 8;
    } else {
        out->health = RcHealthUnknown;
        strcpy(out->letter, "?");
        strcpy(out->headline, "Signal seen, not classified");
        snprintf(
            out->detail,
            sizeof(out->detail),
            "A signal was decoded but its rolling/" RC_WRAP
            "fixed nature couldn't be determined" RC_WRAP
            "(protocol: %s)." RC_WRAP RC_WRAP
            "Try another modulation (AM/FM) or" RC_WRAP
            "frequency in Settings and retest.",
            out->protocol);
        out->meter = 0;
    }
}
