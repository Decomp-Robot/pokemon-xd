#include <winSprite.h>
#include <winSeq.h>
#include <menuDataBios.h>
#include <menuItemBios.h>
#include <menuSpriteBios.h>
#include <time.h>
#include <math.h>
#include <string.h>
#include <GSgfx.h>
#include <GSres.h>
#include <GSmsg.h>
#include <flashsystem.h>
#include <GSmath.h>
#include <GSmem.h>
#include <GSlog.h>
#include <dbgMenu.h>
#include <menuSub.h>
#include <menu.h>
#include <floor.h>

#define ABS(x) ((x) < 0 ? -(x) : (x))

static tagSPRITE_WORK *_spriteWork;

#define WIN_SPRITE_WORK_MAX 500
#define WIN_SEQ_MAX_FRAME_STEPS 2
#define SEQ_WORK_FLAG_DISP 2

static const u8 SPRITE_OUTLINE_WIDTH = 6;

void _winSeqMoveSprite(s32 menuID, tagSPRITE_WORK *sprite);
void _winSeqMoveMenu(tagWINDOW_WORK *window);
void _winSeqMoveSub(SEQ_WORK_COMMON *common, tagSEQ_WORK *seq);
void _spriteSetAlphaMode(GSgfxLayer *layer, u8 mode);

GSgfxLayerID winSpriteGetLayerID(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    MenuData *menuData = menuDataBiosGetPtr(window->mMenuID);
    GSgfxLayerID layerID;

    if (window->mLayerID == dbgMenuGetLayerID()) {
        layerID = dbgMenuGetLayerID();
    } else if (menuData->mItemTable == MENU_ITEM_TABLE_DEBUG) {
        layerID = dbgMenuGetLayerID();
        if (window->mLayerID != layerID) {
            window->mLayerID = layerID;
        }
    } else if (sprite->mUseFloorMenuLayer == 0) {
        layerID = GSGFX_LAYER_MENU;
    } else {
        layerID = floorGetMenuLayerID();
    }
    return layerID;
}

void winSpriteInit(void)
{
    _spriteWork = (tagSPRITE_WORK *)GSmemAlloc(WIN_SPRITE_WORK_MAX * sizeof(tagSPRITE_WORK));
    if (_spriteWork != NULL) {
        memset(_spriteWork, 0, WIN_SPRITE_WORK_MAX * sizeof(tagSPRITE_WORK));
    }
}

tagSPRITE_WORK *winSpriteAdd(tagSPRITE_WORK **list)
{
    if (list == NULL) {
        return NULL;
    }

    tagSPRITE_WORK *work = _spriteWork;
    for (int i = 0; i < WIN_SPRITE_WORK_MAX; i++, work++) {
        if (work->mFlags == 0) {
            memset(work, 0, sizeof(tagSPRITE_WORK));
            work->mFlags = SPRITE_FLAG_INUSE | SPRITE_FLAG_DISP | SPRITE_FLAG_INITIALIZED;
            work->mScaleX = 1.0f;
            work->mScaleY = 1.0f;
            work->mColor = WINDOW_COLOR_WHITE;
            tagSPRITE_WORK **tail = list;
            while (*tail != NULL) {
                tail = &(*tail)->mNext;
            }
            *tail = work;
            return work;
        }
    }

    GSlogWrite("Error!! winSpriteAdd() [スプライトワーク不足]\n");
    return NULL;
}

void winSpriteRelease(tagSPRITE_WORK **list)
{
    if (list == NULL) {
        return;
    }
    tagSPRITE_WORK **node = list;
    while (*node != NULL) {
        (*node)->mFlags = 0;
        node = &(*node)->mNext;
    }
    *list = NULL;
}

void winSpriteSetDisp(tagSPRITE_WORK *sprite, bool visible)
{
    if (sprite == NULL) {
        return;
    }
    if (visible) {
        sprite->mFlags |= SPRITE_FLAG_DISP;
    } else {
        sprite->mFlags &= ~SPRITE_FLAG_DISP;
    }
}

u8 winSpriteGetDisp(tagSPRITE_WORK *sprite)
{
    if (sprite == NULL) {
        return 0;
    }
    return (sprite->mFlags & SPRITE_FLAG_DISP) != 0;
}

void _spriteSetAlphaMode(GSgfxLayer *layer, u8 mode)
{
    switch (mode) {
    case MENU_SPRITE_ALPHA_BLEND:
        layer->alphaCompare(false, GSGFX_A_COMPARE_ALWAYS, 0, GSGFX_ALPHA_AND,
                            GSGFX_A_COMPARE_ALWAYS, 0);
        layer->blendMode(GSGFX_BLEND_BLEND, GSGFX_BLEND_SRC_ALPHA,
                         GSGFX_BLEND_INV_SRC_ALPHA, true);
        break;
    case MENU_SPRITE_ALPHA_TEST:
        layer->alphaCompare(true, GSGFX_A_COMPARE_GREATER, 0, GSGFX_ALPHA_OR,
                            GSGFX_A_COMPARE_NEVER, 0);
        layer->blendMode(GSGFX_BLEND_BLEND, GSGFX_BLEND_SRC_COLOR,
                         GSGFX_BLEND_ZERO, true);
        break;
    case MENU_SPRITE_ALPHA_ADDITIVE:
        layer->alphaCompare(false, GSGFX_A_COMPARE_ALWAYS, 0, GSGFX_ALPHA_AND,
                            GSGFX_A_COMPARE_ALWAYS, 0);
        layer->blendMode(GSGFX_BLEND_BLEND, GSGFX_BLEND_SRC_ALPHA,
                         GSGFX_BLEND_ONE, true);
        break;
    }
}

