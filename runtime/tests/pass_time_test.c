#include "../gfx/pass_time.h"
#include <stdio.h>

static unsigned checks, failed;
#define CHECK(x) do { checks++; if (!(x)) { failed++; fprintf(stderr, "line %d: %s\n", __LINE__, #x); } } while (0)

int main(void)
{
    PassTimeTotal total = {0};
    const uint64_t ticks[] = {245, 250, 254, 3, 4, 10, 13, 20};
    const uint32_t tags[] = {PT_START, PT_SCENE, PT_START, PT_FRAGCOLOR,
                             PT_START, PT_VIEW, PT_START, PT_SCENE};
    CHECK(pt_accumulate(&total, ticks, tags, 8, 8, 2.0));
    CHECK(total.ns[PT_SCENE] == 24 && total.count[PT_SCENE] == 2);
    CHECK(total.ns[PT_FRAGCOLOR] == 10 && total.count[PT_FRAGCOLOR] == 1);
    CHECK(total.ns[PT_VIEW] == 12 && total.count[PT_VIEW] == 1);
    CHECK(total.ns[PT_FRAGCOLOR_GAP] == 10 && total.count[PT_FRAGCOLOR_GAP] == 2);
    CHECK(total.ns[PT_GAP] == 6 && total.count[PT_GAP] == 1);
    CHECK(pt_accumulate(&total, ticks, tags, 2, 64, 0.5));
    CHECK(total.ns[PT_SCENE] == 26.5 && total.count[PT_SCENE] == 3);
    CHECK(!pt_accumulate(&total, ticks, tags, 3, 8, 1.0));
    CHECK(!pt_accumulate(&total, ticks, tags, 2, 0, 1.0));
    CHECK(!pt_accumulate(&total, NULL, tags, 2, 8, 1.0));
    CHECK(!pt_accumulate(&total, ticks, tags, 8, 64, 1.0));
    CHECK(total.ns[PT_SCENE] == 26.5 && total.count[PT_SCENE] == 3);
    printf("pass_time_test: %u checks, %u failed\n", checks, failed);
    return failed != 0;
}
