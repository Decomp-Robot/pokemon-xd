#ifndef FIGHTENCOUNT_H
#define FIGHTENCOUNT_H

#include <types.h>

enum FightMode {
    FIGHT_MODE_DEFAULT,
    FIGHT_MODE_SKIP_USED_SHADOW,
    FIGHT_MODE_UNDERTAKER,
    FIGHT_MODE_WILD_POKEMON
};

enum FightEncountAddMode {
    FIGHT_ENCOUNT_ADD_MODE_NONE,
    FIGHT_ENCOUNT_ADD_MODE_UNK_1,
    FIGHT_ENCOUNT_ADD_MODE_UNK_2
};

enum FightEncountSwapMode {
    FIGHT_ENCOUNT_SWAP_MODE_NONE,
    FIGHT_ENCOUNT_SWAP_MODE_POKEMON,
    FIGHT_ENCOUNT_SWAP_MODE_DECK
};

enum FightDestroyFlag {
    FIGHT_DESTROY_FLAG_DEFAULT,
    FIGHT_DESTROY_FLAG_ZENMETU_ON,
    FIGHT_DESTROY_FLAG_ZENMETU_OFF
};

#ifdef __cplusplus
class FIGHT_ENCOUNT {
private:
    u16 mField;
    u16 mMessages[4];
    u8 mAddMode;
    u8 mAddPlace;
    u8 mAddID;
    u8 mSwapMode;
    u16 mSwapDeckNO;
    u8 mFightMode;
    u8 mTrainerKind;
    u8 mDestroyFlag;
    u8 mUnknownByte;
    u32 mRoundNo;
    bool mDirty;

public:
    bool getDirtyFlag() const;
    void setDirtyFlag(bool);
    void clear();
    u16 getMsg(u8) const;
    void setMsg(u8, u16);
    u16 getSwapDeckNO() const;
    void setSwapDeckNO(u16);
    void setRoundNo(u32);
    u32 getRoundNo() const;
    void setDestroyFlag(u8);
    u32 getDestroyFlag() const;
    void setTrainerKind(u8);
    u8 getTrainerKind() const;
    void setFightMode(u8);
    u8 getFightMode() const;
    void setSwapMode(u8);
    u32 getSwapMode() const;
    void setAddID(u8);
    u8 getAddID() const;
    void setAddPlace(u8);
    u8 getAddPlace() const;
    void setAddMode(u8);
    u32 getAddMode() const;
    void setField(u16);
    u16 getField() const;
};
#else
typedef struct FIGHT_ENCOUNT FIGHT_ENCOUNT;
#endif

#ifdef __cplusplus
extern "C" {
#endif

u8 fightEncountCheckZenmetu(void);
u32 fightEncountGetEnvSndDataId(u16 encountId);
u32 fightEncountGetBgmSndDataId(u16 encountId);
u16 fightEncount(u16 encountId);
FIGHT_ENCOUNT *fightEncountGetStrObj();
#ifdef __cplusplus
void fightSoundOpenPlay(bool);
void fightSoundOpenPlayEnv(bool);
#else
void fightSoundOpenPlay(u8);
void fightSoundOpenPlayEnv(u8);
#endif
void fightEncountAnnihilationRecovery();

#ifdef __cplusplus
}
#endif

#endif
