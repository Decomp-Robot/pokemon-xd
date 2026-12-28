#include <deck.h>
#include <GSAPI/GSscript/chank.h>
#include <GSres.h>
#include <Pokemon.h>
#include <fightEncountBios.h>
#include <savedata.h>

DeckTrainer* _deckTrainer;
DeckPokemon* _deckPokemon;
DeckDarkPokemon* _deckDarkPokemon;
DeckTrainerAI* _deckTrainerAI;
u32 _deckTrainerSize;
u32 _deckPokemonSize;
u32 _deckDarkPokemonSize;
u32 _deckTrainerAISize;
char* _deckIDNameStr;

char *getDeckMsgID(u16 encounterId, u8 trainerSlot)
{
    FightEncountRecord *record = fightEncountDataBiosGetPtr(encounterId);
    u32 trainerDataId = fightEncountDataBiosGetFightTrainerDataId(record, trainerSlot);
    DeckTrainer *trainer;
    if (_deckTrainerSize <= trainerDataId)
        trainer = NULL;
    else
        trainer = &_deckTrainer[trainerDataId];
    return _deckIDNameStr + trainer->getIDNameOffset();
}

void deckCreate(u16 pokemonDataId, u16 pokemonId, Pokemon *pokemon)
{
    u32 index = pokemonDataId;
    DeckPokemon *deckPokemon;
    if (_deckPokemonSize <= index)
        deckPokemon = NULL;
    else
        deckPokemon = &_deckPokemon[index];

    u8 wazaIndex;
    u16 rndFields[DECK_POKEMON_STAT_COUNT] = {
        POKEMON_STATUS_FIELD_HP_IV,
        POKEMON_STATUS_FIELD_ATTACK_IV,
        POKEMON_STATUS_FIELD_DEFENSE_IV,
        POKEMON_STATUS_FIELD_SP_ATTACK_IV,
        POKEMON_STATUS_FIELD_SP_DEFENSE_IV,
        POKEMON_STATUS_FIELD_SPEED_IV
    };
    u16 effortFields[DECK_POKEMON_STAT_COUNT] = {
        POKEMON_STATUS_FIELD_HP_EFFORT,
        POKEMON_STATUS_FIELD_ATTACK_EFFORT,
        POKEMON_STATUS_FIELD_DEFENSE_EFFORT,
        POKEMON_STATUS_FIELD_SP_ATTACK_EFFORT,
        POKEMON_STATUS_FIELD_SP_DEFENSE_EFFORT,
        POKEMON_STATUS_FIELD_SPEED_EFFORT
    };

    deckPokemon->setPokemonID(pokemonId);
    pokemon->getSex();
    deckPokemon->setSeikakuID(pokemon->getSeikaku());
    deckPokemon->setLevel(pokemon->getLevel());
    for (u8 statIndex = 0; statIndex < DECK_POKEMON_STAT_COUNT; statIndex++) {
        deckPokemon->setStatusEffort(statIndex, pokemonGetStatus(pokemon, 0, effortFields[statIndex], 0));
        deckPokemon->setStatusRnd(statIndex, pokemonGetStatus(pokemon, 0, rndFields[statIndex], 0));
    }
    deckPokemon->setFriendLevel(pokemon->getFriendLevel());
    deckPokemon->setTokuseiFlag(pokemon->isTokuseiFlag());
    for (wazaIndex = 0; wazaIndex < POKEMON_WAZA_COUNT; wazaIndex++) {
        deckPokemon->setWazaID(wazaIndex, pokemon->getPokemonWaza(wazaIndex)->dataId);
    }
}

u32 getDeckResourceID(u32 deckId)
{
    switch ((u8)deckId) {
    case FIGHT_DECK_GRP_ID_STORY:
        return DECK_RESOURCE_STORY;
    case FIGHT_DECK_GRP_ID_HUNDRED:
        return DECK_RESOURCE_HUNDRED;
    case FIGHT_DECK_GRP_ID_IMASUGU:
        return DECK_RESOURCE_IMASUGU;
    case FIGHT_DECK_GRP_ID_VIRTUAL:
        return DECK_RESOURCE_VIRTUAL;
    case FIGHT_DECK_GRP_ID_BINGO:
        return DECK_RESOURCE_BINGO;
    case FIGHT_DECK_GRP_ID_COLOSSEUM:
        return DECK_RESOURCE_COLOSSEUM;
    case FIGHT_DECK_GRP_ID_SAMPLE:
        return DECK_RESOURCE_SAMPLE;
    }
    return deckId;
}

