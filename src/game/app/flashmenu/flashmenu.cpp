#include <flashmenu.h>
#include <GSgfx.h>
#include <GSgfxVideo.h>
#include <GSmem.h>
#include <GSprim.h>
#include <winSprite.h>
#include <time.h>
#include <GStexture.h>
#include <GSmsg.h>
#include <msgctrl.h>
#include <vecGraph.h>
#include <menuPokemonMessages.h>
#include <GSmathTypes.h>
#include <string.h>

struct FlashTag {
    FlashTagID tagID;
    u32 tagLength;
};

struct FlashTagName {
    FlashTagID tagID;
    const char* name;
};

FlashTagName _fltagnametable[] = {
    {stagEnd, "stagEnd"},
    {stagShowFrame, "stagShowFrame"},
    {stagDefineShape, "stagDefineShape"},
    {stagFreeCharacter, "stagFreeCharacter"},
    {stagPlaceObject, "stagPlaceObject"},
    {stagRemoveObject, "stagRemoveObject"},
    {stagDefineBits, "stagDefineBits"},
    {stagDefineButton, "stagDefineButton"},
    {stagJPEGTables, "stagJPEGTables"},
    {stagSetBackgroundColor, "stagSetBackgroundColor"},
    {stagDefineFont, "stagDefineFont"},
    {stagDefineText, "stagDefineText"},
    {stagDoAction, "stagDoAction"},
    {stagDefineFontInfo, "stagDefineFontInfo"},
    {stagDefineSound, "stagDefineSound"},
    {stagDefineSound, "stagDefineSound"},
    {stagDefineButtonSound, "stagDefineButtonSound"},
    {stagSoundStreamHead, "stagSoundStreamHead"},
    {stagSoundStreamBlock, "stagSoundStreamBlock"},
    {stagDefineBitsLossless, "stagDefineBitsLossless"},
    {stagDefineBitsJPEG2, "stagDefineBitsJPEG2"},
    {stagDefineShape2, "stagDefineShape2"},
    {stagDefineButtonCxform, "stagDefineButtonCxform"},
    {stagProtect, "stagProtect"},
    {stagPlaceObject2, "stagPlaceObject2"},
    {stagRemoveObject2, "stagRemoveObject2"},
    {stagDefineShape3, "stagDefineShape3"},
    {stagDefineText2, "stagDefineText2"},
    {stagDefineButton2, "stagDefineButton2"},
    {stagDefineBitsJPEG3, "stagDefineBitsJPEG3"},
    {stagDefineBitsLossless2, "stagDefineBitsLossless2"},
    {stagDefineEditText, "stagDefineEditText"},
    {stagDefineSprite, "stagDefineSprite"},
    {stagNameCharacter, "stagNameCharacter"},
    {stagFrameLabel, "stagFrameLabel"},
    {stagSoundStreamHead2, "stagSoundStreamHead2"},
    {stagDefineMorphShape, "stagDefineMorphShape"},
    {stagDefineFont2, "stagDefineFont2"},
    {stagExportAssets, "stagExportAssets"},
    {stagImportAssets, "stagImportAssets"},
    {(FlashTagID)-1, NULL},
};

static inline void FreeBuffer(void* buffer)
{
    if (buffer)
        GSmemFree(buffer);
}

inline void* FlashMenu::FixPointer(void* base, void** pointer)
{
    if (movie->tagTable == NULL && fixPointers) {
        void* value = (u8*)base + (u32)*pointer;

        *pointer = value;
        return value;
    }

    return *pointer;
}

inline void FlashMenu::ResetSpriteDisplay(u32 sprite, u32 depth)
{
    FlashSpriteState* spriteState = &sprites[sprite];
    spriteState->displayList[depth].characterId = 0;
    spriteState->displayList[depth].morphRatio = 0.0f;
    spriteState->displayList[depth].previousPlacement = NULL;
    spriteState->displayList[depth].placement = NULL;
    spriteState->displayList[depth].placementFlags = 0;
    flcalcUnitMatrix2(&spriteState->displayList[depth].matrix);
    flcalcUnitCxform(&spriteState->displayList[depth].colorTransform);
}

inline void FlashMenu::ResetDisplays()
{
    s32 i;
    FlashDisplayObject* display = rootDisplay;
    FlashMovieHeader* header = movie;
    s32 j;
    for (i = 0; i < header->depthCapacity; i++) {
        display->previousPlacement = NULL;
        display->placement = NULL;
        display->characterId = 0;
        display->morphRatio = 0.0f;
        flcalcUnitCxform(&display->colorTransform);
        flcalcUnitMatrix2(&display->matrix);
        ++display;
    }

    for (i = 0; i < header->spriteCapacity; i++) {
        for (j = 0; j < header->depthCapacity; j++)
            ResetSpriteDisplay(i, j);
    }
}

inline void FlashMenu::ResetPlacements()
{
    s32 i;
    FlashDisplayObject* display = rootDisplay;
    FlashMovieHeader* header = movie;
    for (i = 0; i < header->depthCapacity; i++) {
        display->morphRatio = 0.0f;
        display->previousPlacement = NULL;
        display->placement = NULL;
        flcalcUnitCxform(&display->colorTransform);
        ++display;
    }
}

inline void FlashMenu::AdvanceFrame()
{
    u32 frame = playFrame;
    if (!pauseFlag) {
        u32 rate = GSgfxVideoGetVsyncRate();
        u32 elapsed = timeGetLastFrameTime();
        if (elapsed >= 10)
            elapsed = 1;
        if (elapsed == 0)
            playbackRate = rate;
        else
            playbackRate = rate / (f32)elapsed;
        frame += elapsed;
        if (frame > endFrame) {
            if (loopFlag) {
                frame = startFrame;
                ResetPlacements();
            } else {
                frame = endFrame;
            }
        }
        playFrame = frame;
    }
}

static inline const char* GetTagName(FlashTagID tagID)
{
    FlashTagName* entry = _fltagnametable;

    while (true) {
        if (entry->tagID == tagID)
            break;
        if (entry->tagID < 0)
            break;
        entry++;
    }
    return entry->name;
}

inline void FlashMenu::ResetPlayback()
{
    FlashMovieHeader* header = movie;
    u16 sprite;
    u16 depth;

    playFrame = 0;
    playbackRate = 0.0f;

    for (depth = 0; depth < header->depthCapacity; depth++)
        for (sprite = 0; sprite < header->spriteCapacity; sprite++)
            rootDisplay[depth].spriteFrames[sprite] = 0;
}

