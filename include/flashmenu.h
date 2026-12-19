#ifndef FLASH_MENU_H
#define FLASH_MENU_H

#include <types.h>
#include <flashcalc.h>
#include <GSgfxTypes.h>

struct GStexture;
struct tagWINDOW_WORK;
struct tagSPRITE_WORK;
struct FlashTag;

struct FlashDisplayObject;

enum FlashTagID {
    stagEnd = 0,
    stagShowFrame = 1,
    stagDefineShape = 2,
    stagFreeCharacter = 3,
    stagPlaceObject = 4,
    stagRemoveObject = 5,
    stagDefineBits = 6,
    stagDefineButton = 7,
    stagJPEGTables = 8,
    stagSetBackgroundColor = 9,
    stagDefineFont = 10,
    stagDefineText = 11,
    stagDoAction = 12,
    stagDefineFontInfo = 13,
    stagDefineSound = 14,
    stagDefineButtonSound = 17,
    stagSoundStreamHead = 18,
    stagSoundStreamBlock = 19,
    stagDefineBitsLossless = 20,
    stagDefineBitsJPEG2 = 21,
    stagDefineShape2 = 22,
    stagDefineButtonCxform = 23,
    stagProtect = 24,
    stagPlaceObject2 = 26,
    stagRemoveObject2 = 28,
    stagDefineShape3 = 32,
    stagDefineText2 = 33,
    stagDefineButton2 = 34,
    stagDefineBitsJPEG3 = 35,
    stagDefineBitsLossless2 = 36,
    stagDefineEditText = 37,
    stagDefineSprite = 39,
    stagNameCharacter = 40,
    stagFrameLabel = 43,
    stagSoundStreamHead2 = 45,
    stagDefineMorphShape = 46,
    stagDefineFont2 = 48,
    stagExportAssets = 56,
    stagImportAssets = 57,
};

enum FlashDefinitionKind {
    FLASH_DEFINITION_NONE = 0,
    FLASH_DEFINITION_MORPH_SHAPE = 1,
    FLASH_DEFINITION_SHAPE = 2,
    FLASH_DEFINITION_SPRITE = 4,
    FLASH_DEFINITION_FONT = 8,
    FLASH_DEFINITION_EDIT_TEXT = 16,
    FLASH_DEFINITION_TEXT = 32,
};

enum { FLASH_TEXTURE_BINDING_COUNT = 30 };
enum { FLASH_DEFINITION_MAX = 200 };
enum { FLASH_DEFAULT_CAPACITY = 40 };

struct _LINESTYLE;

struct _GRADIENTRECORD {
    u8 ratio;
    u32 color;
};

static const s32 FLASH_GRADIENT_STOP_CAPACITY = 8;

struct _FILLGRADIENT {
    u8 recordCount;
    _GRADIENTRECORD records[FLASH_GRADIENT_STOP_CAPACITY];
};

enum FillStyleFlag {
    FILL_STYLE_SOLID = 0,
    FILL_STYLE_HAS_GRADIENT = 0x10,
    FILL_STYLE_HAS_BITMAP = 0x40,
};

struct _FILLSTYLE {
    u8 flags;
    u32 color;
    FLASHMATRIX gradientMatrix;
    _FILLGRADIENT gradient;
    u32 bitmapID;
    FLASHMATRIX bitmapMatrix;
};

struct _SHAPERECORD;

struct _STYLECHANGERECORD {
    u8 flags;
    s32 moveX;
    s32 moveY;
    u8 fillStyle0;
    u8 fillStyle1;
    u8 lineStyle;
    s32 fillCount;
    _FILLSTYLE* fills;
    s32 lineCount;
    _LINESTYLE* lines;
};

struct _MORPHGRADIENTRECORD {
    u8 firstRatio;
    u8 secondRatio;
    u32 firstColor;
    u32 secondColor;
};

static const s32 FLASH_MORPH_GRADIENT_STOP_CAPACITY = 12;

struct _MORPHGRADIENT {
    u8 recordCount;
    _MORPHGRADIENTRECORD records[FLASH_MORPH_GRADIENT_STOP_CAPACITY];
    u32 reserved;
};

struct _MORPHFILLSTYLE {
    u8 flags;
    u32 firstColor;
    u32 secondColor;
    FLASHMATRIX startGradientMatrix;
    FLASHMATRIX endGradientMatrix;
    _MORPHGRADIENT gradient;
};

struct _DEFINESHAPE;

