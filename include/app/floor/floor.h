#ifndef APP_FLOOR_H
#define APP_FLOOR_H

#include <floor.h>

#ifdef __cplusplus
#include <GSvec.h>

struct FLOOR_CHANGE_INFO {
    unsigned long prevFloorID;
    unsigned long nextFloorID;
    bool usePosIndex;
    unsigned long nextPosIndex;
    GSvec entryPosition;
    GSvec entryRotation;
    int fadeInScript;
    int fadeOutScript;
    bool fadeInPending;
    unsigned char unknown[27];
    unsigned long returnFloorID;
    unsigned long returnPrevFloorID;
    unsigned char returnPosIndex;
    bool hasReturnPoint;
    unsigned char continueMode;
    unsigned char displayScriptInfo;
    unsigned long lightResource;
    long lightCount;
    unsigned char humanCollision;
    bool restoreBGM;
    bool restoreEnvironmentSound;
};

extern FLOOR_CHANGE_INFO _floorChangeInfo;
extern unsigned long _hModuleFloorScript;
#endif

#endif
