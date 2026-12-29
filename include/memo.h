#ifndef MEMO_H
#define MEMO_H

#include <types.h>
#include <Pokemon.h>

#define MEMO_ENTRY_LIMIT 500

typedef struct MemoEntry {
    u16 idAndFlags;
    u32 trainerRnd;
    u32 pokemonRnd;
} MemoEntry;

typedef struct MemoData {
    u16 count;
    MemoEntry entries[MEMO_ENTRY_LIMIT];
} MemoData;

#ifdef __cplusplus
extern "C" {
#endif

void memoInit(MemoData *memo);
void memoInitDebug(MemoData *data);
void memoDataSet(MemoData *data, Pokemon *pokemon);
void memoDataSetPokemonID(MemoData *data, u16 id);
s32 memoDataSetMemoFlag(MemoData *data);
u16 memoDataGetCount(MemoData *data);
u16 memoDataGetPokemonID(MemoData *data, u16 index);
u32 memoDataGetPokemonRndFromID(MemoData *data, u16 id);
u32 memoDataGetPokemonTrainerRndFromID(MemoData *data, u16 id);
f32 memoGetScaleAngle(u16 id, f32 *scale, f32 *angle);

#ifdef __cplusplus
}
#endif

#endif
