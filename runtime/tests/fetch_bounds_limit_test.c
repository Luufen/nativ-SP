#include "../gfx/fetch_bounds_limit.h"
#include <stdio.h>

static int failed;
#define CHECK(actual, expected) do { \
    int value = (actual); \
    if (value != (expected)) { fprintf(stderr, "line %d: expected %d, got %d\n", __LINE__, (expected), value); failed++; } \
} while (0)

int main(void)
{
    CHECK(fetch_bounds_limit(NULL, "24", "384", "SM-T870", "vulkan", "Adreno (TM) 650", 0), 384);
    CHECK(fetch_bounds_limit(NULL, "24", "384", "SM-T875", "vulkan", "Adreno (TM) 650", 0), 24);
    CHECK(fetch_bounds_limit(NULL, "24", "384", "SM-T870", "vulkan", "Turnip Adreno (TM) 650", 0), 24);
    CHECK(fetch_bounds_limit(NULL, "24", "384", "SM-T870", "vulkan", "Adreno (TM) 650", 1), 24);
    CHECK(fetch_bounds_limit(NULL, "24", "384", "SM-T870", "metal", "Adreno (TM) 650", 0), 24);
    CHECK(fetch_bounds_limit(NULL, "24", "384", NULL, "vulkan", "Adreno (TM) 650", 0), 24);
    CHECK(fetch_bounds_limit(NULL, "24", NULL, "SM-T870", "vulkan", "Adreno (TM) 650", 0), 24);
    CHECK(fetch_bounds_limit("0", "24", "384", "SM-T870", "vulkan", "Adreno (TM) 650", 0), 0);
    CHECK(fetch_bounds_limit("128", "24", "384", "SM-T870", "vulkan", "Adreno (TM) 650", 0), 128);
    CHECK(fetch_bounds_limit(NULL, NULL, NULL, NULL, NULL, NULL, 0), 384);
    printf("fetch_bounds_limit_test: 10 cases, %d failed\n", failed);
    return failed != 0;
}