DeckTrainerAI *DeckTrainerAI::getDeckTrainerAIObj(u32 index)
{
    if (_deckTrainerAISize <= index) return NULL;
    return &_deckTrainerAI[index];
}

DeckDarkPokemon *DeckDarkPokemon::getDeckDarkPokemonObj(u32 darkID)
{
    if (_deckDarkPokemonSize <= darkID) return NULL;
    return &_deckDarkPokemon[darkID];
}

DeckPokemon *getDeckPokemonObj(u32 index)
{
    if (_deckPokemonSize <= index) return NULL;
    return &_deckPokemon[index];
}

u32 deckGetTrainerCount(void)
{
    return _deckTrainerSize;
}

DeckTrainer *DeckTrainer::getDeckTrainerObj(u32 index)
{
    if (_deckTrainerSize <= index) return NULL;
    return &_deckTrainer[index];
}

u32 deckGetDarkPokemonSize(void)
{
    return DARK_POKEMON_MAX;
}

DeckDarkPokemon *deckGetDeckDarkPokemon(u32 darkID)
{
    if (darkID < DARK_POKEMON_MAX) return &_deckDarkPokemon[darkID];
    return NULL;
}

void deckInitDarkPokemon(DarkPokemon *)
{
    DarkPokemon *darkPokemon;
    DeckDarkPokemon *deckDarkPokemon = _deckDarkPokemon;
    darkPokemon = (DarkPokemon *)savedataGetStatus(0, SAVE_DATA_DARK_POKEMON);
    if (darkPokemon == NULL) return;

    u16 pokemonId;
    int i;
    for (i = 0; i < DARK_POKEMON_MAX; i++) {
        pokemonId = darkPokemonListBiosGetPokemonID(i);
        darkPokemon->init();
        u16 darkPoint;
        if (deckDarkPokemon == NULL)
            darkPoint = 0;
        else
            darkPoint = deckDarkPokemon->mInitDarkPoint;
        darkPokemon->setDarkPoint(darkPoint);
        darkPokemon->setPokemonID(pokemonId);
        darkPokemon->setDarkPokemonID(i);
        deckDarkPokemon++;
        darkPokemon++;
    }
}

void deckUnRegister(u32 group, u32 resId)
{
    CChankBlock block;
    char *resource = (char *)GSresGetResource(group, resId);
    if (resource == NULL) return;
    if (!block.loadFromMemory(resource, "DECK")) return;

    ChankHeader *chunk = block.searchSubChankID("DDPK");
    if (chunk != NULL) {
        _deckDarkPokemonSize = 0;
        _deckDarkPokemon = NULL;
    }
    chunk = block.searchSubChankID("DTNR");
    if (chunk != NULL) {
        _deckTrainerSize = 0;
        _deckTrainer = NULL;
    }
    chunk = block.searchSubChankID("DPKM");
    if (chunk != NULL) {
        _deckPokemonSize = 0;
        _deckPokemon = NULL;
    }
    chunk = block.searchSubChankID("DTAI");
    if (chunk != NULL) {
        _deckTrainerAISize = 0;
        _deckTrainerAI = NULL;
    }
    chunk = block.searchSubChankID("DSTR");
    if (chunk != NULL) {
        _deckIDNameStr = NULL;
    }
}

