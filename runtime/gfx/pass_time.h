#ifndef NATIV_PASS_TIME_H
#define NATIV_PASS_TIME_H

#include <stdint.h>

typedef enum {
    PT_START,
    PT_SCENE,
    PT_VIEW,
    PT_MOTION,
    PT_FRAGCOLOR,
    PT_UPLOAD,
    PT_GAP,
    PT_FRAGCOLOR_GAP,
    PT_BUCKETS
} PassTimeKind;

typedef struct {
    double ns[PT_BUCKETS];
    unsigned count[PT_BUCKETS];
} PassTimeTotal;

/* Markers alternate start/end. Charge the interval between pairs to gaps
 * within this command buffer, and distinguish gaps adjacent to a fetch. */
static int pt_accumulate(PassTimeTotal *total, const uint64_t *ticks,
                         const uint32_t *tags, unsigned count,
                         unsigned bits, double period_ns)
{
    if (!ticks || !count || count % 2 || !bits || bits > 64 || !(period_ns > 0))
        return 0;
    uint64_t mask = UINT64_MAX >> (64 - bits);
    PassTimeTotal batch = {0};
    for (unsigned i = 1; i < count; i += 2) {
        unsigned kind = tags[i];
        if (tags[i - 1] != PT_START || kind <= PT_START || kind >= PT_GAP)
            return 0;
        uint64_t dt = (ticks[i] - ticks[i - 1]) & mask;
        if (dt > (mask >> 1)) return 0;
        batch.ns[kind] += dt * period_ns;
        batch.count[kind]++;
        if (i > 1) {
            unsigned gap = (kind == PT_FRAGCOLOR || tags[i - 2] == PT_FRAGCOLOR)
                ? PT_FRAGCOLOR_GAP : PT_GAP;
            dt = (ticks[i - 1] - ticks[i - 2]) & mask;
            if (dt > (mask >> 1)) return 0;
            batch.ns[gap] += dt * period_ns;
            batch.count[gap]++;
        }
    }
    for (unsigned i = PT_SCENE; i < PT_BUCKETS; i++) {
        total->ns[i] += batch.ns[i];
        total->count[i] += batch.count[i];
    }
    return 1;
}

#endif
