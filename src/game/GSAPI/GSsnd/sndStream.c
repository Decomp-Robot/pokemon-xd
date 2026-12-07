#include <string.h>
#include <dolphin/os.h>

#include <GSAPI/GSsnd/sndData.h>
#include <GSAPI/GSsnd/sndStream.h>

#define SND_STREAM_HALF_SIZE 32768
#define SND_STREAM_HALF_NIBBLES (SND_STREAM_HALF_SIZE * 2)
#define SND_STREAM_STAGING_OFFSET (SND_STREAM_HALF_SIZE * 2)
#define SND_STREAM_DATA_SIZE_MASK 0x3FFFFFFE

void _sndStreamPrepareGetData(GSsndStream* stream)
{
    GSsndStream* target;
    u32 level;

    level = OSDisableInterrupts();
    if (stream->next != 0) {
        target = stream->next;
    } else {
        target = stream;
    }
    if (target->header.buffer[stream->bufferIndex].aramState[stream->halfIndex] == GSSND_ARAM_EMPTY) {
        _sndStreamPrepareGetData_Exec(stream, target, stream->halfIndex);
    }
    OSRestoreInterrupts(level);
}

void _sndStreamPrepareGetData_Exec(GSsndStream* stream, GSsndStream* target, u8 halfIndex)
{
    switch (target->header.buffer[stream->bufferIndex].state) {
    case GSSND_BUFFER_READY:
        _sndStreamPrepareGetData_GetNewData(stream, target, halfIndex);
        break;
    case GSSND_BUFFER_STAGED:
        _sndStreamPrepareGetData_GetOldData(stream, target, halfIndex);
        break;
    }
}

void _sndStreamPrepareGetData_GetOldData(GSsndStream* stream, GSsndStream* target, u8 halfIndex)
{
    GSsndStreamBuffer* buffer = &target->header.buffer[stream->bufferIndex];

    buffer->state = GSSND_BUFFER_COPYING;
    _sndStreamPrepareGetDataCallback_Exec(stream, target, buffer, buffer->stagingReadOffset,
                                          halfIndex);
}

void _sndStreamPrepareGetData_GetNewData(GSsndStream* stream, GSsndStream* target, u8 halfIndex)
{
    GSsndStreamBuffer* buffer = &target->header.buffer[stream->bufferIndex];
    u8* staging;
    enum GSsndStreamBufferState state;
    u32 offset;

    state = buffer->state;
    buffer->state = GSSND_BUFFER_READING;
    staging = stream->sampleBuffer + SND_STREAM_STAGING_OFFSET;
    if (stream->next != 0) {
        offset = target->fileReadOffset + stream->bufferSize / 2;
    } else {
        offset = target->fileReadOffset;
    }
    if (target->header.loopFlag == 0 && stream->readSamplePosition >= target->header.sampleCount) {
        memset(staging, 0, SND_STREAM_HALF_SIZE);
        _sndStreamPrepareGetDataCallback(0, (void*)halfIndex, (long)stream);
        return;
    }
    if (GSfsysStreamGetData(target->fileNo, target->argument, staging, SND_STREAM_HALF_SIZE, offset,
                            _sndStreamPrepareGetDataCallback, (void*)halfIndex, (long)stream) == 0) {
        buffer->state = state;
    }
}

