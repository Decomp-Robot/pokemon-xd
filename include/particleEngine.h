#ifndef PARTICLE_ENGINE_H
#define PARTICLE_ENGINE_H

#include <types.h>
#include <GSgfx.h>
#include <GScamera.h>

#include <peBank.h>

enum ParticleEngineBlendMode {
    PE_BLEND_MODE_ALPHA,
    PE_BLEND_MODE_SUBTRACT,
    PE_BLEND_MODE_ALPHA_INVERSE,
    PE_BLEND_MODE_OPAQUE,
    PE_BLEND_MODE_LOGIC_INVAND,
    PE_BLEND_MODE_LOGIC_OR,
    PE_BLEND_MODE_LOGIC_AND,
    PE_BLEND_MODE_LOGIC_XOR
};

extern "C" {

void particleEngineSetupTexture(u8 slot, GStexture *texture, u32 wrapS, u32 wrapT,
                                u32 minFilter, u32 magFilter);
void particleEngineSetupBlendMode(ParticleEngineBlendMode mode);
void particleEngineSetupTevStages(u8 forceUpdate, bool extended, bool modulate);
bool particleEnginePrepareRender(_GScamera *camera);
bool particleEnginePrepareUpdate(_GScamera *camera);
void particleEngineSetDefaultRenderState(u8 restore);
void particleEngineInit(void);
void particleEngineUpdate(f32 delta);
void particleEnginePostUpdate(void);
void particleEngineRender(GSgfxLayer *layer);

}  // extern "C"

extern _peBank *g_particleBanks;
extern _GScamera *g_Camera;
extern GSmtx *g_CameraMatrix;
extern GSgfxLayer *g_current_layer;
extern GSgfxLayerPass g_render_pass;

struct peMemoryStats {
    u32 emitParameterBytes;
    u32 containerBytes;
    u32 nodeBytes;
    u32 renderDataBytes;
    u32 shapeBytes;
    u32 totalBytes;
    u32 reserved18[3];
};

extern peMemoryStats g_particle_debug_stats;
extern GSvec g_CameraPosition;
extern GSvec g_CameraLookDir;
extern GSvec g_CameraUpDir;
extern GSvec g_CameraSideDir;
extern GSgfxVF g_vertex_format;
extern GSgfxVF g_ext_vertex_format;

#endif