void deckRegister(u32 group, u32 resId)
{
    CChankBlock block;
    char *resource = (char *)GSresGetResource(group, resId);
    if (resource == NULL) return;
    if (!block.loadFromMemory(resource, "DECK")) return;

    ChankHeader *chunk = block.searchSubChankID("DDPK");
    if (chunk != NULL) {
        _deckDarkPokemonSize = chunk->id;
        _deckDarkPokemon = (DeckDarkPokemon *)(chunk + 1);
    }
    chunk = block.searchSubChankID("DTNR");
    if (chunk != NULL) {
        _deckTrainerSize = chunk->id;
        _deckTrainer = (DeckTrainer *)(chunk + 1);
    }
    chunk = block.searchSubChankID("DPKM");
    if (chunk != NULL) {
        _deckPokemonSize = chunk->id;
        _deckPokemon = (DeckPokemon *)(chunk + 1);
    }
    chunk = block.searchSubChankID("DTAI");
    if (chunk != NULL) {
        _deckTrainerAISize = chunk->id;
        _deckTrainerAI = (DeckTrainerAI *)(chunk + 1);
    }
    chunk = block.searchSubChankID("DSTR");
    if (chunk != NULL) {
        _deckIDNameStr = (char *)(chunk + 1);
    }
}

void deckInit(void)
{
    _deckTrainer = NULL;
    _deckPokemon = NULL;
    _deckDarkPokemon = NULL;
    _deckTrainerAI = NULL;
    _deckIDNameStr = NULL;
    _deckTrainerSize = 0;
    _deckPokemonSize = 0;
    _deckDarkPokemonSize = 0;
    _deckTrainerAISize = 0;
}

void DeckTrainerAI::setTotalCorrection(u8 correction)
{
    if (this == NULL) return;
    mTotalCorrection = correction;
}

u8 DeckTrainerAI::getTotalCorrection() const
{
    if (this == NULL) return 0;
    return mTotalCorrection;
}

void DeckTrainerAI::setWazaKindParam(u8 index, u8 param)
{
    if (this == NULL) return;
    mWazaKindParam[index] = param;
}

u8 DeckTrainerAI::getWazaKindParam(u8 index) const
{
    if (this == NULL) return 0;
    return mWazaKindParam[index];
}

void DeckTrainerAI::setWazaKindID(u8 index, u16 id)
{
    if (this == NULL) return;
    mWazaKindID[index] = id;
}

u16 DeckTrainerAI::getWazaKindID(u8 index) const
{
    if (this == NULL) return 0;
    return mWazaKindID[index];
}

void DeckTrainerAI::setAttrTypeParam(u8 index, u8 param)
{
    if (this == NULL) return;
    mAttrTypeParam[index] = param;
}

u8 DeckTrainerAI::getAttrTypeParam(u8 index) const
{
    if (this == NULL) return 0;
    return mAttrTypeParam[index];
}

void DeckTrainerAI::setAttrTypeID(u8 index, u8 id)
{
    if (this == NULL) return;
    mAttrTypeID[index] = id;
}

u8 DeckTrainerAI::getAttrTypeID(u8 index) const
{
    if (this == NULL) return 0;
    return mAttrTypeID[index];
}

void DeckTrainerAI::setLastPPDetermRate(u8 rate)
{
    if (this == NULL) return;
    mLastPPDetermRate = rate;
}

u8 DeckTrainerAI::getLastPPDetermRate() const
{
    if (this == NULL) return 0;
    return mLastPPDetermRate;
}

void DeckTrainerAI::setLowHPDetermRate(u8 rate)
{
    if (this == NULL) return;
    mLowHPDetermRate = rate;
}

u8 DeckTrainerAI::getLowHPDetermRate() const
{
    if (this == NULL) return 0;
    return mLowHPDetermRate;
}

u8 DeckTrainerAI::getAnnihilateDetermRate() const
{
    if (this == NULL) return 0;
    return mAnnihilateDetermRate;
}

void DeckTrainerAI::setHitRate(u8 rate)
{
    if (this == NULL) return;
    mHitRate = rate;
}

u8 DeckTrainerAI::getHitRate() const
{
    if (this == NULL) return 0;
    return mHitRate;
}

void DeckTrainerAI::setItemUseRate(u8 rate)
{
    if (this == NULL) return;
    mItemUseRate = rate;
}

u8 DeckTrainerAI::getItemUseRate() const
{
    if (this == NULL) return 0;
    return mItemUseRate;
}

void DeckTrainerAI::setPokeChgRate(u8 rate)
{
    if (this == NULL) return;
    mPokeChgRate = rate;
}