void _sndStreamPrepareGetDataCallback(long fileMode, void* context, long argument)
{
    GSsndStream* stream = (GSsndStream*)argument;
    GSsndStream* target;
    GSsndStream* partner;
    GSsndStreamBuffer* buffer;
    u32 pos;
    u32 headerPos;
    u32 readEnd;
    u32 loopStart;
    u8 halfIndex;

    halfIndex = (u8)context;
    if (stream->next != 0) {
        target = stream->next;
        partner = stream;
    } else {
        target = stream;
        partner = stream->chain;
    }
    buffer = &target->header.buffer[stream->bufferIndex];
    pos = _sndStreamNibble_HeaderOFF2ON(stream->readSamplePosition);
    readEnd = pos + SND_STREAM_HALF_NIBBLES;
    if (target->header.loopFlag == 1 && target->header.loopReached == 1 &&
        pos <= (loopStart = target->header.loopStartNibble - SND_STREAM_ADPCM_HEADER_NIBBLES) &&
        loopStart < readEnd) {
        headerPos = _sndStreamNibble_GetHeaderPos((u16)loopStart);
    } else {
        headerPos = 0;
    }
    stream->readSamplePosition += stream->samples / 2;
    if (target->header.loopFlag == 1 && stream->readSamplePosition >= target->header.loopEndSampleAligned) {
        stream->readSamplePosition = target->header.loopStartSampleAligned;
        target->header.loopReached = 1;
    }
    stream->channelReadComplete = 1;
    if (target->channelReadComplete != 0 && partner->channelReadComplete != 0) {
        target->fileReadOffset += target->bufferSize;
        if (target->fileReadOffset >= (target->header.dataSizeNibbles & SND_STREAM_DATA_SIZE_MASK)) {
            target->fileReadOffset = 0;
        } else if (target->fileReadOffset >= GSfsysStreamGetCacheSize()) {
            target->fileReadOffset = 0;
        }
        partner->channelReadComplete = 0;
        target->channelReadComplete = 0;
    }
    _sndStreamPrepareGetDataCallback_Exec(stream, target, buffer, headerPos, halfIndex);
}

void _sndStreamPrepareGetDataCallback_Exec(GSsndStream* stream, GSsndStream* target,
                                           GSsndStreamBuffer* buffer, u32 headerPos, u8 halfIndex)
{
    u32 sampleAddress = (u32)stream->sampleBuffer;
    u32 staging = sampleAddress + SND_STREAM_STAGING_OFFSET + headerPos;
    u32 copySize = SND_STREAM_HALF_SIZE - headerPos;
    u32 writeOffset = buffer->halfWriteOffset[halfIndex];
    u32 dest;

    if (halfIndex != 0) {
        dest = sampleAddress + stream->bufferSize / 2 + writeOffset;
    } else {
        dest = sampleAddress + writeOffset;
    }
    if (writeOffset + copySize > SND_STREAM_HALF_SIZE) {
        copySize = SND_STREAM_HALF_SIZE - writeOffset;
        buffer->stagingReadOffset = headerPos + copySize;
        buffer->state = GSSND_BUFFER_STAGED;
    } else {
        buffer->stagingReadOffset = 0;
        buffer->state = GSSND_BUFFER_READY;
    }
    memcpy((void*)dest, (void*)staging, copySize);
    buffer->halfWriteOffset[halfIndex] += copySize;
    if (buffer->halfWriteOffset[halfIndex] >= SND_STREAM_HALF_SIZE) {
        buffer->halfWriteOffset[halfIndex] = 0;
        buffer->aramState[halfIndex] = GSSND_ARAM_FILLED;
    } else {
        buffer->aramState[halfIndex] = GSSND_ARAM_EMPTY;
    }
}

u32 _sndStreamNibble_GetHeaderPos(u32 nibbles)
{
    return (u32)(nibbles / 2.0) & ~(SND_STREAM_ADPCM_BLKBYTES - 1);
}

u32 _sndStreamNibble_HeaderOFF2ON(u32 nibbles)
{
    nibbles *= 8.0 / 7.0;
    return nibbles;
}

u32 _sndStreamNibble_HeaderON2OFF(u32 nibbles)
{
    nibbles *= 7.0 / 8.0;
    return nibbles;
}