void winAnimeCursor(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    menuBiosGetCursorSize(window);
    if (window->mPreviousCursor.y != window->mCursor.y) {
        winSetSequence(&sprite->mSeq, MENU_SEQ_CURSOR_FOLLOW);
    }
    if (window->mState == WINDOW_STATE_CLOSING) {
        winSetSequence(&sprite->mSeq, WINDOW_SEQUENCE_NONE);
    }
}

static inline void spriteVertex2s16(s16 x, s16 y)
{
    GSgfxFifo.s16 = x;
    GSgfxFifo.s16 = y;
}

void winSpriteDraw(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    u8 red, green, blue, alpha;
    u32 color;
    GSgfxLayer *layer;
    GSgfxLayerID layerID;

    GSgfxLayerFindByID(window->mLayerID);
    layerID = winSpriteGetLayerID(window, sprite);
    layer = GSgfxLayerFindByID(layerID);
    _spriteSetAlphaMode(layer, sprite->mAlphaMode);

    if (sprite->mTypeFlags & SPRITE_TYPE_HOOK) {
        spriteSetOffset(layerID, window->mScrollX + sprite->mX,
                        window->mScrollY + sprite->mY);
        spriteSetEnv(layerID);
        ((void (*)(tagWINDOW_WORK *, tagSPRITE_WORK *))sprite->mHookFunction)(window, sprite);
        spriteSetOffset(layerID, window->mScrollX, window->mScrollY);
        spriteSetEnv(layerID);
        _spriteSetAlphaMode(layer, sprite->mAlphaMode);
    } else {
        spriteSetEnv(layerID);
    }

    if (winSpriteGetDisp(sprite) == 0) {
        return;
    }

    red = sprite->mRgba.mRed * window->mRgba.mColorR / RGBA8_CHANNEL_MAX;
    green = sprite->mRgba.mGreen * window->mRgba.mColorG / RGBA8_CHANNEL_MAX;
    blue = sprite->mRgba.mBlue * window->mRgba.mColorB / RGBA8_CHANNEL_MAX;
    alpha = sprite->mRgba.mAlpha * window->mRgba.mColorA / RGBA8_CHANNEL_MAX;
    color = ((u32)red << 24) | ((u32)green << 16) | ((u32)blue << 8) | alpha;

    if (alpha == 0) {
        return;
    }

    if (sprite->mTypeFlags & SPRITE_TYPE_TEXTURE) {
        tagMENU_ITEM_DATA *item = menuItemBiosGetPtr(window->mMenuID, sprite->mItemID);
        menuSpriteBiosGetPtr(item->mSpriteID);
        winSpriteDrawTexture(window, sprite);
    }

    if (sprite->mTypeFlags & SPRITE_TYPE_PRIMITIVE) {
        switch (sprite->mDrawID) {
        case SPRITE_DRAW_TRIANGLE:
            layer->mPrimitiveType = GSGFX_PRIM_TRIANGLES;
            layer->setRenderStateAndSelect(
                GSgfxVFBuildTemp(GX_POS_XY, GX_S16, 0, 0, 1, GX_RGBA8, 0, 0, 0));
            layer->beginSurface(3);
            spriteVertex2s16(sprite->mX, sprite->mY);
            GSgfxFifo.u8 = red;
            GSgfxFifo.u8 = green;
            GSgfxFifo.u8 = blue;
            GSgfxFifo.u8 = alpha;
            spriteVertex2s16(sprite->mX + sprite->mSpriteX, sprite->mY + sprite->mSpriteY);
            GSgfxFifo.u8 = red;
            GSgfxFifo.u8 = green;
            GSgfxFifo.u8 = blue;
            GSgfxFifo.u8 = alpha;
            spriteVertex2s16(sprite->mX + sprite->mWidth, sprite->mY + sprite->mHeight);
            GSgfxFifo.u8 = red;
            GSgfxFifo.u8 = green;
            GSgfxFifo.u8 = blue;
            GSgfxFifo.u8 = alpha;
            layer->endSurface();
            break;
        case SPRITE_DRAW_SIMPLE_WINDOW:
            menuSubDrawSimpleWindow(layer->mLayerID, sprite->mX, sprite->mY,
                                    sprite->mWidth, sprite->mHeight);
            break;
        case SPRITE_DRAW_NORMAL_WINDOW:
            menuSubDrawNormalWindow2(layer->mLayerID, sprite->mX, sprite->mY,
                                     sprite->mWidth, sprite->mHeight, alpha);
            break;
        case SPRITE_DRAW_MESSAGE_WINDOW:
            menuSubDrawMsgWindow2(layer->mLayerID, sprite->mX, sprite->mY,
                                  sprite->mWidth, sprite->mHeight, alpha, 1);
            break;
        case SPRITE_DRAW_CURSOR_BACK: {
            tagMENU_ITEM_DATA *item = menuItemBiosGetPtr(window->mMenuID, sprite->mItemID);
            tagWINDOW_WORK *activeWindow = windowSearchID(windowGetActiveID());

            if (item->mSpriteID == TOOL_SPRITE_CURSOR_BACK_PRIMITIVE) {
                if (window == activeWindow) {
                    menuSubDrawCursorBack(layer->mLayerID, sprite->mX, sprite->mY,
                                          item->mWidth, item->mHeight, alpha,
                                          MENU_SUB_CURSOR_BACK_STYLE_PLAIN);
                } else {
                    menuSubDrawCursorBackAnimeOnOff(layer->mLayerID, sprite->mX,
                                                    sprite->mY, item->mWidth,
                                                    item->mHeight, alpha,
                                                    MENU_SUB_CURSOR_BACK_STYLE_PLAIN, false);
                }
            } else {
                menuSubDrawCursorBackAnimeOnOff(layer->mLayerID, sprite->mX, sprite->mY,
                                                item->mWidth, item->mHeight, alpha,
                                                MENU_SUB_CURSOR_BACK_STYLE_PLAIN, false);
            }
            break;
        }
        case SPRITE_DRAW_CURSOR_BACK_ALT: {
            tagMENU_ITEM_DATA *item = menuItemBiosGetPtr(window->mMenuID, sprite->mItemID);
            tagWINDOW_WORK *activeWindow = windowSearchID(windowGetActiveID());

            if (item->mSpriteID == TOOL_SPRITE_CURSOR_BACK_VARIANT_PRIMITIVE) {
                if (window == activeWindow) {
                    menuSubDrawCursorBack(layer->mLayerID, sprite->mX, sprite->mY,
                                          item->mWidth, item->mHeight, alpha,
                                          MENU_SUB_CURSOR_BACK_STYLE_VARIANT);
                } else {
                    menuSubDrawCursorBackAnimeOnOff(layer->mLayerID, sprite->mX,
                                                    sprite->mY, item->mWidth,
                                                    item->mHeight, alpha,
                                                    MENU_SUB_CURSOR_BACK_STYLE_VARIANT, false);
                }
            } else {
                menuSubDrawCursorBackAnimeOnOff(layer->mLayerID, sprite->mX, sprite->mY,
                                                item->mWidth, item->mHeight, alpha,
                                                MENU_SUB_CURSOR_BACK_STYLE_VARIANT, false);
            }
            break;
        }
        case SPRITE_DRAW_TRIANGLE_STRIP: {
            red = (u16)sprite->mSpriteX * red / RGBA8_CHANNEL_MAX;
            green = (u16)sprite->mSpriteY * green / RGBA8_CHANNEL_MAX;
            blue = (u16)sprite->mTextureWidth * blue / RGBA8_CHANNEL_MAX;

            layer->mPrimitiveType = GS_GFX_PRIM_TRIANGLE_STRIP;
            layer->setRenderStateAndSelect(
                GSgfxVFBuildTemp(GX_POS_XY, GX_S16, 0, 0, 1, GX_RGBA8, 0, 0, 0));
            layer->beginSurface(4);
            spriteVertex2s16(sprite->mX, sprite->mY);
            GSgfxFifo.u8 = red;
            GSgfxFifo.u8 = green;
            GSgfxFifo.u8 = blue;
            GSgfxFifo.u8 = alpha;
            spriteVertex2s16(sprite->mX + sprite->mWidth, sprite->mY);
            GSgfxFifo.u8 = red;
            GSgfxFifo.u8 = green;
            GSgfxFifo.u8 = blue;
            GSgfxFifo.u8 = alpha;
            spriteVertex2s16(sprite->mX, sprite->mY + sprite->mHeight);
            GSgfxFifo.u8 = red;
            GSgfxFifo.u8 = green;
            GSgfxFifo.u8 = blue;
            GSgfxFifo.u8 = alpha;
            spriteVertex2s16(sprite->mX + sprite->mWidth, sprite->mY + sprite->mHeight);
            GSgfxFifo.u8 = red;
            GSgfxFifo.u8 = green;
            GSgfxFifo.u8 = blue;
            GSgfxFifo.u8 = alpha;
            layer->endSurface();
            break;
        }
        case SPRITE_DRAW_LINE_STRIP: {
            red = (u16)sprite->mSpriteX * red / RGBA8_CHANNEL_MAX;
            green = (u16)sprite->mSpriteY * green / RGBA8_CHANNEL_MAX;
            blue = (u16)sprite->mTextureWidth * blue / RGBA8_CHANNEL_MAX;

            layer->lineWidth(SPRITE_OUTLINE_WIDTH, GX_TO_ZERO);
            layer->mPrimitiveType = GSGFX_PRIM_LINE_STRIP;
            layer->setRenderStateAndSelect(
                GSgfxVFBuildTemp(GX_POS_XY, GX_S16, 0, 0, 1, GX_RGBA8, 0, 0, 0));
            layer->beginSurface(5);
            spriteVertex2s16(sprite->mX, sprite->mY);
            GSgfxFifo.u8 = red;
            GSgfxFifo.u8 = green;
            GSgfxFifo.u8 = blue;
            GSgfxFifo.u8 = alpha;
            spriteVertex2s16(sprite->mX + sprite->mWidth, sprite->mY);
            GSgfxFifo.u8 = red;
            GSgfxFifo.u8 = green;
            GSgfxFifo.u8 = blue;
            GSgfxFifo.u8 = alpha;
            spriteVertex2s16(sprite->mX + sprite->mWidth, sprite->mY + sprite->mHeight);
            GSgfxFifo.u8 = red;
            GSgfxFifo.u8 = green;
            GSgfxFifo.u8 = blue;
            GSgfxFifo.u8 = alpha;
            spriteVertex2s16(sprite->mX, sprite->mY + sprite->mHeight);
            GSgfxFifo.u8 = red;
            GSgfxFifo.u8 = green;
            GSgfxFifo.u8 = blue;
            GSgfxFifo.u8 = alpha;
            spriteVertex2s16(sprite->mX, sprite->mY);
            GSgfxFifo.u8 = red;
            GSgfxFifo.u8 = green;
            GSgfxFifo.u8 = blue;
            GSgfxFifo.u8 = alpha;
            layer->endSurface();
            break;
        }
        case SPRITE_DRAW_LINES: {
            red = (u16)sprite->mSpriteX * red / RGBA8_CHANNEL_MAX;
            green = (u16)sprite->mSpriteY * green / RGBA8_CHANNEL_MAX;
            blue = (u16)sprite->mTextureWidth * blue / RGBA8_CHANNEL_MAX;

            layer->lineWidth(SPRITE_OUTLINE_WIDTH, GX_TO_ZERO);
            layer->mPrimitiveType = GSGFX_PRIM_LINES;
            layer->setRenderStateAndSelect(
                GSgfxVFBuildTemp(GX_POS_XY, GX_S16, 0, 0, 1, GX_RGBA8, 0, 0, 0));
            layer->beginSurface(2);
            spriteVertex2s16(sprite->mX, sprite->mY);
            GSgfxFifo.u8 = red;
            GSgfxFifo.u8 = green;
            GSgfxFifo.u8 = blue;
            GSgfxFifo.u8 = alpha;
            spriteVertex2s16(sprite->mWidth, sprite->mHeight);
            GSgfxFifo.u8 = red;
            GSgfxFifo.u8 = green;
            GSgfxFifo.u8 = blue;
            GSgfxFifo.u8 = alpha;
            layer->endSurface();
            break;
        }
        }
    }

    if (sprite->mMsgID != 0) {
        GSmsgPrintRect(layerID, sprite->mX, sprite->mY, sprite->mWidth,
                       sprite->mHeight, color, sprite->mMsgID);
    }
    if (sprite->mTypeFlags & SPRITE_TYPE_FLASH) {
        menuSpriteBiosGetValPtr(menuSpriteBiosGetPtr(sprite->mSpriteValue));
        FlashSystemPlay(sprite->mDrawID);
        FlashSystemDraw(sprite->mDrawID, window, sprite);
    }
}