u8 DeckTrainerAI::getPokeChgRate() const
{
    if (this == NULL) return 0;
    return mPokeChgRate;
}

void DeckTrainerAI::setStatusDetermValTotalMin(u8 value)
{
    if (this == NULL) return;
    mStatusDetermValTotalMin = value;
}

u8 DeckTrainerAI::getStatusDetermValTotalMin() const
{
    if (this == NULL) return 0;
    return mStatusDetermValTotalMin;
}

void DeckTrainerAI::setStatusDetermValTotalMax(u8 value)
{
    if (this == NULL) return;
    mStatusDetermValTotalMax = value;
}

u8 DeckTrainerAI::getStatusDetermValTotalMax() const
{
    if (this == NULL) return 0;
    return mStatusDetermValTotalMax;
}

u8 DeckTrainerAI::getStatusDetermValMin(u8 index) const
{
    if (this == NULL) return 0;
    return mStatusDetermVal[index].mMin;
}

u8 DeckTrainerAI::getStatusDetermValMax(u8 index) const
{
    if (this == NULL) return 0;
    return mStatusDetermVal[index].mMax;
}

void DeckTrainerAI::setRespectPokemonCondJuge(bool value)
{
    if (this == NULL) return;
    mRespectPokemonCondJuge = value;
}

bool DeckTrainerAI::getRespectPokemonCondJuge() const
{
    if (this == NULL) return false;
    return mRespectPokemonCondJuge;
}

void DeckTrainerAI::setRespectWazaRiskJudge(bool value)
{
    if (this == NULL) return;
    mRespectWazaRiskJudge = value;
}

bool DeckTrainerAI::getRespectWazaRiskJudge() const
{
    if (this == NULL) return false;
    return mRespectWazaRiskJudge;
}

void DeckTrainerAI::setRespectWazaHit(bool value)
{
    if (this == NULL) return;
    mRespectWazaHit = value;
}

bool DeckTrainerAI::getRespectWazaHit() const
{
    if (this == NULL) return false;
    return mRespectWazaHit;
}

void DeckTrainerAI::setRespectRole(bool value)
{
    if (this == NULL) return;
    mRespectRole = value;
}

bool DeckTrainerAI::getRespectRole() const
{
    if (this == NULL) return false;
    return mRespectRole;
}

void DeckTrainerAI::setRespectWazaAssmntVal(bool value)
{
    if (this == NULL) return;
    mRespectWazaAssmntVal = value;
}

bool DeckTrainerAI::getRespectWazaAssmntVal() const
{
    if (this == NULL) return false;
    return mRespectWazaAssmntVal;
}

void DeckTrainerAI::setSelectRandomWaza(bool value)
{
    if (this == NULL) return;
    mSelectRandomWaza = value;
}

bool DeckTrainerAI::getSelectRandomWaza() const
{
    if (this == NULL) return false;
    return mSelectRandomWaza;
}

void DeckTrainerAI::setSelectRandomDefence(bool value)
{
    if (this == NULL) return;
    mSelectRandomDefence = value;
}

bool DeckTrainerAI::getSelectRandomDefence() const
{
    if (this == NULL) return false;
    return mSelectRandomDefence;
}

void DeckTrainerAI::setCalcWazaDamage(bool value)
{
    if (this == NULL) return;
    mCalcWazaDamage = value;
}

bool DeckTrainerAI::getCalcWazaDamage() const
{
    if (this == NULL) return false;
    return mCalcWazaDamage;
}

void DeckTrainerAI::setAbilityDetermination(bool value)
{
    if (this == NULL) return;
    mAbilityDetermination = value;
}

bool DeckTrainerAI::getAbilityDetermination() const
{
    if (this == NULL) return false;
    return mAbilityDetermination;
}

void DeckTrainerAI::setAttrDetermination(bool value)
{
    if (this == NULL) return;
    mAttrDetermination = value;
}

bool DeckTrainerAI::getAttrDetermination() const
{
    if (this == NULL) return false;
    return mAttrDetermination;
}

