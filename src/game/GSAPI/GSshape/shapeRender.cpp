#include <GSshapeRender.h>
#include <GScamera.h>

u32 g_instancedMemorySizeAll;

void GsShapeRender::ExecuteFreeInstance() {
    if (mReleasedBuffer == mCurrentBuffer) {
        mCurrentBuffer = !mCurrentBuffer;
        FreeInstance();
        mCurrentBuffer = !mCurrentBuffer;
    }
    FreeInstance();
    mReleasedBuffer = mCurrentBuffer;
}

void GsShapeRender::SwapBuffers() {
    mCurrentBuffer = !mCurrentBuffer;
    ExecuteFreeInstance();
}

GSgfxLayerID GsShapeRender::GetLayerId() const { return mLayerId; }

u32 GsShapeRender::GetInstancedMemorySizeAll() { return mInstancedMemorySize; }

u32 GsShapeRender::GetUsedMemorySizeAll() { return mUsedMemorySize; }

void GsShapeRender::FreeShapeRenderDrawBuffer(s16 instance) {
    if (instance < 0 || instance >= 256) {
        return;
    }

    u8 nextBuffer = !mCurrentBuffer;
    if (mFreeTokenCount[nextBuffer] >= 256) {
        mCurrentBuffer = !mCurrentBuffer;
        FreeInstance();
        mCurrentBuffer = !mCurrentBuffer;
    }
    mFreeToken[nextBuffer][mFreeTokenCount[nextBuffer]] = instance;
    mFreeTokenCount[nextBuffer]++;
}

s16 GsShapeRender::CreateShapeRenderDrawBuffer() {
    FreeInstance();

    u16 slot;
    for (slot = 0; slot < 256; slot++) {
        if (mInstanceUsed[mNextInstance] == 0) {
            mInstanceUsed[mNextInstance] = 1;
            break;
        }
        mNextInstance++;
        if (mNextInstance >= 256) {
            mNextInstance = 0;
        }
    }
    if (slot == 256) {
        return -1;
    }
    if (mUsedInstanceCount >= 256) {
        return -1;
    }
    mUsedInstanceCount++;

    for (u16 object = 0; object < mObjectCount; object++) {
        if (mObjects[object].CreateShapeDrawBuffer(mNextInstance) == 0) {
            for (s32 j = 0; j < object; j++) {
                if (mObjects[j].FreeShapeDrawBuffer(mNextInstance) == 1) {
                    tagGsFilePrimObjectEntry *entry = mObjects->mEntry;
                    u32 size = entry->mVertexCount
                        * (sizeof(GSvec) + sizeof(tagGScol4ub) + entry->mTextureCount * sizeof(GSvec2))
                        * 2;
                    mInstancedMemorySize -= size;
                    g_instancedMemorySizeAll -= size;
                }
            }
            return -1;
        }
        tagGsFilePrimObjectEntry *entry = mObjects->mEntry;
        u32 size = entry->mVertexCount
            * (sizeof(GSvec) + sizeof(tagGScol4ub) + entry->mTextureCount * sizeof(GSvec2)) * 2;
        mInstancedMemorySize += size;
        g_instancedMemorySizeAll += size;
    }
    return mNextInstance;
}

static inline u8 IsShapeBillboard(u8 mode) {
    return mode >= GS_SHAPE_BILLBOARD_SCREEN_ALIGNED && mode <= GS_SHAPE_BILLBOARD_CAMERA_FACING;
}