inline void FlashMenu::ParseMovie(FlashTag* tag)
{
    s32 i;
    spriteNesting = 0;
    parseFrame = 0;
    fixPointers = 1;

    for (i = 0; i < FLASH_TEXTURE_BINDING_COUNT; i++) {
        textures[i].characterId = 0;
        textures[i].texture = NULL;
    }

    InitDataPointer();
    ResetPlayback();

    while (true) {
        FlashTagID tagID = tag->tagID;
        u32 tagLength = tag->tagLength;

        GetTagName(tagID);
        if (ParseTag(tagID, tagLength, true, false, true))
            break;
        tag = (FlashTag*)((u8*)movie + tagOffset);
    }
}

GStexture* FlashMenu::GetGStexture(s32 textureID)
{
    for (s32 i = 0; i < FLASH_TEXTURE_BINDING_COUNT; i++) {
        if (textures[i].characterId == textureID)
            return textures[i].texture;
    }
    return NULL;
}

FlashMenu::~FlashMenu()
{
}

FlashMenu::FlashMenu()
{
    currentDepth = 0;
    fixPointers = 0;
    shapeCount = 0;
}

void FlashMenu::Draw(tagWINDOW_WORK* window, tagSPRITE_WORK* sprite)
{
    if (definitions) {
        GSgfxLayerID layer = winSpriteGetLayerID(window, sprite);
        GSgfxLayerSetActive(layer);
        GSgfxLayerFindByID(layer);
        DrawSub(layer, window, sprite);
        AdvanceFrame();
        GSgfxLayerSetActive(GSGFX_LAYER_MENU);
    }
}

void FlashMenu::Update()
{
    FlashTag* tag;
    u32 frame;

    if (!definitions)
        return;

    ResetDisplays();

    GSprimSetup2DRender(NULL);
    GSprimSetBlendMode(GS_GFX_BLEND_ALPHA);

    frame = playFrame;
    if (movie->frameCount > frame) {
        tagOffset = firstTagOffset;
        parseFrame = frame;
        tag = (FlashTag*)((u8*)movie + tagOffset);
        spriteNesting = 0;
        while (true) {
            if (ParseTag(tag->tagID, tag->tagLength, false, false, false))
                break;
            tag = (FlashTag*)((u8*)movie + tagOffset);
        }
    }
    shapeCount = 0;
}

s32 FlashMenu::Init(void* resource, u32 resourceID)
{
    s32 spriteCount;
    FlashMovieHeader* header = (FlashMovieHeader*)resource;
    FlashMovieHeader* data;
    s32 depthCount;
    GSgfxLayer* layer;
    u16 spriteCapacity;
    s32 i;
    s32 j;
    u16 depthCapacity;
    s32 frame;

    layer = GSgfxLayerFindByID(GSGFX_LAYER_MENU);
    this->resourceID = resourceID;
    GSprimSetup2DRender(layer);
    GSprimSetBlendMode(GS_GFX_BLEND_ALPHA);

    definitions = (FlashDefinition*)GSmemAlloc(sizeof(FlashDefinition) * FLASH_DEFINITION_MAX);

    if (header->spriteCapacity == 0) {
        header->spriteCapacity = FLASH_DEFAULT_CAPACITY;
        spriteCapacity = FLASH_DEFAULT_CAPACITY;
    } else {
        spriteCapacity = header->spriteCapacity;
    }

    if (header->depthCapacity == 0) {
        header->depthCapacity = FLASH_DEFAULT_CAPACITY;
        depthCapacity = FLASH_DEFAULT_CAPACITY;
    } else {
        depthCapacity = header->depthCapacity;
    }

    spriteCount = spriteCapacity;
    sprites = (FlashSpriteState*)GSmemAlloc((spriteCount * sizeof(FlashSpriteState) + 31) & ~31);
    for (i = 0; i < spriteCapacity; i++) {
        sprites[i].displayList = NULL;
        sprites[i].displayList = new FlashDisplayObject[depthCapacity];
        for (j = 0; j < depthCapacity; j++) {
            sprites[i].displayList[j].spriteFrames = NULL;
            sprites[i].displayList[j].spriteFrames = new u16[spriteCapacity];
        }
    }

    depthCount = depthCapacity;
    rootDisplay = (FlashDisplayObject*)GSmemAlloc((depthCount * sizeof(FlashDisplayObject) + 31) & ~31);
    for (j = 0; j < depthCapacity; j++) {
        rootDisplay[j].spriteFrames = NULL;
        rootDisplay[j].spriteFrames = new u16[spriteCapacity];
    }

    labels = NULL;
    tagOffset = sizeof(FlashMovieHeader);
    parseFrame = 0;
    fixPointers = 0;

    for (i = 0; i < spriteCount; i++)
        SetSpriteFrameCount(i, 0);

    firstTagOffset = tagOffset;
    movie = header;
    data = movie;
    ParseMovie((FlashTag*)((u8*)data + tagOffset));

    if (fixPointers && data->tagTable == NULL)
        data->tagTable = (FlashTag*)movie;

    frame = parseFrame;
    startFrame = 0;
    endFrame = frame - 1;
    loopFlag = 0;
    pauseFlag = 0;
    frameCount = frame;
    return frame;
}

void FlashMenu::Release()
{
    FlashMovieHeader* header = GetMovieHeader();
    u16 i;
    u16 j;
    FlashFrameLabel* label;
    FlashFrameLabel* node;

    if (definitions != NULL) {
        FreeBuffer(definitions);
        definitions = NULL;
    }

    for (i = 0; i < header->spriteCapacity; i++) {
        if (sprites[i].displayList != NULL) {
            for (j = 0; j < header->depthCapacity; j++) {
                if (sprites[i].displayList[j].spriteFrames != NULL) {
                    delete[] sprites[i].displayList[j].spriteFrames;
                    sprites[i].displayList[j].spriteFrames = NULL;
                }
            }
            delete[] sprites[i].displayList;
            sprites[i].displayList = NULL;
        }
    }
    if (sprites != NULL) {
        FreeBuffer(sprites);
        sprites = NULL;
    }

    for (i = 0; i < header->depthCapacity; i++) {
        if (rootDisplay[i].spriteFrames != NULL) {
            delete[] rootDisplay[i].spriteFrames;
            rootDisplay[i].spriteFrames = NULL;
        }
    }
    if (rootDisplay != NULL) {
        FreeBuffer(rootDisplay);
        rootDisplay = NULL;
    }

    label = labels;
    do {
        node = label;
        if (node != NULL) {
            label = label->next;
            delete node;
        }
    } while (label != NULL);
}

void FlashMenu::InitDataPointer()
{
    FlashDefinition* definition = definitions;
    FlashDisplayObject* display = rootDisplay;
    FlashMovieHeader* header = movie;
    s32 i;
    s32 sprite;
    s32 depth;

    for (i = 0; i < FLASH_DEFINITION_MAX; i++) {
        definition->kind = FLASH_DEFINITION_NONE;
        definition->data = NULL;
        ++definition;
    }

    for (i = 0; i < header->depthCapacity; i++) {
        display->previousPlacement = NULL;
        display->placement = NULL;
        display->characterId = 0;
        display->morphRatio = 0.0f;
        display->placementFlags = 0;
        flcalcUnitCxform(&display->colorTransform);
        flcalcUnitMatrix2(&display->matrix);
        ++display;
    }

    for (sprite = 0; sprite < header->spriteCapacity; sprite++) {
        for (depth = 0; depth < header->depthCapacity; depth++)
            ResetSpriteDisplay(sprite, depth);
    }
}