void DeckTrainerAI::setRespectKeyPlayer(bool value)
{
    if (this == NULL) return;
    mRespectKeyPlayer = value;
}

bool DeckTrainerAI::getRespectKeyPlayer() const
{
    if (this == NULL) return false;
    return mRespectKeyPlayer;
}

void DeckTrainerAI::setSelectAceBoss(bool value)
{
    if (this == NULL) return;
    mSelectAceBoss = value;
}

bool DeckTrainerAI::getSelectAceBoss() const
{
    if (this == NULL) return false;
    return mSelectAceBoss;
}

void DeckTrainerAI::setOrder(bool value)
{
    if (this == NULL) return;
    mOrder = value;
}

bool DeckTrainerAI::getOrder() const
{
    if (this == NULL) return false;
    return mOrder;
}

void DeckTrainerAI::setNotSameWeekPoint(bool value)
{
    if (this == NULL) return;
    mNotSameWeekPoint = value;
}

bool DeckTrainerAI::getNotSameWeekPoint() const
{
    if (this == NULL) return false;
    return mNotSameWeekPoint;
}

void DeckTrainerAI::setSelectRandomPokemon(bool value)
{
    if (this == NULL) return;
    mSelectRandomPokemon = value;
}

bool DeckTrainerAI::getSelectRandomPokemon() const
{
    if (this == NULL) return false;
    return mSelectRandomPokemon;
}

u8 DeckDarkPokemon::getUnderTakerFlag() const
{
    if (this == NULL) return 0;
    return mUnderTakerFlag;
}

u8 DeckDarkPokemon::getRevers() const
{
    if (this == NULL) return 0;
    return mRevers;
}

bool DeckDarkPokemon::isScenarioPokemon() const
{
    if (this == NULL) return false;
    return mScenarioPokemon == 1;
}

u16 DeckDarkPokemon::getDarkWaza(s8 index) const
{
    if (this == NULL) return 0;
    if (index < 0 || index >= 4) return 0;
    return mDarkWaza[index];
}

u16 DeckDarkPokemon::getBonusExp() const
{
    if (this == NULL) return 0;
    return mBonusExp;
}

u16 DeckDarkPokemon::getInitDarkPoint() const
{
    if (this == NULL) return 0;
    return mInitDarkPoint;
}

u16 DeckDarkPokemon::getDeckPokemonID() const
{
    if (this == NULL) return 0;
    return mDeckPokemonID;
}

u8 DeckDarkPokemon::getPlayerLevel() const
{
    if (this == NULL) return 0;
    return mPlayerLevel;
}

u8 DeckDarkPokemon::getSnatchRatio() const
{
    if (this == NULL) return 0;
    return mSnatchRatio;
}

u8 DeckDarkPokemon::getWorth() const
{
    if (this == NULL) return 0;
    return mWorth;
}

u8 DeckPokemon::getRandomSetting() const
{
    if (this == NULL) return 0;
    return mRandomSetting;
}

u8 DeckPokemon::getTokuseiFlag() const
{
    if (this == NULL) return 0;
    return mTokuseiFlag;
}

u8 DeckPokemon::getSex() const
{
    if (this == NULL) return 0;
    return mSex;
}

u8 DeckPokemon::getSeikakuID() const
{
    if (this == NULL) return 0;
    return mSeikakuID;
}

u8 DeckPokemon::getComboPartnerAll() const
{
    if (this == NULL) return 0;
    return mComboPartnerAll;
}

u16 DeckPokemon::getWazaID(u8 index) const
{
    if (this == NULL) return 0;
    if (index >= POKEMON_WAZA_COUNT) return 0;
    return mWazaID[index];
}

u8 DeckPokemon::getStatusEffort(u8 index) const
{
    if (this == NULL) return 0;
    if (index >= DECK_POKEMON_STAT_COUNT) return 0;
    return mStatusEffort[index];
}

u8 DeckPokemon::getStatusRnd(u8 index) const
{
    if (this == NULL) return 0;
    if (index >= DECK_POKEMON_STAT_COUNT) return 0;
    return mStatusRnd[index];
}

u8 DeckPokemon::getKeyPlayer() const
{
    if (this == NULL) return 0;
    return mKeyPlayer;
}