void winSpriteDrawTexture(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite)
{
    static GSvec2 xy[4];
    static GSvec2 st[4];
    static GSvec2 cxy;

    GSgfxLayer *layer = GSgfxLayerFindByID(winSpriteGetLayerID(window, sprite));
    u8 red = sprite->mRgba.mRed * window->mRgba.mColorR / RGBA8_CHANNEL_MAX;
    u8 green = sprite->mRgba.mGreen * window->mRgba.mColorG / RGBA8_CHANNEL_MAX;
    u8 blue = sprite->mRgba.mBlue * window->mRgba.mColorB / RGBA8_CHANNEL_MAX;
    u8 alpha = sprite->mRgba.mAlpha * window->mRgba.mColorA / RGBA8_CHANNEL_MAX;
    GStexture *texture = (GStexture *)GSresGetResourceAllGroup(sprite->mSpriteValue);
    s16 x;
    s16 y;
    s16 width;
    s16 height;

    if (texture != NULL) {
        layer->texSelect(0, texture);

        switch (sprite->mAlignMode) {
        case SPRITE_ALIGN_MODE_TOP_LEFT:
        default:
            if (sprite->mTextureWidth != ABS(sprite->mWidth)) {
                if (sprite->mTextureWidth < 0) {
                    x = sprite->mSpriteX;
                    width = ABS(sprite->mTextureWidth);
                } else {
                    x = sprite->mSpriteX + 1;
                    width = sprite->mTextureWidth - 2;
                }
                if (width < 0) {
                    width = 0;
                }
            } else {
                x = sprite->mSpriteX;
                width = sprite->mTextureWidth;
            }
            if (sprite->mTextureHeight != ABS(sprite->mHeight)) {
                if (sprite->mTextureHeight < 0) {
                    y = sprite->mSpriteY;
                    height = ABS(sprite->mTextureHeight);
                } else {
                    y = sprite->mSpriteY + 1;
                    height = sprite->mTextureHeight - 2;
                }
                if (height < 0) {
                    height = 0;
                }
            } else {
                y = sprite->mSpriteY;
                height = sprite->mTextureHeight;
            }
            break;
        case SPRITE_ALIGN_MODE_CENTER:
        case SPRITE_ALIGN_MODE_BOTTOM_LEFT:
        case SPRITE_ALIGN_MODE_BOTTOM_RIGHT:
            x = sprite->mSpriteX;
            width = sprite->mTextureWidth;
            y = sprite->mSpriteY;
            height = sprite->mTextureHeight;
            break;
        }

        st[0].x = st[1].x = (f32)x / GStextureGetXsize(texture);
        st[2].x = st[3].x = (f32)(x + width) / GStextureGetXsize(texture);
        st[0].y = st[3].y = (f32)(y + height) / GStextureGetYsize(texture);
        st[1].y = st[2].y = (f32)y / GStextureGetYsize(texture);
    } else {
        st[0].x = st[1].x = 0.0f;
        st[2].x = st[3].x = 1.0f;
        st[0].y = st[3].y = 1.0f;
        st[1].y = st[2].y = 0.0f;
    }

    switch (sprite->mAlignMode) {
    case SPRITE_ALIGN_MODE_TOP_LEFT:
    default:
        x = sprite->mX;
        y = sprite->mY;
        width = ABS(sprite->mWidth);
        height = ABS(sprite->mHeight);
        break;
    case SPRITE_ALIGN_MODE_CENTER:
        x = sprite->mX + (ABS(sprite->mWidth) - sprite->mTextureWidth) / 2;
        y = sprite->mY + (ABS(sprite->mHeight) - sprite->mTextureHeight) / 2;
        break;
    case SPRITE_ALIGN_MODE_BOTTOM_LEFT:
        x = sprite->mX;
        y = sprite->mY + (ABS(sprite->mHeight) - sprite->mTextureHeight);
        break;
    case SPRITE_ALIGN_MODE_BOTTOM_RIGHT:
        x = sprite->mX + (ABS(sprite->mWidth) - sprite->mTextureWidth);
        y = sprite->mY + (ABS(sprite->mHeight) - sprite->mTextureHeight);
        break;
    }

    cxy.x = x + width / 2.0f;
    cxy.y = y + height / 2.0f;

    if (sprite->mWidth < 0) {
        xy[0].x = xy[1].x = x + width - cxy.x;
        xy[2].x = xy[3].x = x - cxy.x;
    } else {
        xy[0].x = xy[1].x = x - cxy.x;
        xy[2].x = xy[3].x = x + width - cxy.x;
    }
    if (sprite->mHeight < 0) {
        xy[0].y = xy[3].y = y - cxy.y;
        xy[1].y = xy[2].y = y + height - cxy.y;
    } else {
        xy[0].y = xy[3].y = y + height - cxy.y;
        xy[1].y = xy[2].y = y - cxy.y;
    }

    f32 quat[4];
    if (sprite->mYaw != 0.0f) {
        C_QUATRotAxisRad((Quaternion *)quat, (Vec *)&yAxisVector, sprite->mYaw);
    } else {
        quat[0] = 0.0f;
        quat[1] = 0.0f;
        quat[2] = 0.0f;
        quat[3] = 1.0f;
    }

    layer->mPrimitiveType = GSGFX_QUADS;
    layer->setRenderStateAndSelect(
        GSgfxVFBuildTemp(GX_POS_XY, GX_S16, 0, 0, 1, GX_RGBA8, 1, GX_TEX_ST, GX_F32));
    layer->beginSurface(4);

    for (int i = 0; i < 4; i++) {
        GSvec vec;
        vec.x = xy[i].x;
        vec.y = 0.0f;
        vec.z = xy[i].y;
        GSvecTransformQuat(&vec, quat, &vec);
        xy[i].x = vec.x * sprite->mScaleX;
        xy[i].y = vec.z * sprite->mScaleY;
        GXWGFifo.s16 = (s16)(xy[i].x + cxy.x);
        GXWGFifo.s16 = (s16)(xy[i].y + cxy.y);
        GXWGFifo.u8 = red;
        GXWGFifo.u8 = green;
        GXWGFifo.u8 = blue;
        GXWGFifo.u8 = alpha;
        GXWGFifo.f32 = st[i].x;
        GXWGFifo.f32 = st[i].y;
    }
    layer->endSurface();
}