static const s32 FLASH_TWIPS_PER_PIXEL = 20;
static const f32 FLASH_GLYPH_SCALE_ONE = 1024.0f;

enum EditTextHeight {
    EDIT_TEXT_HEIGHT_SMALL = 13,
    EDIT_TEXT_HEIGHT_NORMAL = 18,
    EDIT_TEXT_HEIGHT_LARGE = 22,
};

static u8 drawShapeEnabled = 1;

void FlashMenu::DrawText(_DEFINETEXT* text, FLASHMATRIXF* parentMatrix, FLASHMATRIXF* objectMatrix, FLASHCXFORM* colorTransform, u8 flags)
{
    _DEFINEFONT2* font;
    _GLYPHRECORD* glyph;
    s32 glyphAdvance;
    _TEXTRECORD* record;
    _TEXTGLYPHRUN* glyphRun;
    u16 fontID;
    s16 textX;
    s16 textY;
    u16 textHeight;
    u32 color;
    s32 accumulatedX;
    FLASHMATRIXF glyphMatrix;
    s32 glyphScaleUnits;
    s32 i;

    record = text->records;
    fontID = 0;
    textX = 0;
    textY = 0;
    textHeight = 0;
    color = 0;
    accumulatedX = 0;
    flcalcMatrixCopy(&glyphMatrix, objectMatrix);

    while (true) {
        switch (record->code) {
        case TEXT_RECORD_NONE:
            break;

        case TEXT_RECORD_STYLE: {
            _TEXTSTYLE* style = (_TEXTSTYLE*)record->data;
            s32 fontFlag = style->flags & TEXT_STYLE_HAS_FONT;

            if (fontFlag)
                fontID = style->fontID;
            if (style->flags & TEXT_STYLE_HAS_COLOR)
                color = style->color;
            if (style->flags & TEXT_STYLE_HAS_X) {
                textX = style->x;
                textX /= FLASH_TWIPS_PER_PIXEL;
            }
            if (style->flags & TEXT_STYLE_HAS_Y) {
                textY = style->y;
                textY /= FLASH_TWIPS_PER_PIXEL;
            }
            if (fontFlag) {
                textHeight = style->textHeight;
                textHeight /= FLASH_TWIPS_PER_PIXEL;
            }
            break;
        }

        case TEXT_RECORD_GLYPH_RUN: {
            glyphRun = (_TEXTGLYPHRUN*)record->data;
            _GLYPHRECORD* glyphs = glyphRun->glyphs;
            font = (_DEFINEFONT2*)definitions[fontID].data;

            if (font == NULL)
                break;

            glyphAdvance = textHeight;
            for (i = 0, glyph = glyphs; i < glyphRun->glyphCount; glyph++, i++) {
                FLASHCXFORM localTransform;
                FLASHMATRIXF parentCopy;
                GSvec2 scale;
                GSvec2 translation;
                f32 glyphScale;
                _DEFINESHAPE* shape;

                flcalcCreateCxform(&localTransform, color);
                flcalcMulCxform(&localTransform, &localTransform, colorTransform);
                glyphScaleUnits = glyph->scale;
                flcalcMatrixCopy(&glyphMatrix, objectMatrix);
                if (parentMatrix != NULL)
                    flcalcMatrixCopy(&parentCopy, parentMatrix);
                else
                    flcalcUnitMatrix(&parentCopy);
                glyphScale = (f32)glyphScaleUnits / FLASH_GLYPH_SCALE_ONE;
                scale.y = glyphScale;
                scale.x = glyphScale;
                flcalcMatrixScale(&glyphMatrix, &glyphMatrix, &scale);
                translation.x = (f32)textX;
                translation.y = (f32)textY;
                flcalcMatrixTranslate(&glyphMatrix, &glyphMatrix, &translation);
                glyphMatrix.tx += (f32)accumulatedX;
                accumulatedX += glyphAdvance;
                shape = font->glyphShapes[glyph->glyphID];
                if (shape->records->next != NULL)
                    vectorGraph(resourceID, &shape->fills, &shape->lines, shape->records, &parentCopy, &glyphMatrix, &localTransform, flags);
            }
            break;
        }
        }
        _TEXTRECORD* next = record->next;

        if (next == NULL)
            break;
        record = next;
    }
}

static inline void ResetSpritePlacements(FlashSpriteState* spriteState, FlashMovieHeader* header)
{
    for (u32 depthIndex = 0; depthIndex < header->depthCapacity; depthIndex++) {
        spriteState->displayList[depthIndex].morphRatio = 0.0f;
        spriteState->displayList[depthIndex].previousPlacement = NULL;
        spriteState->displayList[depthIndex].placement = NULL;
        flcalcUnitCxform(&spriteState->displayList[depthIndex].colorTransform);
    }
}

inline void FlashMenu::AdvanceSpriteFrame(u16 characterId, u16 depth)
{
    u16 frameCount = sprites[characterId].frameCount;

    if (!pauseFlag && frameCount != 0) {
        u16 elapsed;
        u16 frame = rootDisplay[depth].spriteFrames[characterId];
        elapsed = (u16)timeGetLastFrameTime();
        GSgfxVideoGetVsyncRate();
        frame += elapsed;
        if (frame >= frameCount) {
            frame = 0;
            ResetSpritePlacements(&sprites[characterId], movie);
        }
        rootDisplay[depth].spriteFrames[characterId] = frame;
    }
}

inline FlashDisplayObject* FlashMenu::GetRootDisplay(u32 depth)
{
    return &rootDisplay[depth];
}

static inline FLASHCXFORM* GetPlacementColorTransform(FlashDisplayObject& display)
{
    return &display.colorTransform;
}

inline FlashDefinition* FlashMenu::GetDisplayDefinition(const FlashDisplayObject& display)
{
    return &definitions[display.characterId];
}