u8 DeckPokemon::getRole() const
{
    if (this == NULL) return 0;
    return mRole;
}

u16 DeckPokemon::getHoldItem() const
{
    if (this == NULL) return 0;
    return mHoldItem;
}

u8 DeckPokemon::getFriendLevel() const
{
    if (this == NULL) return 0;
    return mFriendLevel;
}

int DeckPokemon::getLevel() const
{
    if (this == NULL) return 0;
    return mLevel;
}

u16 DeckPokemon::getPokemonID() const
{
    if (this == NULL) return 0;
    return mPokemonID;
}

u8 DeckTrainer::getComboActive(u8 index) const
{
    if (this == NULL) return 0;
    if (index >= 4) return 0;
    return mComboActive[index];
}

u16 DeckTrainer::getComboID(u8 index) const
{
    if (this == NULL) return 0;
    if (index >= 4) return 0;
    return mComboID[index];
}

u16 DeckTrainer::getFixedActionID() const
{
    if (this == NULL) return 0;
    return mFixedActionID;
}

void DeckTrainer::setAIID(u16 id)
{
    if (this == NULL) return;
    mAIID = id;
}

u16 DeckTrainer::getAIID() const
{
    if (this == NULL) return 0;
    return mAIID;
}

void DeckTrainer::setPokemonDataID(u8 index, u16 id)
{
    if (this == NULL) return;
    if (index >= 6) return;
    mPokemonDataID[index] = id;
}

u16 DeckTrainer::getDarkPokemonDataID(u8 index) const
{
    if (this == NULL) return 0;
    if (index >= 6) return 0;
    if (isDarkPokemon(index)) return mPokemonDataID[index];
    return 0;
}

u16 DeckTrainer::getPokemonDataID(u8 index) const
{
    if (this == NULL) return 0;
    if (index >= 6) return 0;
    u32 darkID = mPokemonDataID[index];
    if (isDarkPokemon(index)) {
        DeckDarkPokemon* record;
        if (_deckDarkPokemonSize <= darkID) {
            record = NULL;
        } else {
            record = &_deckDarkPokemon[darkID];
        }
        if (record == NULL) return 0;
        return record->getDeckPokemonID();
    }
    return darkID;
}

void DeckTrainer::setTrainerMsg(u8 index, u16 id)
{
    if (this == NULL) return;
    if (index >= 4) return;
    mTrainerMsg[index] = id;
}

u16 DeckTrainer::getTrainerMsg(u8 index) const
{
    if (this == NULL) return 0;
    if (index >= 4) return 0;
    return mTrainerMsg[index];
}

void DeckTrainer::setIntroWZX(u16 id)
{
    if (this == NULL) return;
    mIntroWZX = id;
}

u16 DeckTrainer::getIntroWZX() const
{
    if (this == NULL) return 0;
    return mIntroWZX;
}

void DeckTrainer::setTrainerPKX(u16 id)
{
    if (this == NULL) return;
    mTrainerPKX = id;
}

u16 DeckTrainer::getTrainerPKX() const
{
    if (this == NULL) return 0;
    return mTrainerPKX;
}

void DeckTrainer::setTrainerItem(u8 index, u16 id)
{
    if (this == NULL) return;
    if (index >= TRAINER_ITEM_SLOT_COUNT) return;
    mTrainerItem[index] = id;
}

u16 DeckTrainer::getTrainerItem(u8 index) const
{
    if (this == NULL) return 0;
    if (index >= TRAINER_ITEM_SLOT_COUNT) return 0;
    return mTrainerItem[index];
}

void DeckTrainer::setTrainerName(u16 id)
{
    if (this == NULL) return;
    mTrainerName = id;
}

u16 DeckTrainer::getTrainerName() const
{
    if (this == NULL) return 0;
    return mTrainerName;
}

void DeckTrainer::setTrainerKind(u8 kind)
{
    if (this == NULL) return;
    mTrainerKind = kind;
}

u8 DeckTrainer::getTrainerKind() const
{
    if (this == NULL) return 0;
    return mTrainerKind;
}
