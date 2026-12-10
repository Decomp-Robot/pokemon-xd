#ifndef APP_EFFECTS_FILTER_H
#define APP_EFFECTS_FILTER_H

#include <GSeffect.h>
#include <dolphin/gx/GXStruct.h>

struct GSfilter;
struct _GSmodel;

enum FilterMode {
    FILTER_MODE_SCREEN_FILTER,
    FILTER_MODE_FLOOR_FILTER,
    FILTER_MODE_MODEL_FILTER
};

class filterEffect : public GSeffect {
public:
    filterEffect()
    {
        mFilter = NULL;
        mMode = FILTER_MODE_SCREEN_FILTER;
        mColor.r = mColor.g = mColor.b = mColor.a = 0;
    }

    filterEffect(bool floorFilter, bool overridePE)
    {
        const u8 defaultModulationChannel = 127;
        const u8 opaqueAlpha = 255;

        mModel = NULL;
        mOverridePE = overridePE;
        mCombineModulation = false;
        mRestoreModulation = false;
        mMode = floorFilter ? FILTER_MODE_FLOOR_FILTER : FILTER_MODE_MODEL_FILTER;
        mColor.r = mColor.g = mColor.b = defaultModulationChannel;
        mColor.a = overridePE ? 0 : opaqueAlpha;
    }

    virtual bool _start();
    virtual void _stop();
    virtual bool _update(f32 delta);
    virtual ~filterEffect();
    void UpdateModulation();
    void InitModulation();
    void StopModulation();

    union {
        GSfilter *mFilter;
        _GSmodel *mModel;
    };
    GScolor mSavedColor;
    bool mOverridePE;
    bool mCombineModulation;
    bool mRestoreModulation;
    u8 mReserved;
    u8 mMode;
    GXColor mColor;
};

#endif