void GsShapeRender::Render(s16 instance, GSgfxLayerID layerId) {
    if (!mEnable)
        return;
    if (mCurrentFrame >= mShapeData->mFrameCount)
        return;

    GSgfxLayer* layer = GSgfxLayerFindByID(layerId);
    const f32 defaultNearClip = 0.1f;
    f32 fov, aspect, near, farPlane;
    near = defaultNearClip;
    _GScamera* camera = GScameraGetActiveCamera();
    if (camera != NULL)
        GScameraGetPerspective(camera, &fov, &aspect, &near, &farPlane);

    GSmtx* matrix = layer->mMatrixStack->currentMatrix();
    if (matrix == NULL)
        return;

    s32 i;
    for (i = 0; i < mKeyCount; i++) {
        GsKeyObject* key = &mKeys[i];
        tagGsFilePrim* filePrim = key->mFilePrim;
        GsShapeObject* object = &mObjects[filePrim->mObjectIndex];
        tagGsFilePrimObjectEntry* entry = object->mEntry;
        if (entry->mVisible == 0 || key->mVisible == 0)
            continue;

        bool billboard = IsShapeBillboard(entry->mBillboardMode);
        if (billboard == true)
            object->MakeMatrixBillboard(matrix, near);
        GSmtx* shapeMatrix = billboard == true ? &object->mShapeMatrix : matrix;

        if (entry->mLightMode != GS_SHAPE_LIGHT_NONE && object->mEntry->mNormals != NULL) {
            tagGsFilePrimKeyFrame* current;
            tagGsFilePrimKeyFrame* next;
            f32 time;
            if (!key->GetFrameInterval(mCurrentFrame, current, next, time))
                continue;
            if (filePrim->mVertexColorMode == GS_SHAPE_VERTEX_COLOR_ANIMATED) {
                if (filePrim->mAlphaSource == GS_SHAPE_ALPHA_UNIFORM) {
                    tagGScol4ub color = key->GetShapeColor(current, next, time);
                    object->SetVertexColorSpecify(color, false);
                } else {
                    f32 alpha =
                        key->GetShapeColorAlpha(current, next, time);
                    u8 gradationSelect;
                    key->GetGradationParameter(&gradationSelect, mGradationParameter,
                                               current, next, time);
                    object->SetVertexColorGradation(
                        gradationSelect, mGradationParameter, entry->mStateMode,
                        alpha, false);
                }
            } else {
                object->SetVertexColorAlpha(filePrim->mAlphaSource,
                                            entry->mStateMode,
                                            key->GetShapeColorAlpha(current, next, time),
                                            false);
            }
            object->ShadeVertexColor(&key->mWorkMatrix, &key->mMatrix,
                                     shapeMatrix, near, filePrim->mEnableRadius != 0);
        }

        if (entry->mStateMode == GS_SHAPE_STATE_REFRACTION && entry->mTextureCount != 0) {
            tagGsFilePrimKeyFrame* current;
            tagGsFilePrimKeyFrame* next;
            f32 time;
            if (!key->GetFrameInterval(mCurrentFrame, current, next, time))
                continue;
            GSvec2 offset = key->GetTextureOffset(current, next, time, 0);
            GSvec2 scale = key->GetTextureScale(current, next, time, 0);
            offset.x *= scale.x;
            offset.y *= scale.y;
            object->RefractTextureCoord(offset.x, offset.y, &key->mWorkMatrix,
                                        &key->mMatrix, shapeMatrix, near);
        }
    }

    const GSgfxTgenSrc texGenSources[] = {
        GS_GFX_TGEN_SRC_TEX0, GS_GFX_TGEN_SRC_TEX1, GS_GFX_TGEN_SRC_TEX2, GS_GFX_TGEN_SRC_TEX3,
        GS_GFX_TGEN_SRC_TEX4, GS_GFX_TGEN_SRC_TEX5, GS_GFX_TGEN_SRC_TEX6, GS_GFX_TGEN_SRC_TEX7
    };
    GsKeyObject* key;
    GsShapeObject* object;
    tagGsFilePrimObjectEntry* entry;
    u8 texCount;
    for (i = 0; i < mKeyCount; i++) {
        key = &mKeys[i];
        object = &mObjects[key->mFilePrim->mObjectIndex];
        entry = object->mEntry;
        if (entry->mVisible == 0 || key->mVisible == 0)
            continue;

        texCount = entry->mTextureCount;
        if (texCount != 0) {
            layer->setRenderStateAndSelect(&object->mVertexFormat);
            layer->tunitCount(object->mLayerCount);
            layer->tunitKColor(GSGFX_KREG0, *(GScolor*)&object->mTextureColors[0].mColor);
            layer->tunitKColor(GSGFX_KREG1, *(GScolor*)&object->mTextureColors[0].mLowColor);
            layer->tunitKColor(GSGFX_KREG2, *(GScolor*)&object->mTextureColors[1].mColor);
            layer->tunitKColor(GSGFX_KREG3, *(GScolor*)&object->mTextureColors[1].mLowColor);
        } else {
            layer->setRenderStateAndSelect(&object->mVertexFormat);
        }
        object->SetStateMode(layer);

        if (entry->mStateMode == GS_SHAPE_STATE_REFRACTION && mBlendTexture != NULL)
            layer->textureCopy(layer->mCurrentPass, mBlendTexture, false, NULL,
                               false, false, false);

        object->SetStateTexture(
            layer, mTextures,
            entry->mStateMode == GS_SHAPE_STATE_REFRACTION ? mBlendTexture : NULL);

        for (u8 texNo = 0; texNo < texCount; texNo++) {
            layer->tgenFunc(texNo, GS_GFX_TGEN_MTX2X4, texGenSources[texNo],
                            &key->mTextureMatrices[texNo], false, NULL);
        }

        bool billboard = IsShapeBillboard(entry->mBillboardMode);
        if (billboard == true)
            layer->mMatrixStack->push(&object->mShapeMatrix);
        layer->mMatrixStack->pushMult(&key->mWorkMatrix);
        layer->mMatrixStack->pushMult(&key->mMatrix);
        object->CallDisplayListShape(layer, instance, mCurrentBuffer);
        layer->mMatrixStack->pop();
        layer->mMatrixStack->pop();
        if (billboard == true)
            layer->mMatrixStack->pop();

        if (texCount != 0)
            layer->tunitCount(1);
    }

    const s32 instanceLimit = sizeof(mToken[0]) / sizeof(mToken[0][0]);
    if (instance >= 0 && instance < instanceLimit) {
        u16 token = GSgfxTokenMark();
        mToken[mCurrentBuffer][instance] = token;
    }
}
