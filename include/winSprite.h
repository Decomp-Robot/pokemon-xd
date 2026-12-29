#ifndef WIN_SPRITE_H
#define WIN_SPRITE_H

#include <types.h>
#include <cursorBios.h>
#include <menuSeqBios.h>
#include <GSgfxTypes.h>
#include <winSeq.h>

// Usable from C as well as C++.
typedef struct tagSPRITE_WORK tagSPRITE_WORK;
typedef struct tagWINDOW_WORK tagWINDOW_WORK;
typedef struct tagWINDOW_KEY tagWINDOW_KEY;
typedef struct NAME_ENTRY_ARG NAME_ENTRY_ARG;

enum WINDOW_STATE {
    WINDOW_STATE_INIT = 0,
    WINDOW_STATE_WAITING = 1,
    WINDOW_STATE_ACTIVE = 2,
    WINDOW_STATE_CLOSING = 3,
    WINDOW_STATE_CLOSED = 4,
    WINDOW_STATE_DELETE = 5,
};

enum WindowSequenceState {
    WINDOW_SEQUENCE_OPEN = WINDOW_STATE_INIT,
    WINDOW_SEQUENCE_CLOSE = WINDOW_STATE_CLOSING
};

enum WindowStateFlag {
    WINDOW_STATE_FLAG_INUSE = 1,
    WINDOW_STATE_FLAG_DISP = 2,
    // Set in tagWINDOW_WORK::mStateFlags while the window is running: it keeps
    // the window's per-frame update and its message printer advancing.
    WINDOW_RUN_UPDATE = 4
};

static const u16 WINDOW_SEQUENCE_NONE = 0;

#define RGBA8_CHANNEL_MAX 255
static const u32 WINDOW_COLOR_WHITE = ((u32)RGBA8_CHANNEL_MAX << 24) |
    ((u32)RGBA8_CHANNEL_MAX << 16) | ((u32)RGBA8_CHANNEL_MAX << 8) | RGBA8_CHANNEL_MAX;

// Window or sprite values updated by the sequence player, plus the move anchor
// supplied by the menu or item.
typedef struct SEQ_WORK_COMMON {
    s16 mX;                 // Position the record is drawn at.
    s16 mY;
    union {
        u32 mColor;         // RGBA colour of the record.
        struct {
            u8 mRed;
            u8 mGreen;
            u8 mBlue;
            u8 mAlpha;
        } mRgba;
    };
    s16 mAnchorX;
    s16 mAnchorY;
    f32 mScaleX;            // Scale the record is drawn at.
    f32 mScaleY;
    u32 mValue;             // Sprite value the record is drawn with.
    s16 mTextureX;          // Sub-rectangle of the sprite texture.
    s16 mTextureY;
    s16 mTextureWidth;
    s16 mTextureHeight;
    s8 mFlags;              // Flags the sequence commands set and clear.
} SEQ_WORK_COMMON;

enum SeqInterpolationMode {
    SEQ_INTERPOLATION_INACTIVE = 0,
    SEQ_INTERPOLATION_LINEAR,
    SEQ_INTERPOLATION_QUADRATIC,
    SEQ_INTERPOLATION_SQRT
};

// Playback state of one menu sequence: winSetSequence loads the command table
// and the sequence mover advances the command index and interpolates the
// values of the command being played.
typedef struct tagSEQ_WORK {
    MenuSeqData *mData;     // Command table being played, NULL when idle.
    s16 mCommand;           // Index of the command being played.
    s16 mDelay;             // Frames to wait before the next command starts.
    u8 mMoveMode;           // Position interpolation (SeqInterpolationMode).
    u8 mColorMode;          // Colour interpolation (SeqInterpolationMode).
    u8 mScaleMode;          // Scale interpolation (SeqInterpolationMode).
    u8 mLoopInit;           // Command 10 has taken its repeat count.
    s16 mMoveStartX;
    s16 mMoveStartY;
    s16 mMoveEndX;
    s16 mMoveEndY;
    s16 mMoveCounter;
    s16 mMoveDuration;
    u8 mColorStart[4];      // RGBA the colour interpolation starts from.
    u8 mColorEnd[4];        // RGBA the colour interpolation ends at.
    s16 mColorCounter;
    s16 mColorDuration;
    f32 mScaleStartX;
    f32 mScaleStartY;
    f32 mScaleEndX;
    f32 mScaleEndY;
    s16 mScaleCounter;
    s16 mScaleDuration;
    s16 mLoopCount;         // Repeats left of command 10.
    u8 mExcludeFromBusyCheck;           // Exclude this sprite sequence from winSeqCheckMove.
} tagSEQ_WORK;

typedef tagSEQ_WORK WINDOW_SEQUENCE;

