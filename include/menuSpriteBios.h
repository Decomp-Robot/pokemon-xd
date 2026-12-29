#ifndef MENU_SPRITE_BIOS_H
#define MENU_SPRITE_BIOS_H

#include <types.h>

enum SpriteDrawId {
    SPRITE_DRAW_TRIANGLE = 65536,
    SPRITE_DRAW_SIMPLE_WINDOW,
    SPRITE_DRAW_TRIANGLE_STRIP,
    SPRITE_DRAW_LINES,
    SPRITE_DRAW_NORMAL_WINDOW,
    SPRITE_DRAW_MESSAGE_WINDOW,
    SPRITE_DRAW_CURSOR_BACK,
    SPRITE_DRAW_CURSOR_BACK_ALT,
    SPRITE_DRAW_LINE_STRIP
};

enum MenuSpriteAlphaMode {
    MENU_SPRITE_ALPHA_BLEND = 0,
    MENU_SPRITE_ALPHA_TEST,
    MENU_SPRITE_ALPHA_ADDITIVE
};

struct MenuSpriteValue {
    s16 mX;
    s16 mY;
    s16 mWidth;
    s16 mHeight;
    u32 mDrawValue; // SpriteDrawId for primitives; otherwise a texture or Flash value.
};

#define MENU_SPRITE_CHAIN_NONE (-1)

enum MenuSpriteValueType {
    MENU_SPRITE_VALUE_NONE = 0,
    MENU_SPRITE_VALUE_TEXTURE = 1,
    MENU_SPRITE_VALUE_PRIMITIVE = 2,
    MENU_SPRITE_VALUE_FLASH = 3
};

struct MenuSpriteData {
    u16 mChainEndFlag : 1;
    u16 mUseWindowSize : 1;
    u16 mValueType : 2;
    u16 mSequenceID : 12;
    u8 mReservedAfterBits;
    s8 mOffsetX;
    s8 mOffsetY;
    u8 mAlpha;
    struct MenuSpriteValue mValue[5];
    s16 mNextID;
};

#ifdef __cplusplus
extern "C" {
#endif

extern u32 _menu_sprite_number;
extern struct MenuSpriteData _menu_sprite[];

struct MenuSpriteData *menuSpriteBiosGetPtr(u32 spriteID);
struct MenuSpriteValue *menuSpriteBiosGetValPtr(struct MenuSpriteData *data);

#ifdef __cplusplus
}
#endif

#endif
