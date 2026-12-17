/* the defaults that differ by platform, where neither a setting nor an environment variable says (C and C++).
 * Android (ANDROID-PERF-01): no anisotropic filtering (16x is costly on phone GPUs) and a FIFO swapchain on Vulkan
 * (mailbox is reported to show frames out of order and to flicker on a Mali when the touch overlay changes the
 * system compositor's path). The settings "anisotropy" / "present_mode" and RECOMP_ANISO / RECOMP_PRESENT_MODE
 * still win. */
#ifndef PLATFORM_DEFAULTS_H
#define PLATFORM_DEFAULTS_H

#ifdef __ANDROID__
#define DEFAULT_ANISOTROPY 1
#define DEFAULT_VULKAN_MAILBOX 0
#else
#define DEFAULT_ANISOTROPY 16
#define DEFAULT_VULKAN_MAILBOX 1
#endif

/* Input defaults are enabled by a title profile in the Android game process. */
#ifdef __ANDROID__
#include <stdlib.h>
#define MOBILE_AIM_DEFAULT (getenv("NATIV_MOBILE_AIM") != NULL)
#else
#define MOBILE_AIM_DEFAULT 0
#endif
#define DEFAULT_RENDER_SCALE 1
#define DEFAULT_FULL_RES_WORLD 1
#define DEFAULT_TOUCH_LOOK MOBILE_AIM_DEFAULT
#define DEFAULT_TOUCH_PANEL_DRAG MOBILE_AIM_DEFAULT
#define DEFAULT_OSB_DPAD (!MOBILE_AIM_DEFAULT)
#define DEFAULT_AIM_TOGGLE MOBILE_AIM_DEFAULT
#define DEFAULT_AIM_LOOK_SCALE 1.0
#define DEFAULT_GYRO_AIM MOBILE_AIM_DEFAULT
#define DEFAULT_GYRO_AIM_SENS (MOBILE_AIM_DEFAULT ? 1.125 : 1.0)
#define DEFAULT_TOUCH_LOOK_RANGE (MOBILE_AIM_DEFAULT ? 1.125 : 1.0)
#define DEFAULT_GYRO_AIM_INVERT_X 0
#define DEFAULT_GYRO_AIM_INVERT_Y 0
#define DEFAULT_GYRO_AIM_TWIST 0

#define DEFAULT_STR_(x) #x
#define DEFAULT_STR(x) DEFAULT_STR_(x)
#define DEFAULT_ANISOTROPY_STR DEFAULT_STR(DEFAULT_ANISOTROPY)

#endif