typedef struct WINDOW_FREE_WORK WINDOW_FREE_WORK;
struct WINDOW_FREE_WORK {
    u32 mMessageID;
    u8 mKeyWait;
    u8 mSound;
    u8 mReservedAfterSound[2];
    u32 mKeyTrigger;
    s16 mMessageWidth;
    s16 mMessageHeight;
};

// Per-window drawing and input state.
struct tagWINDOW_WORK {
    s8 mStateFlags;              // Window state flags.
    s8 mState;                   // Menu sequence step.
    s8 mFlag;                    // Set by the step's hook, cleared when the step advances.
    u8 mReservedAfterFlag;
    s32 mMenuID;                 // menu data id used for item lookups.
    u8 mReservedAfterMenuID;
    s8 mOpenPriority;            // window ordering priority.
    u8 mCloseRequested;
    u8 mEnablePortMask;
    tagWINDOW_WORK *mParent;
    tagWINDOW_WORK *mNext;       // next window in the window list.
    tagWINDOW_WORK *mPrevious;
    u8 mInactive;
    s8 mSelectableItemCount;
    u8 mCursorMode;
    u8 mOpenFlags;
    GSgfxLayerID mLayerID;               // GSgfx layer the window draws on.
    u8 mItemTable;
    tagSPRITE_WORK *mSpriteWork; // head of the window sprite-work list.
    tagSPRITE_WORK *mCursorSpriteWork;
    WINDOW_SEQUENCE mSeq;       // Sequence record of the menu the window runs.
    union {
        u32 mArgs[8];
        NAME_ENTRY_ARG *mArg;        // argument the custom menu was opened with.
    };
    s32 mCursorIndex;
    s16 mScrollX;                // horizontal content offset.
    s16 mScrollY;
    union {
        u32 mColor;              // RGBA colour passed to the message printer.
        struct {
            u8 mColorR;
            u8 mColorG;
            u8 mColorB;
            u8 mColorA; // alpha channel; also read on its own.
        } mRgba;
    };
    f32 mScaleX;
    f32 mScaleY;
    CURSOR mCursor;              // cursor position in the window.
    CURSOR mPreviousCursor;
    u8 mAccept;                  // set when the menu is confirmed.
    u8 mCancel;                  // set when the menu is cancelled.
    u8 mReservedAfterCancel[2];
    WINDOW_FREE_WORK mFreeWork;
    void *mAllocMemory;
};

// Flag bits of tagSPRITE_WORK::mFlags.
enum SpriteFlag {
    SPRITE_FLAG_INUSE = 1,
    SPRITE_FLAG_DISP = 2, // set while the node is drawn.
    SPRITE_FLAG_INITIALIZED = 4
};

enum SpriteType {
    SPRITE_TYPE_TEXTURE = 0x1,
    SPRITE_TYPE_PRIMITIVE = 0x2,
    SPRITE_TYPE_HOOK = 0x8,
    SPRITE_TYPE_FLASH = 0x10
};

// Alignment of the sprite texture inside the sprite rectangle.
enum SpriteAlignMode {
    SPRITE_ALIGN_MODE_TOP_LEFT = 0,
    SPRITE_ALIGN_MODE_CENTER = 1,
    SPRITE_ALIGN_MODE_BOTTOM_LEFT = 2,
    SPRITE_ALIGN_MODE_BOTTOM_RIGHT = 3
};

// Sprite work node used by menu entries.
struct tagSPRITE_WORK {
    tagSPRITE_WORK *mNext; // next node in the list.
    s8 mFlags;             // node flags, see SPRITE_FLAG_*.
    u8 mTypeFlags;
    s16 mItemID;           // item id the node displays for the menu.
    u32 mDrawID;
    WINDOW_SEQUENCE mSeq;  // sequence the node's row hook plays.
    void *mHookFunction; // hook the node was registered with.
    u32 mMsgID;            // message id the node prints.
    s16 mX;                // x position the row hooks place the sprite at.
    s16 mY;                // y position the row hooks place the sprite at.
    s16 mWidth;            // width of the sprite.
    s16 mHeight;           // height of the sprite.
    u32 mSpriteValue;       // draw value selected by the sprite type.
    s16 mSpriteX;           // sprite texture x.
    s16 mSpriteY;           // sprite texture y.
    s16 mTextureWidth;
    s16 mTextureHeight;
    union {
        u32 mColor;            // whole colour word.
        struct {
            u8 mRed;
            u8 mGreen;
            u8 mBlue;
            u8 mAlpha; // alpha the sprite is drawn with.
        } mRgba;
    };
    f32 mScaleX;            // horizontal scale.
    f32 mScaleY;            // vertical scale.
    f32 mYaw;               // rotation about the Y axis, in radians.
    u8 mUseFloorMenuLayer;
    u8 mAlphaMode;          // MenuSpriteAlphaMode.
    u8 mAlignMode;          // alignment, see SpriteAlignMode.
};

