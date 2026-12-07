#ifndef GSAPI_SNDSTREAM_H
#define GSAPI_SNDSTREAM_H

#include <GSAPI/GSfsys/GSfsys.h>
#include <musyx/musyx.h>

#ifdef __cplusplus
extern "C" {
#endif

enum GSsndStreamState {
    GSSND_STREAM_FREE,
    GSSND_STREAM_OPEN,
    GSSND_STREAM_READY,
    GSSND_STREAM_START,
    GSSND_STREAM_UNK4,
    GSSND_STREAM_STARTED,
    GSSND_STREAM_ACTIVATE,
    GSSND_STREAM_UNK7,
    GSSND_STREAM_ACTIVATED,
    GSSND_STREAM_PLAYING,
    GSSND_STREAM_CLOSE,
    GSSND_STREAM_CLOSED,
    GSSND_STREAM_RESTART,
    GSSND_STREAM_DEACTIVATE
};

enum GSsndStreamFadeMode {
    GSSND_STREAM_FADE_VOLUME,
    GSSND_STREAM_FADE_STOP,
    GSSND_STREAM_FADE_PAUSE,
    GSSND_STREAM_FADE_MUTE
};

enum GSsndStreamChannel {
    GSSND_STREAM_LEFT,
    GSSND_STREAM_RIGHT,
    GSSND_STREAM_CHANNEL_COUNT
};

enum GSsndStreamBufferState {
    GSSND_BUFFER_UNUSED,
    GSSND_BUFFER_READY,
    GSSND_BUFFER_READING,
    GSSND_BUFFER_STAGED,
    GSSND_BUFFER_COPYING
};

enum GSsndStreamAramState {
    GSSND_ARAM_EMPTY,
    GSSND_ARAM_FILLED
};

#define SND_STREAM_ADPCM_HEADER_NIBBLES (2 * SND_STREAM_ADPCM_BLKBYTES - SND_STREAM_ADPCM_BLKSIZE)

typedef struct {
    SND_ADPCMSTREAM_INFO adpcmInfo;
    u16 gain;
    u16 predScale;
    s16 yn1;
    s16 yn2;
    u16 loopPredScale;
    s16 loopYn1;
    s16 loopYn2;
    u8 aramState[2];
    u32 halfWriteOffset[2];
    u32 stagingReadOffset;
    enum GSsndStreamBufferState state;
} GSsndStreamBuffer;

typedef struct GSsndStreamHeader {
    u32 magic;
    u32 version;
    u32 sampleRate;
    u32 sampleCount;
    u32 dataSizeNibbles;
    u32 channelCount;
    u32 interleaveSize;
    long loopFlag;
    u32 loopStartNibble;
    u32 loopEndNibble;
    u32 playbackEndNibble;
    u8 reserved[5];
    u8 loopReached;
    u8 aramUpdated[GSSND_STREAM_CHANNEL_COUNT];
    u32 loopStartSampleAligned;
    u32 loopEndSampleAligned;
    u32 playbackEndSample;
    GSsndStreamBuffer buffer[GSSND_STREAM_CHANNEL_COUNT];
} GSsndStreamHeader;

typedef struct GSsndStream {
    struct GSsndStream* next;
    struct GSsndStream* chain;
    enum GSsndStreamState state;
    SND_STREAMID streamID;
    u8* sampleBuffer;
    u32 bufferSize;
    u32 samples;
    u32 readSamplePosition;
    u32 playbackSamplePosition;
    u32 fileReadOffset;
    u32 fileNo;
    u32 argument;
    u32 soundID;
    u16 time;
    u8 mode;
    u8 volume;
    u8 volumeTarget;
    u8 fadeStep;
    u8 volumeStart;
    u8 bufferIndex;
    u8 channelReadComplete;
    u8 muted;
    u8 driveUnavailable;
    u8 halfIndex;
    GSsndStreamHeader header;
} GSsndStream;

extern GSsndStream* _sndStreaming;
extern u32 _maxStreaming;

void _sndStreamDaemon(GSsndStream* stream);
void _sndStreamPrepareGetData(GSsndStream* stream);
void _sndStreamPrepareGetData_Exec(GSsndStream* stream, GSsndStream* target, u8 halfIndex);
void _sndStreamPrepareGetData_GetOldData(GSsndStream* stream, GSsndStream* target, u8 halfIndex);
void _sndStreamPrepareGetData_GetNewData(GSsndStream* stream, GSsndStream* target, u8 halfIndex);
void _sndStreamPrepareGetDataCallback(long fileMode, void* context, long argument);
void _sndStreamPrepareGetDataCallback_Exec(GSsndStream* stream, GSsndStream* target,
                                           GSsndStreamBuffer* buffer, u32 headerPos, u8 halfIndex);
u32 _sndStreamNibble_GetHeaderPos(u32 nibbles);
u32 _sndStreamNibble_HeaderOFF2ON(u32 nibbles);
u32 _sndStreamNibble_HeaderON2OFF(u32 nibbles);
u32 _sndStreamGetData(GSsndStream* stream, GSfsysReadCallback callback);
void _sndStreamGetDataCallback_START(long fileMode, void* context, long argument);
void _sndStreamGetDataCallback_ACTIVATE(long fileMode, void* context, long argument);
void _sndStreamGetDataCallback_EXEC_UPDATE(long fileMode, void* context, long argument);
u32 _sndStreamCallback(void* buffer1, u32 len1, void* buffer2, u32 len2, u32 user);
void _sndStreamFadePostProcess(GSsndStream* stream);
void _sndStreamCtrl(GSsndStream* stream, u8 mode);
void _sndStreamARAMUpdate(GSsndStream* stream, GSsndStreamBuffer* buffer);

#ifdef __cplusplus
}
#endif

#endif