void winSetSequence(WINDOW_SEQUENCE *sequence, s32 sequenceID)
{
    if ((u16)sequenceID == WINDOW_SEQUENCE_NONE) {
        sequence->mData = NULL;
        sequence->mCommand = 0;
    } else {
        memset(sequence, 0, sizeof(WINDOW_SEQUENCE));
        sequence->mData = menuSeqBiosGetPtr((u16)sequenceID);
    }
}

void winSeqSetMenu(s32 menuID, s32 sequenceID)
{
    tagWINDOW_WORK *window = windowSearchID(menuID);

    if (window != NULL) {
        winSetSequence(&window->mSeq, sequenceID);
        _winSeqMoveMenu(window);
    }
}

u8 winSeqIsCheck(s32 menuID, s32 sequenceID)
{
    tagWINDOW_WORK *window = windowSearchID(menuID);

    if (window != NULL && window->mSeq.mData == menuSeqBiosGetPtr((u16)sequenceID)) {
        return 1;
    }
    return 0;
}

void _winSeqMoveSub(SEQ_WORK_COMMON *common, tagSEQ_WORK *seq)
{
    bool ended = false;
    u32 i;
    s32 frames = timeGetLastFrameTime();

    if (frames > WIN_SEQ_MAX_FRAME_STEPS) {
        frames = WIN_SEQ_MAX_FRAME_STEPS;
    }
    for (i = 0; i < frames; i++) {
        if (seq->mData == NULL) {
            return;
        }
        if (seq->mMoveMode != SEQ_INTERPOLATION_INACTIVE) {
            seq->mMoveCounter++;
            switch (seq->mMoveMode) {
            case SEQ_INTERPOLATION_LINEAR: {
                f32 rate = (f32)seq->mMoveCounter / seq->mMoveDuration;
                common->mX = (s16)(seq->mMoveStartX + rate * (seq->mMoveEndX - seq->mMoveStartX));
                common->mY = (s16)(seq->mMoveStartY + rate * (seq->mMoveEndY - seq->mMoveStartY));
                break;
            }
            case SEQ_INTERPOLATION_QUADRATIC: {
                f32 rate = (f32)seq->mMoveCounter * seq->mMoveCounter / seq->mMoveDuration /
                           seq->mMoveDuration;
                common->mX = (s16)(seq->mMoveStartX + rate * (seq->mMoveEndX - seq->mMoveStartX));
                common->mY = (s16)(seq->mMoveStartY + rate * (seq->mMoveEndY - seq->mMoveStartY));
                break;
            }
            case SEQ_INTERPOLATION_SQRT: {
                f32 rate = sqrt(seq->mMoveCounter) / sqrt(seq->mMoveDuration);
                common->mX = (s16)(seq->mMoveStartX + rate * (seq->mMoveEndX - seq->mMoveStartX));
                common->mY = (s16)(seq->mMoveStartY + rate * (seq->mMoveEndY - seq->mMoveStartY));
                break;
            }
            }
            if (seq->mMoveCounter >= seq->mMoveDuration) {
                seq->mMoveMode = SEQ_INTERPOLATION_INACTIVE;
            }
        }
        if (seq->mColorMode != SEQ_INTERPOLATION_INACTIVE) {
            seq->mColorCounter++;
            switch (seq->mColorMode) {
            case SEQ_INTERPOLATION_LINEAR: {
                f32 rate = (f32)seq->mColorCounter / seq->mColorDuration;
                common->mRgba.mRed = (u8)(seq->mColorStart[0] + rate * (seq->mColorEnd[0] - seq->mColorStart[0]));
                common->mRgba.mGreen = (u8)(seq->mColorStart[1] + rate * (seq->mColorEnd[1] - seq->mColorStart[1]));
                common->mRgba.mBlue = (u8)(seq->mColorStart[2] + rate * (seq->mColorEnd[2] - seq->mColorStart[2]));
                common->mRgba.mAlpha = (u8)(seq->mColorStart[3] + rate * (seq->mColorEnd[3] - seq->mColorStart[3]));
                break;
            }
            }
            if (seq->mColorCounter >= seq->mColorDuration) {
                seq->mColorMode = SEQ_INTERPOLATION_INACTIVE;
            }
        }
        if (seq->mScaleMode != SEQ_INTERPOLATION_INACTIVE) {
            seq->mScaleCounter++;
            switch (seq->mScaleMode) {
            case SEQ_INTERPOLATION_LINEAR: {
                f32 rate = (f32)seq->mScaleCounter / seq->mScaleDuration;
                common->mScaleX = seq->mScaleStartX + rate * (seq->mScaleEndX - seq->mScaleStartX);
                common->mScaleY = seq->mScaleStartY + rate * (seq->mScaleEndY - seq->mScaleStartY);
                break;
            }
            }
            if (seq->mScaleCounter >= seq->mScaleDuration) {
                seq->mScaleMode = SEQ_INTERPOLATION_INACTIVE;
            }
        }
        while (true) {
            if (seq->mDelay > 0) {
                seq->mDelay--;
                break;
            }
            MenuSeqData *cmd = &seq->mData[seq->mCommand];
            switch (cmd->mCommand) {

            case MENU_SEQ_CMD_END:
                ended = true;
                seq->mData = NULL;
                seq->mCommand = 0;
                break;
            case MENU_SEQ_CMD_WAIT:
                seq->mDelay = cmd->mCount;
                break;
            case MENU_SEQ_CMD_MOVE:
            case MENU_SEQ_CMD_MOVE_TO_ANCHOR:
                if (cmd->mCommand == MENU_SEQ_CMD_MOVE_TO_ANCHOR) {
                    seq->mMoveEndX = common->mAnchorX;
                    seq->mMoveEndY = common->mAnchorY;
                } else {
                    switch (cmd->mCommandOption) {
                    case MENU_SEQ_MOVE_ABSOLUTE:
                        seq->mMoveEndX = cmd->mOperands[0];
                        seq->mMoveEndY = cmd->mOperands[1];
                        break;
                    case MENU_SEQ_MOVE_RELATIVE:
                        seq->mMoveEndX = (s16)(common->mX + cmd->mOperands[0]);
                        seq->mMoveEndY = (s16)(common->mY + cmd->mOperands[1]);
                        break;
                    }
                }
                if (cmd->mAxisHold & MENU_SEQ_AXIS_HOLD_X) {
                    seq->mMoveEndX = common->mX;
                }
                if (cmd->mAxisHold & MENU_SEQ_AXIS_HOLD_Y) {
                    seq->mMoveEndY = common->mY;
                }
                seq->mMoveDuration = cmd->mCount;
                if (seq->mMoveDuration == 0) {
                    common->mX = seq->mMoveEndX;
                    common->mY = seq->mMoveEndY;
                    seq->mMoveMode = SEQ_INTERPOLATION_INACTIVE;
                    break;
                }
                seq->mMoveStartX = common->mX;
                seq->mMoveStartY = common->mY;
                seq->mMoveCounter = 0;
                switch (cmd->mMoveCurve) {
                case MENU_SEQ_MOVE_CURVE_LINEAR:
                    seq->mMoveMode = SEQ_INTERPOLATION_LINEAR;
                    break;
                case MENU_SEQ_MOVE_CURVE_QUADRATIC:
                    seq->mMoveMode = SEQ_INTERPOLATION_QUADRATIC;
                    break;
                case MENU_SEQ_MOVE_CURVE_SQRT:
                    seq->mMoveMode = SEQ_INTERPOLATION_SQRT;
                    break;
                case MENU_SEQ_MOVE_CURVE_LINEAR_ALIAS:
                    seq->mMoveMode = SEQ_INTERPOLATION_LINEAR;
                    break;
                }
                break;
            case MENU_SEQ_CMD_COLOR:
                seq->mColorStart[0] = common->mRgba.mRed;
                seq->mColorStart[1] = common->mRgba.mGreen;
                seq->mColorStart[2] = common->mRgba.mBlue;
                seq->mColorStart[3] = common->mRgba.mAlpha;
                seq->mColorEnd[0] = (u32)cmd->mOperands[0] >> 24;
                seq->mColorEnd[1] = ((u32)cmd->mOperands[0] >> 16) & 0xff;
                seq->mColorEnd[2] = ((u32)cmd->mOperands[0] >> 8) & 0xff;
                seq->mColorEnd[3] = cmd->mOperands[0] & 0xff;
                seq->mColorCounter = 0;
                seq->mColorDuration = cmd->mCount;
                seq->mColorMode = SEQ_INTERPOLATION_LINEAR;
                if (seq->mColorDuration == 0) {
                    common->mRgba.mRed = seq->mColorEnd[0];
                    common->mRgba.mGreen = seq->mColorEnd[1];
                    common->mRgba.mBlue = seq->mColorEnd[2];
                    common->mRgba.mAlpha = seq->mColorEnd[3];
                    seq->mColorMode = SEQ_INTERPOLATION_INACTIVE;
                }
                break;
            case MENU_SEQ_CMD_SCALE: {
                const f32 scalePercentBase = MENU_SEQ_NORMAL_SCALE_PERCENT;
                seq->mScaleStartX = common->mScaleX;
                seq->mScaleStartY = common->mScaleY;
                seq->mScaleEndX = cmd->mOperands[0] / scalePercentBase;
                seq->mScaleEndY = cmd->mOperands[1] / scalePercentBase;
                seq->mScaleCounter = 0;
                seq->mScaleDuration = cmd->mCount;
                seq->mScaleMode = SEQ_INTERPOLATION_LINEAR;
                if (seq->mScaleDuration == 0) {
                    common->mScaleX = seq->mScaleEndX;
                    common->mScaleY = seq->mScaleEndY;
                    seq->mScaleMode = SEQ_INTERPOLATION_INACTIVE;
                }
                break;
            }
            case MENU_SEQ_CMD_DISP:
                if (cmd->mOperands[0] != 0) {
                    common->mFlags |= SEQ_WORK_FLAG_DISP;
                } else {
                    common->mFlags &= ~SEQ_WORK_FLAG_DISP;
                }
                break;
            case MENU_SEQ_CMD_EXCLUDE_FROM_BUSY_CHECK:
                if (cmd->mOperands[0] != 0) {
                    seq->mExcludeFromBusyCheck = 1;
                } else {
                    seq->mExcludeFromBusyCheck = 0;
                }
                break;
            case MENU_SEQ_CMD_LOOP:
                if (seq->mLoopInit == 0) {
                    seq->mLoopInit = 1;
                    seq->mLoopCount = cmd->mCount;
                }
                if (cmd->mCommandOption == MENU_SEQ_LOOP_DECREMENT) {
                    seq->mLoopCount--;
                }
                if (seq->mLoopCount < 0) {
                    seq->mLoopCount = 0;
                    seq->mLoopInit = 0;
                    break;
                }
                seq->mCommand = cmd->mOperands[0];
                continue;
            case MENU_SEQ_CMD_TEXTURE: {
                MenuSpriteValue *value = menuSpriteBiosGetValPtr(menuSpriteBiosGetPtr(cmd->mOperands[0]));
                common->mValue = value->mDrawValue;
                common->mTextureX = value->mX;
                common->mTextureY = value->mY;
                common->mTextureWidth = value->mWidth;
                common->mTextureHeight = value->mHeight;
                break;
            }
            }
            if (ended) {
                break;
            }
            seq->mCommand++;
        }
    }
}