enum WindowPortMask {
    WINDOW_PORT_NONE = 0,
    WINDOW_PORT_1 = 1 << 0,
    WINDOW_PORT_2 = 1 << 1,
    WINDOW_PORT_3 = 1 << 2,
    WINDOW_PORT_4 = 1 << 3
};

enum WindowDirection {
    WINDOW_DIRECTION_UP,
    WINDOW_DIRECTION_DOWN,
    WINDOW_DIRECTION_LEFT,
    WINDOW_DIRECTION_RIGHT
};

#define WINDOW_KEY_COUNT 16

// Key mask bits held in tagWINDOW_KEY: direction pad, accept/cancel, X/Z,
// START and the L/R triggers.
enum WindowKeyMask {
    WINDOW_KEY_UP = 1 << WINDOW_DIRECTION_UP,
    WINDOW_KEY_DOWN = 1 << WINDOW_DIRECTION_DOWN,
    WINDOW_KEY_LEFT = 1 << WINDOW_DIRECTION_LEFT,
    WINDOW_KEY_RIGHT = 1 << WINDOW_DIRECTION_RIGHT,
    WINDOW_KEY_ACCEPT = 0x10,
    WINDOW_KEY_CANCEL = 0x20,
    WINDOW_KEY_X = 0x40,
    WINDOW_KEY_Y = 0x80,
    WINDOW_KEY_Z = 0x100,
    WINDOW_KEY_TRIGGER_L = 0x200,
    WINDOW_KEY_TRIGGER_R = 0x400,
    WINDOW_KEY_START = 0x800,
    WINDOW_KEY_DISCONNECT = 0x8000,
    WINDOW_KEY_ALL_BITS = (1 << WINDOW_KEY_COUNT) - 1,
    WINDOW_KEY_DIRECTION_VERTICAL = WINDOW_KEY_UP | WINDOW_KEY_DOWN,
    WINDOW_KEY_DIRECTION_HORIZONTAL = WINDOW_KEY_LEFT | WINDOW_KEY_RIGHT,
    WINDOW_KEY_DIRECTION = WINDOW_KEY_DIRECTION_VERTICAL | WINDOW_KEY_DIRECTION_HORIZONTAL,
};

// Key state read by windowGetKeyOn/windowGetKeyTrg/windowGetKeyRepeat and by the debug menus.
struct tagWINDOW_KEY {
    u16 mKeyOn;     // keys held this frame.
    u16 mKeyOnPrev;
    u16 mKeyTrg;    // keys pressed this frame.
    u16 mKeyRepeat; // repeating keys.
    u16 mKeyRepeatActive;
    s8 mKeyRepeatTimer[WINDOW_KEY_COUNT];
};

#ifdef __cplusplus
extern "C" {
#endif
struct MENU_ITEM_dd_* windowGetCursorToItem(tagWINDOW_WORK* window);
void winSpriteDrawTexture(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite);
void winSpriteDraw(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite);
void winAnimeCursor(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite);
void winSetSequence(WINDOW_SEQUENCE *sequence, s32 sequenceID);
void winSeqMoveMenu(tagWINDOW_WORK *window);

// Key state of the window, also read directly by the debug menus.
struct tagWINDOW_KEY *windowGetKeyInfo(void);
struct tagWINDOW_KEY *windowGetKeyInfo2(void);
tagWINDOW_WORK *windowSearchID(s32 windowID);
GSgfxLayerID winSpriteGetLayerID(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite);
#ifdef __cplusplus
u8 winSpriteGetDisp(tagSPRITE_WORK* sprite);
void winSpriteRelease(tagSPRITE_WORK **list);
tagSPRITE_WORK *winSpriteAdd(tagSPRITE_WORK **list);
void winSpriteInit(void);
void winSpriteSetDisp(tagSPRITE_WORK* sprite, bool visible);
#endif

void spriteClearScissor(s32 layer);
void spriteSetOffset(s32 layer, s16 x, s16 y);
void spriteSetEnv(s32 layer);
void windowDrawSpriteCursor(s16 x, s16 y, u32 color, tagWINDOW_WORK *window, u16 spriteID, u32 flags,
                            s32 layer, f32 *offset, u32 followingColor);

// Key state of the window the debug menus read directly.
struct tagWINDOW_KEY *windowGetKeyInfo();

#ifdef __cplusplus
GSgfxLayerID winSpriteGetLayerID(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite);
#endif
tagWINDOW_WORK *windowSearchID(s32 id);

void winSpriteDraw(tagWINDOW_WORK *window, tagSPRITE_WORK *sprite);
#ifdef __cplusplus
}
#endif

#endif