static inline void BlendMorphGradientFill(_FILLSTYLEARRAY& fills, s32 fillIndex, const _MORPHFILLSTYLE& entry, f32 ratio)
{
    const _MORPHGRADIENT* morphGradient = &entry.gradient;
    _FILLGRADIENT* fillGradient = &fills.styles[fillIndex].gradient;

    for (s32 recordIndex = 0; recordIndex < morphGradient->recordCount; ++recordIndex) {
        fillGradient->records[recordIndex].ratio = (u8)flcalcBlend(morphGradient->records[recordIndex].firstRatio, morphGradient->records[recordIndex].secondRatio, ratio);
        fillGradient->records[recordIndex].color = flcalcBlendColor(morphGradient->records[recordIndex].firstColor, morphGradient->records[recordIndex].secondColor, ratio);
    }

    FLASHMATRIX& matrix = fills.styles[fillIndex].gradientMatrix;

    matrix.m00 = flcalcBlend(entry.startGradientMatrix.m00, entry.endGradientMatrix.m00, ratio);
    matrix.m01 = flcalcBlend(entry.startGradientMatrix.m01, entry.endGradientMatrix.m01, ratio);
    matrix.m10 = flcalcBlend(entry.startGradientMatrix.m10, entry.endGradientMatrix.m10, ratio);
    matrix.m11 = flcalcBlend(entry.startGradientMatrix.m11, entry.endGradientMatrix.m11, ratio);
    matrix.tx = flcalcBlend(entry.startGradientMatrix.tx, entry.endGradientMatrix.tx, ratio);
    matrix.ty = flcalcBlend(entry.startGradientMatrix.ty, entry.endGradientMatrix.ty, ratio);
}

inline void FlashMenu::DrawMorphShape(const FlashDefinition* definition, f32 ratio, FLASHMATRIXF* parentMatrix,
                                      FLASHMATRIXF& objectMatrix, FLASHCXFORM& localTransform, u8 flags)
{
    _DEFINESHAPE blendedShape;
    const _DEFINEMORPHSHAPE* morphShape = static_cast<const _DEFINEMORPHSHAPE*>(definition->data);
    memset(&blendedShape, 0, sizeof(blendedShape));

    blendedShape.fills.count = morphShape->fills.count;
    blendedShape.fills.styles = morphShape->fills.styles;
    blendedShape.lines.count = morphShape->lines.count;
    blendedShape.lines.styles = morphShape->lines.styles;

    const _MORPHFILLSTYLE* entry;

    for (s32 fillIndex = 0; fillIndex < morphShape->morphFillCount; fillIndex++) {
        entry = &morphShape->morphFillStyles[fillIndex];

        if (entry->flags == FILL_STYLE_SOLID) {
            blendedShape.fills.styles[fillIndex].color = flcalcBlendColor(entry->firstColor, entry->secondColor, ratio);
        } else if (entry->flags & FILL_STYLE_HAS_GRADIENT) {
            BlendMorphGradientFill(blendedShape.fills, fillIndex, *entry, ratio);
        }
    }

    BlendShapeRecord(morphShape->blendedShape->records, morphShape->startShape->records, morphShape->endShape->records, ratio);
    vectorGraph(resourceID, &blendedShape.fills, &blendedShape.lines, morphShape->blendedShape->records, parentMatrix, &objectMatrix, &localTransform, flags);
}

static inline void DrawEditText(FLASHMATRIXF* parentMatrix, const _DEFINEEDITTEXT* editText, FLASHMATRIXF* objectMatrix)
{
    FLASHMATRIXF messageMatrix;
    u32 color;
    u16 heightPixels;

    if (editText->initialText != NULL) {
        heightPixels = editText->textHeight / FLASH_TWIPS_PER_PIXEL;
        color = editText->color;
        if (parentMatrix != NULL)
            flcalcMulMatrixf(&messageMatrix, objectMatrix, parentMatrix);
        else
            messageMatrix = *objectMatrix;

        msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE, (unsigned long)editText->initialText);
        switch (heightPixels) {
        case EDIT_TEXT_HEIGHT_SMALL:
            GSmsgPrint2(GSGFX_LAYER_MENU, (s32)messageMatrix.tx, (s32)messageMatrix.ty, color, MSG_FIGHT_STATUS_TEXT);
            break;
        case EDIT_TEXT_HEIGHT_LARGE:
            GSmsgPrint2(GSGFX_LAYER_MENU, (s32)messageMatrix.tx, (s32)messageMatrix.ty, color, MSG_PRINT_STRING);
            break;
        case EDIT_TEXT_HEIGHT_NORMAL:
        default:
            GSmsgPrint2(GSGFX_LAYER_MENU, (s32)messageMatrix.tx, (s32)messageMatrix.ty, color, MSG_PRINT_TEXT);
            break;
        }
    }
}

inline void FlashMenu::ReplayCurrentFrame()
{
    const u32 currentFrame = playFrame;
    if (movie->frameCount <= currentFrame)
        return;

    tagOffset = firstTagOffset;
    parseFrame = currentFrame;
    FlashTag* tag = (FlashTag*)((u8*)movie + tagOffset);
    spriteNesting = 0;
    while (true) {
        if (ParseTag(tag->tagID, tag->tagLength, false, false, false))
            break;
        tag = (FlashTag*)((u8*)movie + tagOffset);
    }
}

void FlashMenu::DrawSprite(_DEFINESPRITE* sprite, FLASHMATRIXF* parentMatrix, FLASHCXFORM* parentColorTransform, u16 depth, u8 parentFlags)
{
    FlashMovieHeader* header = movie;
    const u32 flags = parentFlags;
    FlashDefinition* definition;
    FlashDisplayObject* display;
    FLASHMATRIXF multipliedMatrix;
    FLASHMATRIXF objectMatrix;
    FLASHCXFORM localTransform;
    _DEFINESPRITE* childSprite;
    FlashDisplayObject* childDisplay;
    u8 placementFlags;
    _DEFINESHAPE* shape;

    for (u32 depthIndex = 0; depthIndex < header->depthCapacity; depthIndex++) {
        display = &sprites[sprite->characterID].displayList[depthIndex];

        if (display->placement == NULL)
            continue;

        definition = GetDisplayDefinition(*display);
        flcalcConvFlashMatrix(&objectMatrix, &display->matrix);
        currentDepth = (u16)depthIndex;
        f32 ratio = sprites[sprite->characterID].displayList[depthIndex].morphRatio;
        flcalcMulMatrixf(&multipliedMatrix, &objectMatrix, parentMatrix);
        flcalcMulCxform(&localTransform, GetPlacementColorTransform(*display), parentColorTransform);
        display->placementFlags = display->placementFlags | display->placement->flags | flags;

        if (definition->kind & FLASH_DEFINITION_MORPH_SHAPE) {
            DrawMorphShape(definition, ratio, parentMatrix, objectMatrix, localTransform, display->placementFlags);
        }

        if (FLASH_DEFINITION_SPRITE & definition->kind) {
            if ((_DEFINESPRITE*)definition->data != sprite) {
                childSprite = (_DEFINESPRITE*)definition->data;
                ReplayCurrentFrame();

                childDisplay = &sprites[sprite->characterID].displayList[depthIndex];

                flcalcConvFlashMatrix(&objectMatrix, &childDisplay->matrix);
                flcalcMulMatrixf(&multipliedMatrix, &objectMatrix, parentMatrix);
                flcalcMulCxform(&localTransform, GetPlacementColorTransform(*childDisplay), parentColorTransform);
                DrawSprite(childSprite, &multipliedMatrix, &localTransform, (u16)depthIndex, display->placementFlags);
            }
        }

        if (definition->kind & FLASH_DEFINITION_SHAPE) {
            placementFlags = display->placementFlags;
            shape = (_DEFINESHAPE*)definition->data;

            if (drawShapeEnabled)
                vectorGraph(resourceID, &shape->fills, &shape->lines, shape->records, parentMatrix, &objectMatrix, &localTransform, placementFlags);
            shapeCount++;
        }

        if (definition->kind & FLASH_DEFINITION_EDIT_TEXT)
            DrawEditText(parentMatrix, static_cast<_DEFINEEDITTEXT*>(definition->data), &objectMatrix);

        if (definition->kind & FLASH_DEFINITION_TEXT)
            DrawText((_DEFINETEXT*)definition->data, parentMatrix, &objectMatrix, parentColorTransform, display->placementFlags);
    }

    AdvanceSpriteFrame(sprite->characterID, depth);
}

