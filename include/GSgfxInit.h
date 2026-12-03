#ifndef GSGFXINIT_H
#define GSGFXINIT_H

#include <GSgfxVideo.h>

struct _GSgfxInitParms {
    u8 enableErrorTrap;
    struct VideoSettings {
        u8 xfbCount;
        u16 efbHeight;
        GSgfxVideoMode mode;
    } video;
    u32 pass0FifoSize;
    u32 pass1FifoSize;
    u32 matrixStackCapacity;
};

void GSgfxInit(_GSgfxInitParms* parms);

#endif
