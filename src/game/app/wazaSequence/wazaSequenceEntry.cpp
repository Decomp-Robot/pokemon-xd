#include <types.h>
#include <GSvec.h>
#include <wazaSequence.h>
#include <app/wazaSequence/wazaSequenceEntry.h>
#include <GSsnd.h>
#include <GSthread.h>
#include <GSmodel.h>
#include <sound.h>

extern "C" const s32 lbl_804EE898[] = { 4 };
extern "C" const f32 lbl_804EE89C[] = { -1.0f };
extern "C" const f32 lbl_804EE8A0[] = { 1.0f };
extern "C" const f32 lbl_804EE8A4[] = { 0.0f };
extern "C" const f64 lbl_804EE8A8[] = { 4503599627370496.0 };
extern "C" const f32 lbl_804EE8B0[] = { 0.5f };
extern "C" const f32 lbl_804EE8B4[] = { 2.5f };
extern "C" const f32 lbl_804EE8B8[] = { 0.00001f };
extern "C" const f64 lbl_804EE8C0[] = { 4503601774854144.0 };

GSthread *gSoundThread;

void SoundEntry::Stop(bool force)
{
    if (state != SEQUENCE_ENTRY_STATE_STOPPED && (force || state == SEQUENCE_ENTRY_STATE_PLAYING)) {
        state = SEQUENCE_ENTRY_STATE_STOPPED;
        if (soundFlags & SOUND_ENTRY_FLAG_MUSIC_EFFECT) {
            gSoundThread = NULL;
        } else if (emitter != NULL) {
            GSsndFreeEmitter(emitter);
            emitter = NULL;
        }
        GSsndClose(soundID);
    }
}

bool SoundEntry::Update(f32 delta)
{
    time += delta;
    if (soundFlags & SOUND_ENTRY_FLAG_MUSIC_EFFECT) {
        if (gSoundThread != NULL) {
            return GSthreadIsRunning(gSoundThread);
        }
        return false;
    }
    if (emitter != NULL) {
        GSvec position, rotation;
        NullSequence *stage = sequence->stage;
        stage->GetPosition(&position);
        stage->GetRotation(&rotation);
        if ((flags & SEQUENCE_ENTRY_FLAG_LINK_TRANSFORM) && linkedEntryID != 0 && linkedEntryID != SEQUENCE_ENTRY_LINK_NONE) {
            SequenceEntry *entry = sequence->GetEntryFromID(linkedEntryID);
            if (entry->startTime <= startTime && entry->type == SEQUENCE_ENTRY_DATA_TYPE_MODEL) {
                _GSmodel *model = ((ModelEntry *)entry)->model;
                if (model != NULL) {
                    GSmodelForceAnimTransformUpdate(model);
                    GSmodelGetPosition(model, &position);
                    GSmodelGetRotation(model, &rotation);
                }
            }
        }
        if (GSsndUpdateEmitter(emitter, (GSsndVec3 *)&position)) {
            return GSsndCheckEmitter(emitter);
        }
        return false;
    }
    long status = GSsndGetStatus(soundID);
    return status == GSSND_PLAYING || status == GSSND_PAUSED;
}

u8 SoundEntry::Start()
{
    GSvec position, rotation;
    f32 compression;

    if (soundFlags & SOUND_ENTRY_FLAG_MUSIC_EFFECT) {
        if (gSoundThread != NULL) {
            return 0;
        }
        gSoundThread = GSthreadCreate(21, WAZA_SEQUENCE_RESOURCE_GROUP_EFFECT, 8192, 1, 1, (GSthreadEntry)soundOpenPlayME);
        if (gSoundThread != NULL) {
            GSthreadSetArgs(gSoundThread, 3, soundID, 0, 0xff);
            state = SEQUENCE_ENTRY_STATE_PLAYING;
            time = startTime;
            return 1;
        }
    } else if (soundFlags & SOUND_ENTRY_FLAG_EMITTER) {
        switch (soundFlags & SOUND_ENTRY_FLAG_COMPRESSION_MASK) {
        case SOUND_ENTRY_FLAG_COMPRESSION_NEGATIVE:
            compression = lbl_804EE89C[0];
            break;
        case SOUND_ENTRY_FLAG_COMPRESSION_POSITIVE:
            compression = lbl_804EE8A0[0];
            break;
        case SOUND_ENTRY_FLAG_COMPRESSION_NONE:
        default:
            compression = lbl_804EE8A4[0];
            break;
        }

        NullSequence *stage = sequence->stage;
        stage->GetPosition(&position);
        stage->GetRotation(&rotation);
        if ((flags & SEQUENCE_ENTRY_FLAG_LINK_TRANSFORM) && linkedEntryID != 0 && linkedEntryID != SEQUENCE_ENTRY_LINK_NONE) {
            SequenceEntry *entry = sequence->GetEntryFromID(linkedEntryID);
            if (entry->startTime <= startTime && entry->type == SEQUENCE_ENTRY_DATA_TYPE_MODEL) {
                _GSmodel *model = ((ModelEntry *)entry)->model;
                if (model != NULL) {
                    GSmodelForceAnimTransformUpdate(model);
                    GSmodelGetPosition(model, &position);
                    GSmodelGetRotation(model, &rotation);
                }
            }
        }
        emitter = GSsndCreateEmitterParam(soundID, (GSsndVec3 *)&position, (GSsndVec3 *)&zeroVector, maxDistance, compression, 0x7f, minVolume);
        if (emitter != NULL) {
            state = SEQUENCE_ENTRY_STATE_PLAYING;
            time = startTime;
            return 1;
        }
    }
    if ((u8)GSsndPlay(soundID, 0, 0)) {
        state = SEQUENCE_ENTRY_STATE_PLAYING;
        time = startTime;
        return 1;
    }
    return 0;
}

void EffectEntry::Stop(bool force)
{
    if (state != SEQUENCE_ENTRY_STATE_STOPPED && (force || state == SEQUENCE_ENTRY_STATE_PLAYING)) {
        state = SEQUENCE_ENTRY_STATE_STOPPED;
        if (effect != NULL) {
            effect->Stop();
        }
    }
}

void EffectEntry::End()
{
    if (!hasTimeTable || timeTable == NULL || recordCount == 0) {
        return;
    }
    while (*(f32 *)(timeTable + recordIndex * TIME_TABLE_RECORD_SIZE + 8) < lbl_804EE8A4[0]) {
        recordIndex++;
        if (recordIndex >= recordCount) {
            return;
        }
    }
}
