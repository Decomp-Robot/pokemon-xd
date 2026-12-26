#include <GSgfx.h>
#include <dolphin/gx/GXManage.h>

static const int GSGFX_TOKEN_REGISTER_MAX = 4;
static const u16 GSGFX_TOKEN_FRAME_SIZE = 4096;
static const u16 GSGFX_TOKEN_MAXIMUM = 57344;
static const u16 GSGFX_TOKEN_NONE = 0;
static const u16 GSGFX_TOKEN_FIRST = 1;

struct GSgfxTokenRegister {
    u16 mFirst;
    u16 mLast;
    void (*mCallback)(void);
};

GSgfxTokenRegister _tokenRegisterList[GSGFX_TOKEN_REGISTER_MAX];
u16 _tokenCurrent;
u16 _tokenFrameStart;
u16 _tokenFrameEnd;
u16 _tokenLastGPU;
u16 _tokenMaximum;
static u8 _tokenRegisterCount;
void _tokenDrawSyncCallback(u16 token);

static inline bool _tokenIsValid(u16 token)
{
    if (token == GSGFX_TOKEN_NONE || token >= _tokenMaximum) {
        return false;
    }
    return true;
}

static inline bool _tokenNeedsWait(u16 token)
{
    if (token == GSGFX_TOKEN_NONE || token >= _tokenMaximum) {
        return false;
    }
    if (_tokenFrameStart <= _tokenFrameEnd) {
        if (token >= _tokenFrameStart && token <= _tokenFrameEnd) {
            return false;
        }
    } else if (token >= _tokenFrameStart || token <= _tokenFrameEnd) {
        return false;
    }
    return true;
}

static inline bool _tokenClearedBy(u16 token, u16 completed)
{
    if (_tokenFrameEnd > completed) {
        if (token <= completed || token > _tokenFrameEnd) {
            return true;
        }
    } else if (token > _tokenFrameEnd && token <= completed) {
        return true;
    }
    return false;
}

static inline bool _tokenIsCleared(u16 token)
{
    const u16 completedToken = _tokenLastGPU;
    if (_tokenClearedBy(token, completedToken)) {
        return true;
    }
    const u16 drawSync = GXReadDrawSync();
    if (drawSync >= _tokenMaximum) {
        return false;
    }
    if (_tokenClearedBy(token, drawSync)) {
        return true;
    }
    return false;
}

static inline bool _tokenClearedOrInvalid(u16 token)
{
    if (!_tokenIsValid(token)) {
        return true;
    }
    return _tokenIsCleared(token);
}

static inline void _tokenWaitForClear(u16 token)
{
    GSgfxRenderWaitData wait;

    if (_tokenNeedsWait(token)) {
        GSgfxRenderWaitInit(&wait);
        while (!_tokenIsCleared(token)) {
            GSgfxRenderWaitTick(&wait);
        }
        GSgfxRenderWaitExit(&wait);
    }
}

extern "C" void GSgfxTokenWaitForClearAndReset(u16 *token)
{
    if (*token != GSGFX_TOKEN_NONE) {
        _tokenWaitForClear(*token);
        *token = GSGFX_TOKEN_NONE;
    }
}

extern "C" void GSgfxTokenIfClearedReset(u16 *token)
{
    u16 pendingToken = *token;
    if (pendingToken == GSGFX_TOKEN_NONE) {
        return;
    }
    if (_tokenClearedOrInvalid(pendingToken) == true) {
        *token = GSGFX_TOKEN_NONE;
    }
}

extern "C" void GSgfxTokenWaitForClear(u16 token)
{
    _tokenWaitForClear(token);
}

extern "C" bool GSgfxTokenCleared(u16 token)
{
    return _tokenClearedOrInvalid(token);
}

u16 GSgfxTokenMark_Sub(void)
{
    u16 token;

    if (_tokenCurrent == _tokenFrameEnd) {
        return _tokenFrameEnd;
    }
    token = _tokenCurrent;
    GXSetDrawSync(token);
    _tokenCurrent++;
    if (_tokenCurrent >= _tokenMaximum) {
        _tokenCurrent = GSGFX_TOKEN_FIRST;
    }
    return token;
}

void GSgfxTokenMarkFrame(void)
{
    _tokenFrameStart = _tokenCurrent;
    _tokenFrameEnd = _tokenCurrent + GSGFX_TOKEN_FRAME_SIZE;
    if (_tokenFrameEnd >= _tokenMaximum) {
        _tokenFrameEnd -= _tokenMaximum;
    }
}

void GSgfxTokenSetDrawSyncCBFunc(void (*callback)(void (*)(u16)))
{
    if (callback != 0) {
        callback(_tokenDrawSyncCallback);
    }
}

void GSgfxTokenAbortFrame(void)
{
    _tokenLastGPU = _tokenFrameStart;
}

void GSgfxTokenInit(void)
{
    _tokenLastGPU = GSGFX_TOKEN_NONE;
    _tokenCurrent = GSGFX_TOKEN_FIRST;
    _tokenMaximum = GSGFX_TOKEN_MAXIMUM;
    _tokenFrameStart = _tokenCurrent;
    _tokenFrameEnd = _tokenCurrent + GSGFX_TOKEN_FRAME_SIZE;
    for (int i = 0; i < GSGFX_TOKEN_REGISTER_MAX; i++) {
        _tokenRegisterList[i].mCallback = 0;
    }
    _tokenRegisterCount = 0;
    GSgfxGPUSetDrawSyncCallback(_tokenDrawSyncCallback);
}

void _tokenDrawSyncCallback(u16 token)
{
    u8 count = _tokenRegisterCount;
    u8 i;

    for (i = 0; i < count; i++) {
        GSgfxTokenRegister *entry = &_tokenRegisterList[i];
        if (entry->mFirst <= token && entry->mLast >= token) {
            entry->mCallback();
            return;
        }
    }
    _tokenLastGPU = token;
}
