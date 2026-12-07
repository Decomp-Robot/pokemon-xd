#ifndef GSSND_H
#define GSSND_H

#include <GSsndPlayback.h>
#include <GSAPI/GSsnd/sndData.h>
#include <bool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Position or direction handed to the emitter and listener calls, and handed
   on to the MusyX 3-D layer as SND_FVECTOR. */
typedef struct {
    float x;
    float y;
    float z;
} GSsndVec3;

/* Emitter and listener blocks of the engine; only the engine fills them in. */
typedef struct GSsndEmitter GSsndEmitter;
typedef struct GSsndListener GSsndListener;

enum {
    GSSND_OUTPUTMODE_MONO = 0,
    GSSND_OUTPUTMODE_STEREO = 1,
    GSSND_OUTPUTMODE_SURROUND = 2
};

unsigned char GSsndInit(unsigned long musicCount, unsigned long stackSize,
                        unsigned long effectCount, unsigned long listenerCount,
                        unsigned long emitterCount);
void GSsndQuit(void);
long GSsndGetOutputMode(void);
void GSsndSetOutputMode(long mode);
unsigned long GSsndOpen(unsigned long soundID, unsigned long resourceGroup,
                        unsigned long resourceID);

/* Set once the stream layer is up. */
extern unsigned char gSoundStreamReady;

void GSsndUpdateSettingsReverbHI(unsigned long preset);
void GSsndSetVolume(long volume, long time, unsigned long music, unsigned long effects);


void GSsndStreamPostFunc(unsigned long fileNo, unsigned long arg);
void* GSsndStreamPreFunc(unsigned long fileNo);
long _sndStreamGetSndID(unsigned long fileNo);
unsigned char _sndStreamGetValid(unsigned long fileNo);
void _sndStreamVolume(unsigned char volume, unsigned short time, unsigned long fileNo, unsigned char mode);

#ifdef __cplusplus
}
#endif

#define GSSND_INVALID_ID 0xFFFFFFFF

enum GSsndStatus {
    GSSND_CLOSED = 0,
    GSSND_PLAYING = 2,
    GSSND_PAUSED = 3,
    GS_SOUND_STOPPED = GSSND_CLOSED,
    GS_SOUND_PLAYING = GSSND_PLAYING
};


enum {
    GSSND_VOLUME_STACK_CAPACITY = 3,
    GSSND_PAUSE_EXEMPT_SOUND = 8,
    GSSND_MAX_VOLUME = 127,
    GSSND_DEFAULT_SE_VOLUME = 100,
    GSSND_REVERB_PRESET_MASK = 15
};

typedef struct {
    unsigned char count;
    unsigned char volume[GSSND_VOLUME_STACK_CAPACITY];
} GSsndVolumeStack;

struct GSsndWork {
    unsigned char inUse;
    unsigned char volume;
    unsigned char pan;      // 0x02: pan the sound effect is started with
    unsigned char unk03;    // 0x03: unknown purpose; initialized to 64
    unsigned char volumeCount;
    unsigned char volumeStack[GSSND_VOLUME_STACK_CAPACITY];
    unsigned long playbackID;
    unsigned long resourceGroup;
    unsigned long resourceID;
};


#ifdef __cplusplus
extern "C" {
#endif

typedef struct GSdvdFile GSdvdFile;
typedef struct SND_AUX_REVERBHI SND_AUX_REVERBHI;

extern unsigned long _sndDaemonHDL;
extern unsigned long _SampleDataFileOffset;
extern GSdvdFile* _SampleDataFileInfo;
extern void* _SampleDataUploadBuffer;
extern GSsndEmitter* _sndEmitter;
extern unsigned long _maxEmitter;
extern GSsndListener* _sndListener;
extern unsigned long _maxListener;
extern unsigned char* _sndStack;
extern unsigned long _maxStack;
extern GSsndWork* _sndWork;
extern unsigned long _maxSndWork;
extern unsigned long _revH_now_parm_id;
extern SND_AUX_REVERBHI _revH;

extern unsigned long _maxSoundID;

void _sndDaemon(void);
unsigned char GSsndCheckEnv(long soundID);
unsigned char GSsndCheckStream(long soundID);
unsigned char GSsndCheckSE(long soundID);
void GSsndSetPushVolumeID(long soundID, GSsndVolumeStack* stack);
void GSsndGetPushVolumeID(long soundID, GSsndVolumeStack* stack);
long GSsndGetVolume(long soundID);
unsigned long GSsndPopVolumeID(unsigned long soundID, long time);
unsigned long GSsndPushVolumeID(unsigned long soundID, long time, long volume);
bool GSsndCheckEmitter(GSsndEmitter* emitter);
bool GSsndUpdateEmitter(GSsndEmitter* emitter, GSsndVec3* position);
bool GSsndFreeEmitter(GSsndEmitter* emitter);
GSsndEmitter* GSsndCreateEmitter(long soundID, GSsndVec3* position);
GSsndEmitter* GSsndCreateEmitterParam(long soundID, GSsndVec3* position, GSsndVec3* velocity,
                                      float maxDistance, float compression,
                                      unsigned char maxVolume, unsigned char minVolume);
unsigned char GSsndUpdateListenerParam(GSsndListener* listener, GSsndVec3* position,
                                       GSsndVec3* heading, GSsndVec3* up);
unsigned char GSsndFreeListener(GSsndListener* listener);
GSsndListener* GSsndCreateListener(GSsndVec3* position);
GSsndListener* GSsndCreateListenerParam(GSsndVec3* position, GSsndVec3* velocity,
                                        GSsndVec3* heading, GSsndVec3* up, float frontDistance,
                                        float backDistance, float soundSpeed, unsigned char volume);
unsigned long GSsndSetOriginalVolume(long soundID, long time, long volume);
void GSsndOpenWaveDVD(unsigned long waveID, unsigned long dvdFileID, unsigned long sampleOffset,
                      unsigned long resourceGroup, unsigned long poolResID,
                      unsigned long projectResID, unsigned long sampDirResID);

#ifdef __cplusplus
}
#endif

#endif