struct _DEFINEFONT2 {
    u16 characterID;
    u16 reserved0;
    u16 glyphCount;
    u16 reserved1;
    u8 reserved2[8];
    void* codeTable;
    void* advanceTable;
    u32 reserved3;
    _DEFINESHAPE** glyphShapes;
};

struct _GLYPHRECORD {
    u32 glyphID;
    s32 scale;
};

struct _TEXTGLYPHRUN {
    u8 glyphCount;
    _GLYPHRECORD* glyphs;
};

struct _TEXTSTYLE {
    u8 flags;
    u16 fontID;
    s16 x;
    s16 y;
    u16 textHeight;
    u32 color;
};

enum TextRecordKind {
    TEXT_RECORD_NONE,
    TEXT_RECORD_STYLE,
    TEXT_RECORD_GLYPH_RUN,
};

struct _TEXTRECORD {
    u8 code;
    void* data;
    _TEXTRECORD* next;
};

struct _DEFINETEXT {
    u16 characterID;
    u8 reserved[42];
    _TEXTRECORD* records;
};

enum EditTextFlag {
    EDIT_TEXT_HAS_TEXT = 0x80,
};

struct _DEFINEEDITTEXT {
    u8 reserved0[4];
    u32 color;
    u16 characterID;
    u16 flags;
    u8 reserved1[2];
    u16 textHeight;
    u8 reserved2[12];
    u16* initialText;
};

struct _DEFINESPRITE {
    u16 characterID;
    u16 frameCount;
};

enum PlaceObjectFlag {
    PLACE_OBJECT_MOVE = 0x01,
    PLACE_OBJECT_HAS_CHARACTER = 0x02,
    PLACE_OBJECT_HAS_MATRIX = 0x04,
    PLACE_OBJECT_HAS_COLOR_TRANSFORM = 0x08,
    PLACE_OBJECT_HAS_RATIO = 0x10,
    PLACE_OBJECT_HAS_NAME = 0x20,
    PLACE_OBJECT_MASK_BLEND = 0x40,
};

struct _PLACEOBJECT2 {
    u8 flags;
    u32 characterID;
    u32 depth;
    FLASHMATRIX matrix;
    FLASHCXFORM colorTransform;
    u32 ratio;
    char* name;
    u32 reserved[2];
};

struct _ACTIONRECORD {
    u32 reserved;
    void* data;
    _ACTIONRECORD* next;
};

enum TextStyleFlag {
    TEXT_STYLE_HAS_X = 0x01,
    TEXT_STYLE_HAS_Y = 0x02,
    TEXT_STYLE_HAS_COLOR = 0x04,
    TEXT_STYLE_HAS_FONT = 0x08,
};

struct _FILLSTYLEARRAY {
    s32 count;
    _FILLSTYLE* styles;
};

struct _LINESTYLEARRAY {
    s32 count;
    _LINESTYLE* styles;
};

enum ShapeRecordKind {
    SHAPE_RECORD_END,
    SHAPE_RECORD_STYLE_CHANGE,
    SHAPE_RECORD_STRAIGHT_EDGE,
    SHAPE_RECORD_CURVED_EDGE,
};

enum ShapeStyleChangeFlag {
    SHAPE_STYLE_MOVE_TO = 0x01,
    SHAPE_STYLE_FILL_STYLE0 = 0x02,
    SHAPE_STYLE_FILL_STYLE1 = 0x04,
    SHAPE_STYLE_LINE_STYLE = 0x08,
    SHAPE_STYLE_NEW_STYLES = 0x10,
};

struct _SHAPERECORD {
    u8 code;
    void* data;
    _SHAPERECORD* next;
};

struct _STRAIGHTEDGERECORD {
    u8 flags;
    s32 deltaX;
    s32 deltaY;
};

struct _CURVEDEDGERECORD {
    s32 controlDeltaX;
    s32 controlDeltaY;
    s32 anchorDeltaX;
    s32 anchorDeltaY;
};

struct _DEFINESHAPE {
    u32 characterID;
    _FILLSTYLEARRAY fills;
    _LINESTYLEARRAY lines;
    u32 reserved;
    _SHAPERECORD* records;
};

struct _DEFINEMORPHSHAPE {
    u32 characterID;
    u32 reserved;
    s32 morphFillCount;
    _MORPHFILLSTYLE* morphFillStyles;
    s32 morphLineCount;
    void* morphLineStyles;
    _FILLSTYLEARRAY fills;
    _LINESTYLEARRAY lines;
    _DEFINESHAPE* startShape;
    _DEFINESHAPE* endShape;
    _DEFINESHAPE* blendedShape;
};