void _winSeqMoveMenu(tagWINDOW_WORK *window)
{
    static SEQ_WORK_COMMON seqTemp;

    seqTemp.mX = window->mScrollX;
    seqTemp.mY = window->mScrollY;
    seqTemp.mColor = window->mColor;
    seqTemp.mFlags = window->mStateFlags;
    seqTemp.mAnchorX = menuDataBiosGetPtr(window->mMenuID)->mPositionX;
    seqTemp.mAnchorY = menuDataBiosGetPtr(window->mMenuID)->mPositionY;
    _winSeqMoveSub(&seqTemp, &window->mSeq);
    window->mScrollX = seqTemp.mX;
    window->mScrollY = seqTemp.mY;
    window->mColor = seqTemp.mColor;
    window->mStateFlags = seqTemp.mFlags;
}

void _winSeqMoveSprite(s32 menuID, tagSPRITE_WORK *sprite)
{
    static SEQ_WORK_COMMON seqTemp;

    seqTemp.mX = sprite->mX;
    seqTemp.mY = sprite->mY;
    seqTemp.mColor = sprite->mColor;
    seqTemp.mScaleX = sprite->mScaleX;
    seqTemp.mScaleY = sprite->mScaleY;
    seqTemp.mFlags = sprite->mFlags;
    seqTemp.mValue = sprite->mSpriteValue;
    seqTemp.mTextureX = sprite->mSpriteX;
    seqTemp.mTextureY = sprite->mSpriteY;
    seqTemp.mTextureWidth = sprite->mTextureWidth;
    seqTemp.mTextureHeight = sprite->mTextureHeight;
    seqTemp.mAnchorX = menuItemBiosGetPtr(menuID, sprite->mItemID)->mX;
    seqTemp.mAnchorY = menuItemBiosGetPtr(menuID, sprite->mItemID)->mY;
    _winSeqMoveSub(&seqTemp, &sprite->mSeq);
    sprite->mX = seqTemp.mX;
    sprite->mY = seqTemp.mY;
    sprite->mColor = seqTemp.mColor;
    sprite->mScaleX = seqTemp.mScaleX;
    sprite->mScaleY = seqTemp.mScaleY;
    sprite->mFlags = seqTemp.mFlags;
    sprite->mSpriteValue = seqTemp.mValue;
    sprite->mSpriteX = seqTemp.mTextureX;
    sprite->mSpriteY = seqTemp.mTextureY;
    sprite->mTextureWidth = seqTemp.mTextureWidth;
    sprite->mTextureHeight = seqTemp.mTextureHeight;
}

void winSeqMoveMenu(tagWINDOW_WORK *window)
{
    _winSeqMoveMenu(window);

    tagSPRITE_WORK *sprite = window->mSpriteWork;
    while (sprite != NULL) {
        _winSeqMoveSprite(window->mMenuID, sprite);
        sprite = sprite->mNext;
    }
    sprite = window->mCursorSpriteWork;
    while (sprite != NULL) {
        _winSeqMoveSprite(window->mMenuID, sprite);
        sprite = sprite->mNext;
    }
}

u8 winSeqCheckMove(s32 menuID)
{
    tagWINDOW_WORK *window = windowSearchID(menuID);

    if (window == NULL) {
        return 0;
    }
    if (window->mSeq.mData != NULL) {
        return 1;
    }
    tagSPRITE_WORK *sprite = window->mSpriteWork;
    while (sprite != NULL) {
        if (sprite->mSeq.mData != NULL && sprite->mSeq.mExcludeFromBusyCheck == 0) {
            return 1;
        }
        sprite = sprite->mNext;
    }
    return 0;
}
