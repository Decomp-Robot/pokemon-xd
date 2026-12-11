#include <types.h>
#include <libc/memory.h>

#include <GSAPI/GSgapp/GSgapp.h>
#include <GSAPI/GSvtr/GSvtr.h>
#include <GSgfx.h>
#include <GSmsg.h>
#include <GSprim.h>
#include <GSres.h>
#include <GSthread.h>

static const u32 GSVTR_GSGAPP_MAX = 4;
static const u32 GSVTR_STATUS_TEXTURE_RES_ID = 0xAB21200;
static const u32 GSVTR_SLOW_STEP_FRAMES = 5;
static const s32 GSVTR_UPDATE_FUNC_PRIORITY = 253;
static const s32 GSVTR_UPDATE_FUNC_USER_DATA = 10;

enum GSvtrThreadGroup {
    GSVTR_HELD_THREAD_GROUP_FIRST = 3817836811UL,
    GSVTR_HELD_THREAD_GROUP_SECOND = 392119074UL
};

enum GSvtrBlockState {
    GSVTR_BLOCK_RUNNING,
    GSVTR_BLOCK_REQUEST,
    GSVTR_BLOCK_HELD,
    GSVTR_BLOCK_RELEASE
};

u32 _vtrGSgappHdlList[GSVTR_GSGAPP_MAX];

static u8 _vtrEnabled;
GSvtrState _vtrState;
GSvtrBlockState _vtrBlockState;
u32 _vtrGSgappCount;
u32 _vtrSlowPlayFrame;
static u8 _vtrInfoDisp;
static u8 _vtrInfoFrame;
GStexture *_vtrTex;
static u8 _vtrRenderPaused;

enum GSvtrOverlayPart { GSVTR_OVERLAY_FRAME, GSVTR_OVERLAY_TEXTURE };

static inline GSgfxColAu8 _vtrOverlayColor(GSvtrOverlayPart part)
{
    const GSgfxColAu8 frame = { 255, 0, 0, 255 };
    const GSgfxColAu8 texture = { 255, 255, 255, 255 };
    return part == GSVTR_OVERLAY_FRAME ? frame : texture;
}

void _vtrTexDispFunc();
void _vtrUpdateFunc(u32 appID, u32 userData);

static inline void _vtrBlockGapps(void)
{
    u32 i;
    u32 *hdl;

    hdl = _vtrGSgappHdlList;
    for (i = 0; i < _vtrGSgappCount; i++, hdl++) {
        if (*hdl != 0) {
            GSgappBlock(*hdl);
        }
    }
}

static inline void _vtrUnblockGapps(void)
{
    u32 i;
    u32 *hdl;

    hdl = _vtrGSgappHdlList;
    for (i = 0; i < _vtrGSgappCount; i++, hdl++) {
        if (*hdl != 0) {
            GSgappUnblock(*hdl);
        }
    }
}

void GSvtrSlowPlay(void)
{
    _vtrState = GSVTR_STATE_SLOW;
    _vtrBlockState = GSVTR_BLOCK_RELEASE;
    _vtrSlowPlayFrame = 0;
}

void GSvtrSingleStep(void)
{
    _vtrState = GSVTR_STATE_SSTEP;
    _vtrBlockState = GSVTR_BLOCK_RELEASE;
}

void GSvtrPlay(void)
{
    _vtrState = GSVTR_STATE_PLAY;
    _vtrBlockState = GSVTR_BLOCK_RELEASE;
}

void GSvtrPause(void)
{
    _vtrState = GSVTR_STATE_PAUSE;
    if (_vtrBlockState == GSVTR_BLOCK_HELD) {
        return;
    }
    _vtrBlockState = GSVTR_BLOCK_REQUEST;
}

u8 GSvtrGetInfoDisp(void)
{
    return _vtrInfoDisp;
}

void GSvtrSetInfoDisp(bool disp, u8 frame)
{
    _vtrInfoDisp = disp;
    _vtrInfoFrame = frame;
}

s32 GSvtrGetState(void)
{
    return _vtrState;
}

u8 GSvtrIsActive(void)
{
    return _vtrEnabled;
}

void GSvtrDisable(void)
{
    _vtrState = GSVTR_STATE_STOP;
    _vtrEnabled = 0;
    _vtrUnblockGapps();
    if (_vtrRenderPaused == 1) {
        GSgfxRenderUnpause();
        _vtrRenderPaused = 0;
    }
}

void GSvtrEnable(void)
{
    _vtrEnabled = 1;
    _vtrState = GSVTR_STATE_PLAY;
    _vtrBlockState = GSVTR_BLOCK_RELEASE;
}

void GSvtrLoadTexture(void)
{
    _vtrTex = (GStexture *)GSresGetResourceAllGroup(GSVTR_STATUS_TEXTURE_RES_ID);
}

s32 GSvtrRegisterGSgapp(s32 hdl)
{
    u32 i;
    u32 *slot;

    if (_vtrGSgappCount + 1 >= GSVTR_GSGAPP_MAX) {
        return 0;
    }
    slot = _vtrGSgappHdlList;
    for (i = 0; i < GSVTR_GSGAPP_MAX; i++, slot++) {
        if (*slot == 0) {
            *slot = hdl;
            _vtrGSgappCount++;
            return 1;
        }
    }
    return 0;
}