struct FlashSpriteState {
    u16 frameCount;
    FlashDisplayObject* displayList;
};

struct FlashMovieHeader {
    u8 reserved0[6];
    u16 frameCount;
    u8 reserved1[12];
    FlashTag* tagTable;
    u16 spriteCapacity;
    u16 depthCapacity;
    u8 reserved2[20];
};

struct FlashDefinition {
    u8 kind;
    void* data;
};

struct FlashDisplayObject {
    u16 characterId;
    FLASHMATRIX matrix;
    f32 morphRatio;
    FLASHCXFORM colorTransform;
    _PLACEOBJECT2* previousPlacement;
    _PLACEOBJECT2* placement;
    u16* spriteFrames;
    u8 placementFlags;
};

struct FlashFrameLabel {
    u16 frame;
    char* name;
    FlashFrameLabel* next;
};

struct FlashTextureBinding {
    s32 characterId;
    GStexture* texture;
};

class FlashMenu {
public:
    FlashMenu();
    ~FlashMenu();
    s32 Init(void* resource, u32 resourceID);
    void Release();
    void Update();
    void Draw(tagWINDOW_WORK* window, tagSPRITE_WORK* sprite);
    void DrawSub(GSgfxLayerID layer, tagWINDOW_WORK* window, tagSPRITE_WORK* sprite);
    void DrawText(_DEFINETEXT* text, FLASHMATRIXF* parentMatrix, FLASHMATRIXF* objectMatrix, FLASHCXFORM* colorTransform, u8 flags);
    void DrawSprite(_DEFINESPRITE* sprite, FLASHMATRIXF* parentMatrix, FLASHCXFORM* parentColorTransform, u16 depth, u8 flags);
    u8 ParseTag(u32 tagID, u32 tagLength, bool ignorePlayFrame, bool, bool registerDefinitions);
    void InitDataPointer();
    GStexture* GetGStexture(s32 textureID);
    u16 GetFrameFromLabel(char* label);
    u32 GetPlayFrame();
    void SetPlayFrame(u32 frame);

private:
    void ResetDisplays();
    void ResetPlacements();
    void ResetPlayback();
    void AdvanceSpriteFrame(u16 characterId, u16 depth);
    void ResetSpriteDisplay(u32 sprite, u32 depth);
    void ParseMovie(FlashTag* tag);
    void AdvanceFrame();
    void ParsePlaceObject2(bool registerDefinitions);
    void ParaseTextRecord(_DEFINETEXT* text);
    void ParseDefineFont2Sub(_DEFINEFONT2* font);
    void ParseDefineMorphShapeSub(_DEFINEMORPHSHAPE* morphShape);
    void ParsePlaceObject2Sub(_PLACEOBJECT2* placeObject);
    void ParseDefineShapeSub(_DEFINESHAPE* shape);
    void ReplayCurrentFrame();
    void DrawMorphShape(const FlashDefinition* definition, f32 ratio, FLASHMATRIXF* parentMatrix,
                        FLASHMATRIXF& objectMatrix, FLASHCXFORM& localTransform, u8 flags);
    void BlendShapeRecord(_SHAPERECORD* result, _SHAPERECORD* start, _SHAPERECORD* end, f32 ratio);
    FlashDefinition* GetDisplayDefinition(const FlashDisplayObject& display);
    FlashDisplayObject* GetRootDisplay(u32 depth);
    void* FixPointer(void* base, void** pointer);
    FlashMovieHeader* GetMovieHeader() { return movie; }
    void SetSpriteFrameCount(u32 sprite, u16 count) { sprites[sprite].frameCount = count; }

public:
    u32 tagOffset;
    u32 firstTagOffset;
    FlashMovieHeader* movie;
    u32 parseFrame;
    u16 currentDepth;
    s32 spriteNesting;
    u32 currentSpriteId;
    u16 spriteFrame;
    u8 fixPointers;
    u32 shapeCount;
    u8 loopFlag;
    u8 pauseFlag;
    u8 unknownFlags[2];
    u32 startFrame;
    u32 endFrame;
    u32 frameCount;
    u32 resourceID;
    FlashDefinition* definitions;
    FlashDisplayObject* rootDisplay;
    FlashSpriteState* sprites;
    u32 playFrame;
    f32 playbackRate;
    FlashTextureBinding textures[FLASH_TEXTURE_BINDING_COUNT];
    FlashFrameLabel* labels;
};

#endif