void FlashMenu::DrawSub(GSgfxLayerID layer, tagWINDOW_WORK* window, tagSPRITE_WORK* sprite)
{
    FlashMovieHeader* header = movie;

    vectroGraphSetBlendMode(GSGFX_BLEND_SRC_ALPHA, GSGFX_BLEND_INV_SRC_ALPHA);

    for (u32 depthIndex = 0; depthIndex < header->depthCapacity; ++depthIndex) {
        FlashDisplayObject* display = GetRootDisplay(depthIndex);
        FLASHMATRIXF objectMatrix;

        if (display->placement == NULL)
            continue;

        currentDepth = (u16)depthIndex;
        FlashDefinition* definition = GetDisplayDefinition(*GetRootDisplay(depthIndex));
        FLASHCXFORM* colorTransform = GetPlacementColorTransform(*GetRootDisplay(depthIndex));
        flcalcConvFlashMatrix(&objectMatrix, &GetRootDisplay(depthIndex)->matrix);
        display->placementFlags = display->placementFlags | display->placement->flags;
        objectMatrix.tx += sprite->mX;
        objectMatrix.ty += sprite->mY;
        if (display->placementFlags & PLACE_OBJECT_MASK_BLEND)
            vectroGraphSetBlendMode(GSGFX_BLEND_SRC_COLOR, GSGFX_BLEND_INV_SRC_ALPHA);

        if (definition->kind & FLASH_DEFINITION_MORPH_SHAPE) {
            f32 ratio = GetRootDisplay(depthIndex)->morphRatio;

            DrawMorphShape(definition, ratio, NULL, objectMatrix, *colorTransform, display->placementFlags);
        }

        if (definition->kind & FLASH_DEFINITION_SPRITE) {
            _DEFINESPRITE* childSprite = (_DEFINESPRITE*)definition->data;

            ReplayCurrentFrame();

            DrawSprite(childSprite, &objectMatrix, colorTransform, (u16)depthIndex, display->placementFlags);
        }

        if (definition->kind & FLASH_DEFINITION_SHAPE) {
            u8 placementFlags = display->placementFlags;
            _DEFINESHAPE* shape = (_DEFINESHAPE*)definition->data;

            if (drawShapeEnabled)
                vectorGraph(resourceID, &shape->fills, &shape->lines, shape->records, NULL, &objectMatrix, colorTransform, placementFlags);
            shapeCount++;
        }

        if (definition->kind & FLASH_DEFINITION_EDIT_TEXT)
            DrawEditText(NULL, (_DEFINEEDITTEXT*)definition->data, &objectMatrix);

        if (definition->kind & FLASH_DEFINITION_TEXT)
            DrawText((_DEFINETEXT*)definition->data, NULL, &objectMatrix, colorTransform, display->placementFlags);
    }
}

struct FlashBitmapTag {
    u8 formatPrefix[2];
    u16 characterID;
    u8 formatData[12];
    GStexture* textureData;
};

static inline void RegisterBitmapTexture(FlashMenu* menu, FlashBitmapTag* bitmapData, GStexture* textureData, bool registerDefinitions)
{
    if (registerDefinitions && GStextureLoad(textureData) != NULL) {
        u16 characterID = bitmapData->characterID;
        for (s32 i = 0; i < FLASH_TEXTURE_BINDING_COUNT; ++i) {
            if (menu->textures[i].characterId == characterID)
                break;
            if (menu->textures[i].characterId == 0) {
                menu->textures[i].characterId = characterID;
                menu->textures[i].texture = textureData;
                break;
            }
        }
    }
}

static inline u16 GetSpriteDisplayFrame(const FlashMenu* menu, u16 spriteId)
{
    return menu->rootDisplay[menu->currentDepth].spriteFrames[spriteId];
}

static inline void ParseRemoveObject2Tag(FlashMenu* menu)
{
    u8* tagData = (u8*)menu->movie + menu->tagOffset;
    u16 depth = *(u16*)tagData;

    if (menu->spriteNesting != 0) {
        if (menu->spriteFrame <= GetSpriteDisplayFrame(menu, (u16)menu->currentSpriteId)) {
            FlashSpriteState* spriteState = &menu->sprites[menu->currentSpriteId];
            FlashDisplayObject* display = &spriteState->displayList[depth];

            display->previousPlacement = NULL;
            display->placement = NULL;
        }
    } else {
        menu->rootDisplay[depth].previousPlacement = NULL;
        menu->rootDisplay[depth].placement = NULL;
    }
}

static inline void ParseDefineEditTextTag(FlashMenu* menu)
{
    _DEFINEEDITTEXT* editText;
    u16 characterID;
    u16 flags;

    u8* tagData = (u8*)menu->movie + menu->tagOffset;
    editText = (_DEFINEEDITTEXT*)tagData;
    characterID = editText->characterID;
    flags = editText->flags;
    menu->definitions[characterID].kind = FLASH_DEFINITION_EDIT_TEXT;
    menu->definitions[characterID].data = tagData;
    if (flags & EDIT_TEXT_HAS_TEXT) {
        u16* text;

        if (menu->movie->tagTable == NULL && menu->fixPointers) {
            text = (u16*)((u8*)editText + (u32)editText->initialText);
            editText->initialText = text;
        } else
            text = editText->initialText;
        while (true) {
            if (*text == 0)
                break;
            text++;
        }
    }
}

static inline void ParseDefineSpriteTag(FlashMenu* menu)
{
    _DEFINESPRITE* sprite;
    u16 characterID;

    u8* tagData = (u8*)menu->movie + menu->tagOffset;
    sprite = (_DEFINESPRITE*)tagData;
    characterID = sprite->characterID;
    menu->definitions[characterID].kind = FLASH_DEFINITION_SPRITE;
    menu->definitions[characterID].data = tagData;
    menu->spriteNesting++;
    menu->currentSpriteId = sprite->characterID;
    menu->sprites[menu->currentSpriteId].frameCount = sprite->frameCount;
}

