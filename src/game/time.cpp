#include <time.h>
#include <pause.h>
#include <GSgfxVideo.h>
#include <GSthread.h>

static inline f32 getLastFrameSeconds(void)
{
    if (pauseIsPause()) {
        return 0.0f;
    }
    return GSgfxVideoGetLastRenderTime() / GSgfxVideoGetVsyncRate();
}

extern "C" void timeWait(f32 seconds)
{
    f32 elapsed = 0.0f;

    while (elapsed < seconds) {
        GSthreadSwitch();
        elapsed += getLastFrameSeconds();
    }
}

u32 timeGetLastFrameTime(void)
{
    if (pauseIsPause()) {
        return 0;
    }
    return (u32)(GSgfxVideoGetLastRenderTime() + 0.5f);
}

f32 timeGetLastFrameSec(void)
{
    return getLastFrameSeconds();
}
