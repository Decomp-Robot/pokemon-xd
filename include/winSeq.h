#ifndef WIN_SEQ_H
#define WIN_SEQ_H

#include <types.h>

#ifdef __cplusplus
extern "C" {
#endif

void winSeqSetMenu(s32 menuID, s32 sequenceID);
u8 winSeqCheckMove(s32 menuID);
u8 winSeqIsCheck(s32 menuID, s32 sequenceID);

#ifdef __cplusplus
}
#endif

#endif