u8 FlashMenu::ParseTag(u32 tagID, u32 tagLength, bool ignorePlayFrame, bool, bool registerDefinitions)
{
    u8* tagData;
    FlashBitmapTag* bitmapData;
    u8 result;

    result = 0;
    if (tagID != stagEnd)
        tagOffset += sizeof(FlashTag);
    switch (tagID) {
    case stagEnd:
        spriteFrame = 0;
        if (--spriteNesting < 0) {
            result = 1;
        } else {
            tagOffset += sizeof(FlashTag);
        }
        break;

    case stagShowFrame: {
        u32 rawFrame;

        tagData = (u8*)movie + tagOffset;
        rawFrame = *(u32*)tagData;
        if (registerDefinitions && spriteNesting == 0)
            parseFrame++;
        u16 frame = (u16)rawFrame;

        if (spriteNesting != 0) {
            spriteFrame = frame;
        } else if (!ignorePlayFrame && frame > (u16)playFrame) {
            result = 1;
        }
        break;
    }

    case stagDefineShape:
        tagData = (u8*)movie + tagOffset;
        if (registerDefinitions)
            ParseDefineShapeSub((_DEFINESHAPE*)tagData);
        break;

    case stagDefineText: {
        u16 characterID;

        tagData = (u8*)movie + tagOffset;
        characterID = ((_DEFINETEXT*)tagData)->characterID;
        definitions[characterID].kind = FLASH_DEFINITION_TEXT;
        definitions[characterID].data = tagData;
        ParaseTextRecord((_DEFINETEXT*)tagData);
        break;
    }

    case stagDoAction: {
        tagData = (u8*)movie + tagOffset;
        _ACTIONRECORD** records = (_ACTIONRECORD**)tagData;
        _ACTIONRECORD* record;

        if (movie->tagTable == NULL && fixPointers) {
            record = (_ACTIONRECORD*)(tagData + (u32)*records);
            *records = record;
        } else
            record = *records;
        while (true) {
            if (record == NULL)
                break;
            if (record->data != NULL && movie->tagTable == NULL && fixPointers)
                record->data = (u8*)tagData + (u32)record->data;
            if (record->next != NULL)
                record = (_ACTIONRECORD*)FixPointer(tagData, (void**)&record->next);
            else
                record = record->next;
        }
        break;
    }

    case stagDefineBitsLossless: {
        bitmapData = (FlashBitmapTag*)((u8*)movie + OSRoundUp32B(tagOffset));
        GStexture* textureData;

        if (registerDefinitions) {
            if (movie->tagTable == NULL && fixPointers) {
                textureData = (GStexture*)((u8*)bitmapData + (u32)bitmapData->textureData);
                bitmapData->textureData = textureData;
            } else {
                textureData = bitmapData->textureData;
            }
            RegisterBitmapTexture(this, bitmapData, textureData, registerDefinitions);
        }
        break;
    }

    case stagDefineShape2:
        tagData = (u8*)movie + tagOffset;
        if (registerDefinitions)
            ParseDefineShapeSub((_DEFINESHAPE*)tagData);
        break;

    case stagPlaceObject2:
        ParsePlaceObject2(registerDefinitions);
        break;

    case stagRemoveObject2:
        ParseRemoveObject2Tag(this);
        break;

    case stagDefineShape3:
        tagData = (u8*)movie + tagOffset;
        if (registerDefinitions)
            ParseDefineShapeSub((_DEFINESHAPE*)tagData);
        break;

    case stagDefineText2: {
        _DEFINETEXT* text = (_DEFINETEXT*)((u8*)movie + tagOffset);
        u16 characterID = text->characterID;
        definitions[characterID].kind = FLASH_DEFINITION_TEXT;
        definitions[characterID].data = text;
        ParaseTextRecord(text);
        break;
    }

    case stagDefineBitsLossless2: {
        bitmapData = (FlashBitmapTag*)((u8*)movie + OSRoundUp32B(tagOffset));
        GStexture* textureData;

        if (registerDefinitions) {
            if (movie->tagTable == NULL && fixPointers) {
                textureData = (GStexture*)((u8*)bitmapData + (u32)bitmapData->textureData);
                bitmapData->textureData = textureData;
            } else {
                textureData = bitmapData->textureData;
            }
            RegisterBitmapTexture(this, bitmapData, textureData, registerDefinitions);
        }
        break;
    }

    case stagDefineEditText:
        ParseDefineEditTextTag(this);
        break;

    case stagDefineSprite:
        ParseDefineSpriteTag(this);
        break;

    case stagFrameLabel: {
        tagData = (u8*)movie + tagOffset;
        char** name = (char**)tagData;
        if (movie->tagTable == NULL && fixPointers)
            *name = (char*)(tagData + (u32)*name);
        if (registerDefinitions) {
            FlashFrameLabel* label = labels;

            if (label != NULL) {
                FlashFrameLabel* created;

                while (true) {
                    if (label->next == NULL) {
                        created = new FlashFrameLabel;
                        if (created != NULL) {
                            created->name = NULL;
                            created->next = NULL;
                        }
                        label->next = created;
                        FlashFrameLabel* next = label->next;
                        next->frame = (u16)parseFrame;
                        next->name = *name;
                        break;
                    }
                    label = label->next;
                }
            } else {
                FlashFrameLabel* created = new FlashFrameLabel;

                if (created != NULL) {
                    created->name = NULL;
                    created->next = NULL;
                }
                labels = created;
                labels->frame = (u16)parseFrame;
                labels->name = *name;
            }
        }
        break;
    }

    case stagDefineFont2:
        tagData = (u8*)movie + tagOffset;
        ParseDefineFont2Sub((_DEFINEFONT2*)tagData);
        break;

    case stagDefineMorphShape:
        tagData = (u8*)movie + tagOffset;
        ParseDefineMorphShapeSub((_DEFINEMORPHSHAPE*)tagData);
        break;
    }

    tagOffset += tagLength;
    return result;
}

void FlashMenu::ParsePlaceObject2(bool)
{
    ParsePlaceObject2Sub((_PLACEOBJECT2*)((u8*)movie + tagOffset));
}

u16 FlashMenu::GetFrameFromLabel(char* label)
{
    FlashFrameLabel* node;

    if (labels != NULL) {
        node = labels;
        while (true) {
            if (node == NULL)
                break;
            if (strcmp(label, node->name) == 0)
                return node->frame;
            node = node->next;
        }
    }

    return 0;
}

