#ifndef NATIV_VK_PASS_TIME_H
#define NATIV_VK_PASS_TIME_H

/* Private SDL Vulkan bridge. The caller records marks outside render passes.
 * Completion runs under SDL's submit lock, after its existing fence signals.
 * A null ticks pointer means the command buffer did not yield a sample. */
#define NATIV_VK_PASS_TIME_PROPERTY "nativ.gpu.vulkan.pass_time.v1"
#define NATIV_VK_PASS_TIME_MAX_MARKS 4096

typedef void (*NativVkPassTimeDone)(void *userdata, const Uint64 *ticks,
                                   const Uint32 *tags, Uint32 count,
                                   Uint32 valid_bits, float period_ns);
typedef struct {
    bool (*begin)(SDL_GPUCommandBuffer *cmd, Uint32 capacity,
                  NativVkPassTimeDone done, void *userdata);
    void (*mark)(SDL_GPUCommandBuffer *cmd, Uint32 tag);
} NativVkPassTime;

#endif
