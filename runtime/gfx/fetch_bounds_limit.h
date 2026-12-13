#ifndef NATIV_FETCH_BOUNDS_LIMIT_H
#define NATIV_FETCH_BOUNDS_LIMIT_H

#include <stdlib.h>
#include <string.h>

static int fetch_bounds_limit(const char *override, const char *pack_default,
                              const char *tab_s7_default, const char *model,
                              const char *backend, const char *device, int custom_driver)
{
    if (override) return atoi(override);
    if (tab_s7_default && !custom_driver && model && !strcmp(model, "SM-T870") &&
        backend && !strcmp(backend, "vulkan") && device && !strcmp(device, "Adreno (TM) 650"))
        return atoi(tab_s7_default);
    return pack_default ? atoi(pack_default) : 384;
}

#endif