void FlashMenu::ParaseTextRecord(_DEFINETEXT* text)
{
    _TEXTRECORD* record;
    s32 count;
    s32 i;

    record = (_TEXTRECORD*)FixPointer(text, (void**)&text->records);

    while (true) {
        switch (record->code) {
        case TEXT_RECORD_NONE:
            break;

        case TEXT_RECORD_STYLE:
            FixPointer(text, (void**)&record->data);
            break;

        case TEXT_RECORD_GLYPH_RUN: {
            _TEXTGLYPHRUN* glyphRun = (_TEXTGLYPHRUN*)FixPointer(text, (void**)&record->data);
            FixPointer(text, (void**)&glyphRun->glyphs);
            count = glyphRun->glyphCount;
            for (i = 0; i < count; i++) {
            }
            break;
        }
        }

        if (record->next == NULL)
            return;
        record = (_TEXTRECORD*)FixPointer(text, (void**)&record->next);
    }
}

void FlashMenu::ParseDefineFont2Sub(_DEFINEFONT2* font)
{
    u16 glyphCount = font->glyphCount;
    u16 characterID = font->characterID;
    _DEFINESHAPE** glyphShapes;
    s32 i;

    definitions[characterID].kind = FLASH_DEFINITION_FONT;
    definitions[characterID].data = font;
    if (glyphCount == 0)
        return;

    if (font->advanceTable != NULL) {
        for (i = 0; i < glyphCount; i++) {
        }
    }

    glyphShapes = (_DEFINESHAPE**)FixPointer(font, (void**)&font->glyphShapes);

    for (i = 0; i < glyphCount; i++)
        ParseDefineShapeSub((_DEFINESHAPE*)FixPointer(font, (void**)&glyphShapes[i]));

    if (font->codeTable != NULL) {
        if (movie->tagTable == NULL && fixPointers)
            font->codeTable = (u8*)font + (u32)font->codeTable;
        for (i = 0; i < glyphCount; i++) {
        }
    }
}

static inline void ParseMorphGradient(const _MORPHGRADIENT* gradient)
{
    u16 recordCount = gradient->recordCount;

    for (s32 recordIndex = 0; recordIndex < recordCount; recordIndex++) {
    }
}

void FlashMenu::ParseDefineMorphShapeSub(_DEFINEMORPHSHAPE* morphShape)
{
    _MORPHFILLSTYLE* entry;
    s32 i;

    if ((u32)morphShape->morphFillCount != 0) {
        for (i = 0; i < morphShape->morphFillCount; i++) {
            entry = &((_MORPHFILLSTYLE*)FixPointer(morphShape, (void**)&morphShape->morphFillStyles))[i];
            if (entry->flags & FILL_STYLE_HAS_GRADIENT) {
                ParseMorphGradient(&entry->gradient);
            }
        }
    }

    FixPointer(morphShape, (void**)&morphShape->morphLineStyles);

    if ((u32)morphShape->morphLineCount != 0) {
        for (i = 0; i < morphShape->morphLineCount; i++) {
        }
    }

    FixPointer(morphShape, (void**)&morphShape->fills.styles);
    FixPointer(morphShape, (void**)&morphShape->lines.styles);

    ParseDefineShapeSub((_DEFINESHAPE*)FixPointer(morphShape, (void**)&morphShape->startShape));
    ParseDefineShapeSub((_DEFINESHAPE*)FixPointer(morphShape, (void**)&morphShape->endShape));
    ParseDefineShapeSub((_DEFINESHAPE*)FixPointer(morphShape, (void**)&morphShape->blendedShape));

    u32 characterID = morphShape->characterID;

    definitions[characterID].kind = FLASH_DEFINITION_MORPH_SHAPE;
    definitions[characterID].data = morphShape;
}

static inline void ApplyPlacement(FlashMenu* menu, _PLACEOBJECT2* placement)
{
    u32 depth = placement->depth;

    if (menu->spriteNesting != 0) {
        if (menu->spriteFrame <= GetSpriteDisplayFrame(menu, (u16)menu->currentSpriteId)) {
            FlashSpriteState* spriteState = &menu->sprites[menu->currentSpriteId];
            FlashDisplayObject* display = &spriteState->displayList[depth];
            display->previousPlacement = NULL;
            display->placement = placement;
        }
    } else {
        menu->rootDisplay[depth].previousPlacement = NULL;
        menu->rootDisplay[depth].placement = placement;
    }
}

static inline void ApplyPlacementCharacter(FlashMenu* menu, const _PLACEOBJECT2* tag)
{
    u16 characterId = (u16)tag->characterID;
    u32 depth = tag->depth;

    if (menu->spriteNesting != 0) {
        if (menu->spriteFrame <= GetSpriteDisplayFrame(menu, (u16)menu->currentSpriteId)) {
            FlashSpriteState* spriteState = &menu->sprites[menu->currentSpriteId];
            spriteState->displayList[depth].characterId = characterId;
        }
    } else {
        menu->rootDisplay[depth].characterId = characterId;
    }
}

static inline void ApplyPlacementMatrix(FlashMenu* menu, const _PLACEOBJECT2* tag)
{
    u32 depth = tag->depth;

    if (menu->spriteNesting != 0) {
        if (menu->spriteFrame <= GetSpriteDisplayFrame(menu, (u16)menu->currentSpriteId)) {
            FlashSpriteState* spriteState = &menu->sprites[menu->currentSpriteId];
            memcpy(&spriteState->displayList[depth].matrix, &tag->matrix, sizeof(tag->matrix));
        }
    } else {
        memcpy(&menu->rootDisplay[depth].matrix, &tag->matrix, sizeof(tag->matrix));
    }
}

static inline void ApplyPlacementColorTransform(FlashMenu* menu, const _PLACEOBJECT2* tag)
{
    u32 depth = tag->depth;

    if (menu->spriteNesting != 0) {
        if (menu->spriteFrame <= GetSpriteDisplayFrame(menu, (u16)menu->currentSpriteId)) {
            FlashSpriteState* spriteState = &menu->sprites[menu->currentSpriteId];
            memcpy(&spriteState->displayList[depth].colorTransform, &tag->colorTransform, sizeof(tag->colorTransform));
        }
    } else {
        memcpy(&menu->rootDisplay[depth].colorTransform, &tag->colorTransform, sizeof(tag->colorTransform));
    }
}

static inline void ApplyPlacementRatio(FlashMenu* menu, const _PLACEOBJECT2* tag)
{
    const f32 ratioScale = 65536.0f;
    u32 ratio = tag->ratio;
    u32 depth = tag->depth;

    if (menu->spriteNesting != 0) {
        if (menu->spriteFrame <= GetSpriteDisplayFrame(menu, (u16)menu->currentSpriteId)) {
            FlashSpriteState* spriteState = &menu->sprites[menu->currentSpriteId];
            FlashDisplayObject* display = &spriteState->displayList[depth];
            display->morphRatio = (f32)ratio / ratioScale;
        }
    } else {
        menu->rootDisplay[depth].morphRatio = (f32)ratio / ratioScale;
    }
}