void GSvtrInit(void)
{
    s32 hdl;

    _vtrEnabled = 0;
    _vtrState = GSVTR_STATE_STOP;
    _vtrGSgappCount = 0;
    _vtrTex = NULL;
    _vtrInfoDisp = 1;
    memset(_vtrGSgappHdlList, 0, sizeof(_vtrGSgappHdlList));
    hdl = GSgappCreate(GSAPP_STATE_MAIN, GSVTR_UPDATE_FUNC_PRIORITY, GSVTR_UPDATE_FUNC_USER_DATA, _vtrUpdateFunc);
    GSgappSetName(hdl, "GSvtr");
}

void _vtrUpdateFunc(u32 appID, u32 userData)
{
    u8 paused;

    if (_vtrEnabled == 0) {
        return;
    }
    _vtrTexDispFunc();

    switch (_vtrBlockState) {
    case GSVTR_BLOCK_RUNNING:
        paused = 0;
        break;
    case GSVTR_BLOCK_REQUEST:
        _vtrBlockState = GSVTR_BLOCK_HELD;
        _vtrBlockGapps();
        paused = 1;
        break;
    case GSVTR_BLOCK_HELD:
        paused = 1;
        break;
    case GSVTR_BLOCK_RELEASE:
        _vtrBlockState = GSVTR_BLOCK_RUNNING;
        _vtrUnblockGapps();
        paused = 0;
        break;
    }

    if (paused != _vtrRenderPaused) {
        if (paused == 1) {
            GSgfxRenderPause();
        } else {
            GSgfxRenderUnpause();
        }
        _vtrRenderPaused = paused;
    }

    switch (_vtrState) {
    case GSVTR_STATE_PAUSE:
    case GSVTR_STATE_PLAY:
        break;
    case GSVTR_STATE_SSTEP:
        if (_vtrBlockState != GSVTR_BLOCK_HELD) {
            _vtrBlockState = GSVTR_BLOCK_REQUEST;
        }
        break;
    case GSVTR_STATE_SLOW:
        _vtrBlockState = (_vtrBlockState == GSVTR_BLOCK_RUNNING) ? GSVTR_BLOCK_REQUEST : GSVTR_BLOCK_HELD;
        if (++_vtrSlowPlayFrame >= GSVTR_SLOW_STEP_FRAMES) {
            _vtrBlockState = GSVTR_BLOCK_RELEASE;
            _vtrSlowPlayFrame = 0;
        }
        break;
    }

    if (_vtrBlockState == GSVTR_BLOCK_HELD) {
        GSthreadExecuteGroup(GSVTR_HELD_THREAD_GROUP_FIRST);
        GSthreadExecuteGroup(GSVTR_HELD_THREAD_GROUP_SECOND);
    }
}

static inline void _vtrPrintPaused(GSgfxLayerID layerID, s32 x, s32 y, u32 color)
{
    GSprint(layerID, x, y, color, "Pause");
}

void _vtrTexDispFunc(void)
{
    const f32 frameLeft = 6.0f;
    const f32 frameTop = 24.0f;
    const f32 frameRight = 634.0f;
    const f32 frameBottom = 68.0f;
    const f32 textureInsetX = 6.0f;
    const f32 textureInsetY = 4.0f;
    const s32 statusTextX = 560;
    const s32 statusTextY = 44;
    const u32 opaqueWhiteChannel = 255;
    const u32 statusTextColor = (opaqueWhiteChannel << 24) | (opaqueWhiteChannel << 16) |
                                (opaqueWhiteChannel << 8) | opaqueWhiteChannel;
    const GSgfxColAu8 &frameColor = _vtrOverlayColor(GSVTR_OVERLAY_FRAME);
    const GSgfxColAu8 &texColor = _vtrOverlayColor(GSVTR_OVERLAY_TEXTURE);
    GSgfxLayer *layer;

    if (_vtrEnabled == 0 || _vtrInfoDisp == 0) {
        return;
    }
    if (_vtrTex == NULL) {
        return;
    }
    layer = GSgfxLayerFindByID(GSGFX_LAYER_MENU);
    if (layer == NULL) {
        return;
    }
    GSprimSetup2DRender(layer);
    layer->blendMode(GSGFX_BLEND_BLEND, GSGFX_BLEND_ONE, GSGFX_BLEND_ZERO, true);
    if (_vtrInfoFrame != 0) {
        GSprimDraw2DQuad(frameColor, frameLeft, frameTop, frameRight, frameBottom);
    }
    GSprimDraw2DTexQuad(frameLeft + textureInsetX, frameTop + textureInsetY, frameRight - textureInsetX,
                      frameBottom - textureInsetY, _vtrTex, texColor);

    switch (_vtrState) {
    case GSVTR_STATE_STOP:
        GSprint(layer->mLayerID, statusTextX, statusTextY, statusTextColor, "???");
        break;
    case GSVTR_STATE_PAUSE:
        _vtrPrintPaused(layer->mLayerID, statusTextX, statusTextY, statusTextColor);
        break;
    case GSVTR_STATE_PLAY:
        GSprint(layer->mLayerID, statusTextX, statusTextY, statusTextColor, "Play");
        break;
    case GSVTR_STATE_SSTEP:
        switch (_vtrBlockState) {
        case GSVTR_BLOCK_RUNNING:
        case GSVTR_BLOCK_REQUEST:
            GSprint(layer->mLayerID, statusTextX, statusTextY, statusTextColor, "SStep");
            break;
        case GSVTR_BLOCK_HELD:
        case GSVTR_BLOCK_RELEASE:
            _vtrPrintPaused(layer->mLayerID, statusTextX, statusTextY, statusTextColor);
            break;
        }
        break;
    case GSVTR_STATE_SLOW:
        GSprint(layer->mLayerID, statusTextX, statusTextY, statusTextColor, "Slow");
        break;
    }
}
