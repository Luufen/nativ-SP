/* Host test of the Android layout. No SDL or device required. */
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#define __ANDROID__ 1
#include "touch_controls.h"

int main(void) {
#ifdef _WIN32
    _putenv_s("NATIV_MOBILE_ARC", "1");
#else
    setenv("NATIV_MOBILE_ARC", "1", 1);
#endif
    int widths[] = {1280, 1920, 2400, 3200};
    for (int i = 0; i < 4; ++i) {
        float w = widths[i], h = i == 0 ? 720 : i == 3 ? 1440 : 1080;
        OsbLayout old, layout;
        osb_layout(&old, w, h, 1, 1);
        osb_layout_ex(&layout, w, h, 1, 1, 0);
        assert(layout.c[OSB_TRIANGLE].x == old.c[OSB_TRIANGLE].x);
        osb_layout_ex(&layout, w, h, 1, 1, (1u << OSB_RSTICK) | (1u << OSB_MENU) | (1u << OSB_DPAD));
        assert(layout.c[OSB_MENU].w == 0 && layout.c[OSB_RSTICK].w == 0);
        assert(osb_hit(&layout, w/2, layout.c[OSB_SELECT].y + layout.unit*0.4f) == -1);
        assert(layout.c[OSB_TRIANGLE].w > old.c[OSB_TRIANGLE].w);
        for (int k = OSB_TRIANGLE; k <= OSB_SQUARE; ++k) {
            OsbCtrl c = layout.c[k];
            assert(c.x > 0 && c.x+c.w < w && c.y > 0 && c.y+c.h < h);
            assert(osb_hit(&layout, c.x+c.w/2, c.y+c.h/2) == k);
            assert(osb_hit(&layout, w-1, c.y+c.h/2) == -1);
        }
    }
    puts("4 layouts passed");
}