u32 _sndStreamCallback(void* buffer1, u32 len1, void* buffer2, u32 len2, u32 user)
{
    const int fadeInterval = 20;
    const f32 gainUnit = 128.0f;
    GSsndStream* stream;
    GSsndStream* left;
    GSsndStream* right;
    void* source;

    stream = (GSsndStream*)user;
    if (stream->next != 0) {
        left = stream->next;
        right = stream;
    } else {
        left = stream;
        right = stream->chain;
    }

    if (buffer1 == 0 && buffer2 == 0 && len1 == 0 && len2 == 0) {
        OSReport("--- Drop Stream Voice!! ---\n");
        left->state = GSSND_STREAM_DEACTIVATE;
        right->state = GSSND_STREAM_DEACTIVATE;
        return 0;
    }

    if (stream->volume != stream->volumeTarget) {
        if (stream->time == 0) {
            stream->volume = stream->volumeTarget;
            _sndStreamFadePostProcess(stream);
        } else {
            f32 volume = (f32)stream->volumeStart;
            f32 volumeTarget = (f32)stream->volumeTarget;
            f32 fadeDelta = (volumeTarget - volume) / (f32)stream->time;

            fadeDelta *= (f32)(stream->fadeStep * fadeInterval);
            volume += fadeDelta;
            stream->fadeStep++;
            if (fadeDelta > 0.0f && volume >= volumeTarget) {
                volume = volumeTarget;
                _sndStreamFadePostProcess(stream);
            } else if (fadeDelta < 0.0f && volume <= volumeTarget) {
                volume = volumeTarget;
                _sndStreamFadePostProcess(stream);
            }
            stream->volume = (u8)volume;
        }
    }

    if (stream->muted == 1 || stream->driveUnavailable == 1) {
        sndStreamMixParameterVolume(stream->streamID, 0, 0, 0);
    } else {
        f32 streamVolume = (f32)stream->volume;
        f32 volumeScale = (f32)snd_data[stream->soundID].streamGain;
        u8 volumeMix;

        volumeScale /= gainUnit;
        streamVolume *= volumeScale;
        volumeMix = (u8)streamVolume;
        sndStreamMixParameterVolume(stream->streamID, volumeMix, 0, 0);
    }
    if (stream->state != GSSND_STREAM_PLAYING) {
        return 0;
    }
    if (left->header.loopFlag == 0 &&
        left->header.buffer[GSSND_STREAM_LEFT].aramState[left->halfIndex] == GSSND_ARAM_FILLED &&
        left->header.buffer[GSSND_STREAM_RIGHT].aramState[right->halfIndex] == GSSND_ARAM_FILLED &&
        len1 + len2 + stream->playbackSamplePosition >= left->header.playbackEndSample) {
        sndStreamDeactivate(left->streamID);
        left->state = GSSND_STREAM_CLOSE;
        sndStreamDeactivate(right->streamID);
        right->state = GSSND_STREAM_CLOSE;
        return 0;
    }
    if (len1 + len2 < stream->samples / 2) {
        return 0;
    }
    if (left->header.buffer[GSSND_STREAM_LEFT].aramState[left->halfIndex] == GSSND_ARAM_FILLED &&
        left->header.buffer[GSSND_STREAM_RIGHT].aramState[right->halfIndex] == GSSND_ARAM_FILLED) {
        if (left->halfIndex != 0) {
            source = left->sampleBuffer + left->bufferSize / 2;
        } else {
            source = left->sampleBuffer;
        }
        DCFlushRange(source, left->bufferSize / 2);
        _sndStreamARAMUpdate(left, &left->header.buffer[left->bufferIndex]);
        left->header.aramUpdated[left->bufferIndex] = 1;
        left->playbackSamplePosition += stream->samples / 2;
        if (left->header.loopFlag == 1 && left->playbackSamplePosition >= left->header.loopEndSampleAligned) {
            left->playbackSamplePosition = left->header.loopStartSampleAligned;
        }

        if (right->halfIndex != 0) {
            source = right->sampleBuffer + right->bufferSize / 2;
        } else {
            source = right->sampleBuffer;
        }
        DCFlushRange(source, right->bufferSize / 2);
        _sndStreamARAMUpdate(right, &left->header.buffer[right->bufferIndex]);
        left->header.aramUpdated[right->bufferIndex] = 1;
        right->playbackSamplePosition += stream->samples / 2;
        if (left->header.loopFlag == 1 && right->playbackSamplePosition >= left->header.loopEndSampleAligned) {
            right->playbackSamplePosition = left->header.loopStartSampleAligned;
        }
    }

    if (left->header.aramUpdated[stream->bufferIndex] == 1) {
        left->header.aramUpdated[stream->bufferIndex] = 0;
        return stream->samples / 2;
    }
    return 0;
}

void _sndStreamFadePostProcess(GSsndStream* stream)
{
    _sndStreamCtrl(stream, stream->mode);
}

void _sndStreamCtrl(GSsndStream* stream, u8 mode)
{
    switch (mode) {
    case GSSND_STREAM_FADE_STOP:
        stream->state = GSSND_STREAM_CLOSE;
        break;
    case GSSND_STREAM_FADE_PAUSE:
        stream->muted = 1;
        break;
    case GSSND_STREAM_FADE_MUTE:
        stream->muted = 1;
        break;
    case GSSND_STREAM_FADE_VOLUME:
    default:
        stream->muted = 0;
        break;
    }
}