void FlashMenu::ParsePlaceObject2Sub(_PLACEOBJECT2* placeObject)
{
    u8 flags = placeObject->flags;

    ApplyPlacement(this, placeObject);

    if (flags & PLACE_OBJECT_HAS_CHARACTER) {
        ApplyPlacementCharacter(this, placeObject);
    }

    if (flags & PLACE_OBJECT_HAS_MATRIX) {
        ApplyPlacementMatrix(this, placeObject);
    }

    if (flags & PLACE_OBJECT_HAS_COLOR_TRANSFORM) {
        ApplyPlacementColorTransform(this, placeObject);
    }

    if (flags & PLACE_OBJECT_HAS_RATIO) {
        ApplyPlacementRatio(this, placeObject);
    }

    if ((flags & PLACE_OBJECT_HAS_NAME) && movie->tagTable == NULL && fixPointers) {
        placeObject->name = (char*)((u8*)placeObject + (u32)placeObject->name);
    }
}

static inline bool IsHorizontalEdge(s32 deltaX, s32 deltaY)
{
    if (deltaX != 0 && deltaY == 0)
        return true;
    return false;
}

void FlashMenu::ParseDefineShapeSub(_DEFINESHAPE* shape)
{
    s32 gradientFlag;
    s32 recordCount;
    _FILLSTYLE* fillStyle;
    s32 fillCount;
    s32 i;
    _SHAPERECORD* record;

    fillCount = shape->fills.count;
    fillStyle = (_FILLSTYLE*)FixPointer(shape, (void**)&shape->fills.styles);
    gradientFlag = fillStyle->flags & FILL_STYLE_HAS_GRADIENT;

    for (i = 0; i < fillCount; i++) {
        if (gradientFlag) {
            s32 j;

            recordCount = fillStyle->gradient.recordCount;

            for (j = 0; j < recordCount; j++) {}
        }
        fillStyle++;
    }

    s32 lineCount = shape->lines.count;

    FixPointer(shape, (void**)&shape->lines.styles);
    for (s32 j = 0; j < lineCount; j++) {
    }

    record = (_SHAPERECORD*)FixPointer(shape, (void**)&shape->records);

    {
        u32 characterID = shape->characterID;

        definitions[characterID].kind = FLASH_DEFINITION_SHAPE;
        definitions[characterID].data = shape;
    }

    while (true) {
        if (record->next == NULL)
            break;
        switch (record->code) {
        case SHAPE_RECORD_STYLE_CHANGE: {
            _STYLECHANGERECORD* styleChange;

            styleChange = (_STYLECHANGERECORD*)FixPointer(shape, &record->data);
            if (styleChange->flags & SHAPE_STYLE_NEW_STYLES) {
                s32 j;
                s32 newFillCount = styleChange->fillCount;

                fillStyle = (_FILLSTYLE*)FixPointer(shape, (void**)&styleChange->fills);
                for (j = 0; j < newFillCount; j++, fillStyle++) {
                }

                s32 newLineCount = styleChange->lineCount;

                FixPointer(shape, (void**)&styleChange->lines);
                for (j = 0; j < newLineCount; j++) {
                }
            }
            break;
        }

        case SHAPE_RECORD_STRAIGHT_EDGE: {
            _STRAIGHTEDGERECORD* edge;

            edge = (_STRAIGHTEDGERECORD*)FixPointer(shape, &record->data);
            s32 deltaX = edge->deltaX;
            s32 deltaY = edge->deltaY;

            if (!IsHorizontalEdge(deltaX, deltaY))
                break;
            break;
        }

        case SHAPE_RECORD_END:
            break;

        case SHAPE_RECORD_CURVED_EDGE:
            FixPointer(shape, &record->data);
            break;
        }

        record = (_SHAPERECORD*)FixPointer(shape, (void**)&record->next);
    }
}

void FlashMenu::BlendShapeRecord(_SHAPERECORD* result, _SHAPERECORD* start, _SHAPERECORD* end, f32 ratio)
{
    bool doBlend = true;
    bool holdEndRecord = false;

    do {
        switch (start->code) {
        case SHAPE_RECORD_END:
            doBlend = false;
            break;

        case SHAPE_RECORD_STYLE_CHANGE: {
            _STYLECHANGERECORD* startData = (_STYLECHANGERECORD*)start->data;
            _STYLECHANGERECORD* endData = (_STYLECHANGERECORD*)end->data;
            _STYLECHANGERECORD* resultData = (_STYLECHANGERECORD*)result->data;

            if ((startData->flags & SHAPE_STYLE_MOVE_TO) != 0) {
                resultData->moveX = flcalcBlend(startData->moveX, endData->moveX, ratio);
                resultData->moveY = flcalcBlend(startData->moveY, endData->moveY, ratio);
                if (end->code != SHAPE_RECORD_STYLE_CHANGE)
                    holdEndRecord = true;
            } else {
                holdEndRecord = true;
            }
            break;
        }

        case SHAPE_RECORD_STRAIGHT_EDGE: {
            _STRAIGHTEDGERECORD* startData = (_STRAIGHTEDGERECORD*)start->data;
            _STRAIGHTEDGERECORD* endData = (_STRAIGHTEDGERECORD*)end->data;
            _STRAIGHTEDGERECORD* resultData = (_STRAIGHTEDGERECORD*)result->data;

            resultData->deltaX = flcalcBlend(startData->deltaX, endData->deltaX, ratio);
            resultData->deltaY = flcalcBlend(startData->deltaY, endData->deltaY, ratio);
            break;
        }

        case SHAPE_RECORD_CURVED_EDGE: {
            _CURVEDEDGERECORD* startData = (_CURVEDEDGERECORD*)start->data;
            _CURVEDEDGERECORD* endData = (_CURVEDEDGERECORD*)end->data;
            _CURVEDEDGERECORD* resultData = (_CURVEDEDGERECORD*)result->data;

            resultData->controlDeltaX = flcalcBlend(startData->controlDeltaX, endData->controlDeltaX, ratio);
            resultData->controlDeltaY = flcalcBlend(startData->controlDeltaY, endData->controlDeltaY, ratio);
            resultData->anchorDeltaX = flcalcBlend(startData->anchorDeltaX, endData->anchorDeltaX, ratio);
            resultData->anchorDeltaY = flcalcBlend(startData->anchorDeltaY, endData->anchorDeltaY, ratio);
            break;
        }
        }

        start = start->next;
        result = result->next;
        if (!holdEndRecord)
            end = end->next;
        holdEndRecord = false;
        if (start->next == NULL)
            doBlend = false;
    } while (doBlend);
}

u32 FlashMenu::GetPlayFrame()
{
    return playFrame;
}

void FlashMenu::SetPlayFrame(u32 frame)
{
    playFrame = frame;
}