u32 _sndStreamGetData(GSsndStream* stream, GSfsysReadCallback callback)
{
    GSsndStream* left;
    BOOL level;
    void* source;

    level = OSDisableInterrupts();
    if (stream->next != 0) {
        left = stream->next;
    } else {
        left = stream;
    }
    if (left->header.buffer[stream->bufferIndex].aramState[stream->halfIndex] == GSSND_ARAM_EMPTY) {
        OSRestoreInterrupts(level);
        return 0;
    }
    if (stream->halfIndex != 0) {
        source = stream->sampleBuffer + stream->bufferSize / 2;
    } else {
        source = stream->sampleBuffer;
    }
    DCFlushRange(source, stream->bufferSize / 2);
    if (callback != 0) {
        callback(0, NULL, (long)stream);
    }
    OSRestoreInterrupts(level);
    return 1;
}

void _sndStreamGetDataCallback_ACTIVATE(long fileMode, void* context, long argument)
{
    const u8 panLeft = 0;
    const u8 panRight = 127;
    GSsndStream* stream = (GSsndStream*)argument;
    GSsndStream* left;
    GSsndStream* right;
    u8 pan;

    if (stream->state >= GSSND_STREAM_ACTIVATED || stream->state < GSSND_STREAM_ACTIVATE) {
        return;
    }
    if (stream->next != 0) {
        left = stream->next;
        right = stream;
    } else {
        left = stream;
        right = stream->chain;
    }
    pan = stream->bufferIndex != GSSND_STREAM_LEFT ? panRight : panLeft;
    sndStreamMixParameterEx(stream->streamID, stream->volume, pan, 0, 0, 0);
    sndStreamFrq(stream->streamID, left->header.sampleRate);
    sndStreamADPCMParameter(stream->streamID, &left->header.buffer[stream->bufferIndex].adpcmInfo);
    stream->state = GSSND_STREAM_ACTIVATED;

    if (left->state == GSSND_STREAM_ACTIVATED && right->state == GSSND_STREAM_ACTIVATED) {
        _sndStreamARAMUpdate(left, &left->header.buffer[left->bufferIndex]);
        sndStreamActivate(left->streamID);
        left->state = GSSND_STREAM_PLAYING;
        _sndStreamARAMUpdate(right, &left->header.buffer[right->bufferIndex]);
        sndStreamActivate(right->streamID);
        right->state = GSSND_STREAM_PLAYING;
    }
}

void _sndStreamGetDataCallback_START(long fileMode, void* context, long argument)
{
    GSsndStream* stream = (GSsndStream*)argument;
    GSsndStream* left;
    GSsndStream* right;

    if (stream->state >= GSSND_STREAM_STARTED || stream->state < GSSND_STREAM_START) {
        return;
    }
    if (stream->next != 0) {
        left = stream->next;
        right = stream;
    } else {
        left = stream;
        right = stream->chain;
    }
    stream->state = GSSND_STREAM_STARTED;
    if (left->state == GSSND_STREAM_STARTED && right->state == GSSND_STREAM_STARTED) {
        _sndStreamARAMUpdate(left, &left->header.buffer[left->bufferIndex]);
        left->state = GSSND_STREAM_ACTIVATE;
        _sndStreamARAMUpdate(right, &left->header.buffer[right->bufferIndex]);
        right->state = GSSND_STREAM_ACTIVATE;
    }
}

void _sndStreamGetDataCallback_EXEC_UPDATE(long fileMode, void* context, long argument)
{
    GSsndStream* stream = (GSsndStream*)argument;
    GSsndStream* left;

    if (stream->next != 0) {
        left = stream->next;
    } else {
        left = stream;
    }
    _sndStreamARAMUpdate(stream, &left->header.buffer[stream->bufferIndex]);
}

void _sndStreamARAMUpdate(GSsndStream* stream, GSsndStreamBuffer* buffer)
{
    sndStreamARAMUpdate(stream->streamID, stream->halfIndex != 0 ? stream->samples / 2 : 0,
                        stream->samples / 2, 0, 0);
    buffer->aramState[stream->halfIndex] = GSSND_ARAM_EMPTY;
    stream->halfIndex ^= 1;
}
