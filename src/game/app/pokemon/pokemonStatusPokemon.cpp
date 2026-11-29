#include <Pokemon.h>
#include <GSmsg.h>
#include <pokemonDataBios.h>
#include <relglobal.h>
#include <libc/memory.h>

const u16 POKEMON_POOL_FRIEND_LEVEL_MAX = 255;
const u16 POKEMON_EFFORT_MAX = 255;
const int POKEMON_STATUS_RND_MAX = 31;
const int POKEMON_SEIKAKU_COUNT = 25;
const int POKEMON_NAME_LENGTH = 11;

const long POKEMON_DARK_POINT_MAX = 6553500;
const unsigned long POKEMON_RARE_PARAM_LIMIT = 8;

void Pokemon::setReversMode(bool enabled)
{
    DarkPokemon *darkPokemon = getDarkPokemon();
    if (darkPokemon != 0) {
        darkPokemon->setReversMode(enabled);
    }
}

bool Pokemon::isReversMode() const
{
    const DarkPokemon *darkPokemon = getDarkPokemon();
    if (darkPokemon == 0) {
        return false;
    }
    return darkPokemon->isReversMode();
}

bool Pokemon::isLegend() const
{
    u16 species;
    u32 i;

    if (getPokemonDataId() == 0) {
        return false;
    }
    for (i = 0; i < *legendPokemonData_number; i++) {
        species = legendPokemonData[i];
        if (species == 0) {
            return false;
        }
        if (species == getPokemonDataId()) {
            return true;
        }
    }
    return false;
}

bool Pokemon::isHatena() const
{
    u16 species = getPokemonDataId();

    if (species == 0) {
        return true;
    }
    if (pokemonDB_GetName(species) == 0) {
        return true;
    }
    if (species >= *pokemon_data_number) {
        return true;
    }
    return false;
}

bool Pokemon::checkValid() const
{
    return pokemonCheckValid((Pokemon *)this);
}

void Pokemon::setPoolFriendLevel(u16 level)
{
    DarkPokemon *darkPokemon = getDarkPokemon();
    if (darkPokemon != 0) {
        level = level < POKEMON_POOL_FRIEND_LEVEL_MAX ? level : POKEMON_POOL_FRIEND_LEVEL_MAX;
        darkPokemon->setPoolFriendLevel(level);
    }
}

void Pokemon::setPoolExp(unsigned long exp)
{
    DarkPokemon *darkPokemon = getDarkPokemon();
    if (darkPokemon != 0) {
        darkPokemon->setPoolExp(exp);
    }
}

void Pokemon::setDarkPoint(float point)
{
    DarkPokemon *darkPokemon = getDarkPokemon();
    if (darkPokemon != 0) {
        darkPokemon->setDarkPoint(point < POKEMON_DARK_POINT_MAX ? point : POKEMON_DARK_POINT_MAX);
    }
}

void Pokemon::setDarkPointDirect(long point)
{
    DarkPokemon *darkPokemon = getDarkPokemon();
    if (darkPokemon != 0) {
        darkPokemon->setDarkPointDirect(point < POKEMON_DARK_POINT_MAX ? point : POKEMON_DARK_POINT_MAX);
    }
}

u16 Pokemon::getPoolFriendLevel() const
{
    const DarkPokemon *darkPokemon = getDarkPokemon();
    if (darkPokemon == 0) {
        return 0;
    }
    return darkPokemon->getPoolFriendLevel();
}

unsigned long Pokemon::getPoolExp() const
{
    const DarkPokemon *darkPokemon = getDarkPokemon();
    if (darkPokemon == 0) {
        return 0;
    }
    return darkPokemon->getPoolExp();
}

float Pokemon::getDarkPoint() const
{
    const DarkPokemon *darkPokemon = getDarkPokemon();
    if (darkPokemon == 0) {
        return -1.0f;
    }
    return darkPokemon->getDarkPoint();
}

long Pokemon::getDarkPointDirect() const
{
    const DarkPokemon *darkPokemon = getDarkPokemon();
    if (darkPokemon == 0) {
        return -1;
    }
    return darkPokemon->getDarkPointDirect();
}

const DarkPokemon *Pokemon::getDarkPokemon() const
{
    return darkPokemonGetDarkPokemon(getDarkpokemonDataID());
}

DarkPokemon *Pokemon::getDarkPokemon()
{
    return darkPokemonGetDarkPokemon(getDarkpokemonDataID());
}

bool Pokemon::isDarkPokemon() const
{
    u16 darkID = getDarkpokemonDataID();
    if (darkID == 0) {
        return false;
    }
    return !darkPokemonBiosGetReliveFlag(darkID);
}

u8 Pokemon::getSex() const
{
    return pokemonGetSex((Pokemon *)this);
}

u8 Pokemon::isTokuseiFlag() const
{
    if (pokemonDataBiosGetTokuseiDataId(getPokemonDataPtr(), 1) == 0) {
        return false;
    }
    return mTokuseiFlag != 0;
}

#pragma dont_inline on
bool Pokemon::isRareParam(unsigned long trainerRnd, unsigned long pokemonRnd)
{
    return ((trainerRnd >> 16) ^ (trainerRnd & 0xFFFF) ^
            (pokemonRnd >> 16) ^ (pokemonRnd & 0xFFFF)) < POKEMON_RARE_PARAM_LIMIT;
}
#pragma dont_inline reset

u32 DarkPokemon::getWalkCount() const
{
    return mWalkCount;
}

void DarkPokemon::setWalkCount(u32 count)
{
    mWalkCount = count;
}

void DarkPokemon::setReversPattern(u8 pattern)
{
    mReversPattern = pattern;
}

u8 DarkPokemon::getReversPattern() const
{
    return mReversPattern;
}

s32 DarkPokemon::getInitDarkPointDirect() const
{
    return darkPokemonBiosGetDarkPoint(mDarkPokemonID);
}

void DarkPokemon::setCatchBallID(u16 ballID)
{
    mCatchBallID = ballID;
}

u8 DarkPokemon::getCatchBallID() const
{
    return mCatchBallID;
}

void DarkPokemon::setDarkPokemonID(u16 darkID)
{
    mDarkPokemonID = darkID;
}

u16 DarkPokemon::getDarkPokemonID() const
{
    return mDarkPokemonID;
}

void DarkPokemon::setPokemonID(u16 id)
{
    mPokemonID = id;
}

u16 DarkPokemon::getPokemonID() const
{
    return mPokemonID;
}

bool DarkPokemon::isSnach() const
{
    return getStatus() >= DARK_POKEMON_STATUS_SNATCHED;
}

bool DarkPokemon::isRelive() const
{
    return getStatus() == DARK_POKEMON_STATUS_RELIVED;
}

void DarkPokemon::setTrainerName(const u16 *name)
{
    for (int i = 0; i < 10; i++) {
        mTrainerName[i] = name[i];
    }
    mTrainerName[10] = 0;
}

const u16 *DarkPokemon::getTrainerName() const
{
    return mTrainerName;
}

void DarkPokemon::setStatusRnd(u8 status, u8 rnd)
{
    if (status >= 6) {
        return;
    }
    mStatusRandom[status] = rnd;
}

u8 DarkPokemon::getStatusRnd(u8 status) const
{
    if (status < 6) {
        return mStatusRandom[status];
    }
    return 0;
}

void DarkPokemon::setInformation(bool information)
{
    mInformation = information;
}

bool DarkPokemon::isInformation() const
{
    return mInformation != 0;
}

void DarkPokemon::setUpdate(bool update)
{
    mUpdate = update;
}

bool DarkPokemon::isUpdate() const
{
    return mUpdate != 0;
}

void DarkPokemon::setEscapeTime(u32 time)
{
    if (mStatus >= DARK_POKEMON_STATUS_SNATCHED) {
        return;
    }
    mSnatchTimeState = time;
}

u32 DarkPokemon::getEscapeTime() const
{
    if (mStatus < DARK_POKEMON_STATUS_SNATCHED) {
        return mSnatchTimeState;
    }
    return 0;
}

void DarkPokemon::setSnatchTime(u32 time)
{
    if (mStatus < DARK_POKEMON_STATUS_SNATCHED) {
        return;
    }
    mSnatchTimeState = time;
}

void DarkPokemon::setRnd(u32 rnd)
{
    mRandom = rnd;
}

u32 DarkPokemon::getRnd() const
{
    return mRandom;
}

void DarkPokemon::setCatchFloorId(u16 floorID)
{
    mCatchFloorId = floorID;
}

u16 DarkPokemon::getCatchFloorId() const
{
    return mCatchFloorId;
}

void DarkPokemon::setOrgTrainer(u16 trainer)
{
    mOrgTrainer = trainer;
}

u16 DarkPokemon::getOrgTrainer() const
{
    return mOrgTrainer;
}

void DarkPokemon::setSnatchIndex(u8 index)
{
    mSnatchIndex = index;
}

u8 DarkPokemon::getSnatchIndex() const
{
    return mSnatchIndex;
}

void DarkPokemon::getPlace(darkPokemonWhere &where, u8 &index) const
{
    where = (darkPokemonWhere)mPlace;
    index = mPlaceIndex;
}

void DarkPokemon::setWazaNew(u8 index, bool value)
{
    if (index >= 3) {
        return;
    }
    if (value) {
        mWazaNew |= 1 << index;
    }
    else {
        mWazaNew &= ~(1 << index);
    }
}

bool DarkPokemon::isWazaNew(u8 index) const
{
    if (index >= 3) {
        return false;
    }
    return (mWazaNew & (1 << index)) != 0;
}

void DarkPokemon::setPoolFriendLevel(u16 level)
{
    mPoolFriendLevel = level;
}

u16 DarkPokemon::getPoolFriendLevel() const
{
    return mPoolFriendLevel;
}

void DarkPokemon::setPoolExp(unsigned long exp)
{
    mPoolExp = exp;
}

unsigned long DarkPokemon::getPoolExp() const
{
    return mPoolExp;
}

void DarkPokemon::setDarkPointDirect(long point)
{
    mDarkPoint = point;
}

long DarkPokemon::getDarkPointDirect() const
{
    return mDarkPoint;
}

void DarkPokemon::setReversMode(bool mode)
{
    mReversMode = mode;
}

bool DarkPokemon::isReversMode() const
{
    return mReversMode != 0;
}

void DarkPokemon::setSnatchFromWho(darkPokemonSnatchWho who)
{
    mSnatchFromWho = who;
}

darkPokemonSnatchWho DarkPokemon::getSnatchFromWho() const
{
    return (darkPokemonSnatchWho)mSnatchFromWho;
}

void DarkPokemon::setSnatchInfoLevel(u8 level)
{
    mSnatchInfoLevel = level;
}

darkPokemonStatus DarkPokemon::getStatus() const
{
    return (darkPokemonStatus)mStatus;
}

void DarkPokemon::addStatus(darkPokemonStatus status)
{
    if (mStatus < (u32)status) {
        mStatus = status;
    }
}

void DarkPokemon::setStatus(darkPokemonStatus status)
{
    mStatus = status;
}

void DarkPokemon::init()
{
    memset(this, 0, sizeof(*this));
}

void Pokemon::setConditionTurnNow(u8 value)
{
    mConditionTurnNow = value;
}

u8 Pokemon::getConditionTurnNow() const
{
    return mConditionTurnNow;
}

void Pokemon::setConditionTurn(u8 value)
{
    mConditionTurn = value;
}

u8 Pokemon::getConditionTurn() const
{
    return mConditionTurn;
}

void Pokemon::setConditionCount(u8 value)
{
    mConditionCount = value;
}

u8 Pokemon::getConditionCount() const
{
    return mConditionCount;
}

void Pokemon::setCondition(u8 value)
{
    mCondition = value;
}

u8 Pokemon::getCondition() const
{
    return mCondition;
}

u16 Pokemon::getDarkpokemonDataID() const
{
    return mDarkPokemonDataId;
}

void Pokemon::setPara1Amari(u16 value)
{
    mPara1Amari = value;
}

void Pokemon::setAmari(u16 value)
{
    mAmari = value;
}

void Pokemon::setPcboxMark(u8 value)
{
    mPcBoxMark = value;
}

void Pokemon::setFriendLevel(u16 level)
{
    u16 friendLevel = POKEMON_FRIEND_LIMIT;
    if (level < POKEMON_FRIEND_LIMIT) {
        friendLevel = level;
    }
    mFriendLevel = friendLevel;
}

void Pokemon::setNimblenessRnd(u16 value)
{
    mStatusRnd.setNimbleness(value);
}

void Pokemon::setSpeDefRnd(u16 value)
{
    mStatusRnd.setSpeDef(value);
}

void Pokemon::setSpeAtkRnd(u16 value)
{
    mStatusRnd.setSpeAtk(value);
}

void Pokemon::setPhyDefRnd(u16 value)
{
    mStatusRnd.setPhyDef(value);
}

void Pokemon::setPhyAtkRnd(u16 value)
{
    mStatusRnd.setPhyAtk(value);
}

void Pokemon::setMaxHpRnd(u16 value)
{
    mStatusRnd.setMaxHp(value);
}

void Pokemon::setNimblenessEffort(u16 value)
{
    value = value < POKEMON_EFFORT_MAX ? value : POKEMON_EFFORT_MAX;
    mSpeedEffort = value;
}

void Pokemon::setSpeDefEffort(u16 value)
{
    value = value < POKEMON_EFFORT_MAX ? value : POKEMON_EFFORT_MAX;
    mSpecialDefenseEffort = value;
}

void Pokemon::setSpeAtkEffort(u16 value)
{
    value = value < POKEMON_EFFORT_MAX ? value : POKEMON_EFFORT_MAX;
    mSpecialAttackEffort = value;
}

void Pokemon::setPhyDefEffort(u16 value)
{
    value = value < POKEMON_EFFORT_MAX ? value : POKEMON_EFFORT_MAX;
    mDefenseEffort = value;
}

void Pokemon::setPhyAtkEffort(u16 value)
{
    value = value < POKEMON_EFFORT_MAX ? value : POKEMON_EFFORT_MAX;
    mAttackEffort = value;
}

void Pokemon::setMaxHpEffort(u16 value)
{
    value = value < POKEMON_EFFORT_MAX ? value : POKEMON_EFFORT_MAX;
    mHpEffort = value;
}

void Pokemon::setNimbleness(u16 value)
{
    mSpeedStat = value;
}

void Pokemon::setSpeDef(u16 value)
{
    mSpecialDefenseStat = value;
}

void Pokemon::setSpeAtk(u16 value)
{
    mSpecialAttackStat = value;
}

void Pokemon::setPhyDef(u16 value)
{
    mDefenseStat = value;
}

void Pokemon::setPhyAtk(u16 value)
{
    mAttackStat = value;
}

void Pokemon::setMaxHp(u16 value)
{
    mHpStat = value;
}

void Pokemon::setHp(u16 hp)
{
    mHp = hp;
    u16 maxHp = getMaxHp();
    if (maxHp < mHp) {
        mHp = maxHp;
    }
}

void Pokemon::setItemDataId(u16 id)
{
    mItemDataId = id;
}

void Pokemon::setExp(unsigned long exp)
{
    mExp = exp;
}

#pragma dont_inline on
void Pokemon::setNicknameOrgPtr(u16 *name)
{
    if (name != 0) {
        GScharLenCpy(mOriginalNickname, name, POKEMON_NAME_LENGTH);
    }
}

void Pokemon::setNicknamePtr(u16 *name)
{
    if (name != 0) {
        GScharLenCpy(mNickname, name, POKEMON_NAME_LENGTH);
        setNicknameOrgPtr(name);
    }
}
#pragma dont_inline reset

void Pokemon::setCatchTrainerNamePtr(u16 *name)
{
    if (name != 0) {
        GScharLenCpy(mTrainerName, name, POKEMON_NAME_LENGTH);
    }
}

void Pokemon::setCatchTrainerRnd(unsigned long rnd)
{
    mCatchTrainerRnd = rnd;
}

void Pokemon::setCatchTrainerSex(u8 sex)
{
    mCatchTrainerSex = sex;
}

void Pokemon::setCatchBallId(u8 ballId)
{
    mCatchBallId = ballId;
}

void Pokemon::setCatchLevel(u8 level)
{
    mCatchLevel = level;
}

void Pokemon::setCatchFloorId(u16 floorId)
{
    mCatchFloorId = floorId;
}

void Pokemon::setRnd(unsigned long rnd)
{
    mPersonality = rnd;
}

u16 Pokemon::getPara1Amari() const
{
    return mPara1Amari;
}

u16 Pokemon::getAmari() const
{
    return mAmari;
}

bool Pokemon::isFuseiFlag() const
{
    return mFuseiFlag;
}

u8 Pokemon::getPcboxMark() const
{
    return mPcBoxMark;
}

u16 Pokemon::getFriendLevel() const
{
    return mFriendLevel;
}

u16 Pokemon::getItemDataId() const
{
    return mItemDataId;
}

u8 Pokemon::getLevel() const
{
    return mLevel;
}

u16 Pokemon::getHp() const
{
    return mHp;
}

u16 *Pokemon::getNicknamePtr()
{
    return mNickname;
}

u16 Pokemon::getNimblenessRnd() const
{
    return mStatusRnd.getNimbleness();
}

u16 Pokemon::getSpeDefRnd() const
{
    return mStatusRnd.getSpeDef();
}

u16 Pokemon::getSpeAtkRnd() const
{
    return mStatusRnd.getSpeAtk();
}

u16 Pokemon::getPhyDefRnd() const
{
    return mStatusRnd.getPhyDef();
}

u16 Pokemon::getPhyAtkRnd() const
{
    return mStatusRnd.getPhyAtk();
}

u16 Pokemon::getMaxHpRnd() const
{
    return mStatusRnd.getMaxHp();
}

u16 Pokemon::getNimblenessEffort() const
{
    return mSpeedEffort;
}

u16 Pokemon::getSpeDefEffort() const
{
    return mSpecialDefenseEffort;
}

u16 Pokemon::getSpeAtkEffort() const
{
    return mSpecialAttackEffort;
}

u16 Pokemon::getPhyDefEffort() const
{
    return mDefenseEffort;
}

u16 Pokemon::getPhyAtkEffort() const
{
    return mAttackEffort;
}

u16 Pokemon::getMaxHpEffort() const
{
    return mHpEffort;
}

u16 Pokemon::getNimbleness() const
{
    return mSpeedStat;
}

u16 Pokemon::getSpeDef() const
{
    return mSpecialDefenseStat;
}

u16 Pokemon::getSpeAtk() const
{
    return mSpecialAttackStat;
}

u16 Pokemon::getPhyDef() const
{
    return mDefenseStat;
}

u16 Pokemon::getPhyAtk() const
{
    return mAttackStat;
}

u16 Pokemon::getMaxHp() const
{
    return mHpStat;
}

GamedataAttest *Pokemon::getAttest()
{
    return &mAttest;
}

#pragma dont_inline on
unsigned long Pokemon::getRnd() const
{
    return mPersonality;
}
#pragma dont_inline reset

#pragma dont_inline on
u16 Pokemon::getPokemonDataId() const
{
    return mPokemonDataId;
}
#pragma dont_inline reset

bool Pokemon::isRare() const
{
    return isRareParam(getCatchTrainerRnd(), getRnd());
}

u8 Pokemon::getSeikaku() const
{
    return getRnd() % POKEMON_SEIKAKU_COUNT;
}

void Pokemon::initCondition()
{
    mCondition = 0;
    mConditionCount = 0;
    mConditionTurn = 0;
    mConditionTurnNow = 0;
}

void Pokemon::copyCondition(const Pokemon *other)
{
    mCondition = other->mCondition;
    mConditionCount = other->mConditionCount;
    mConditionTurn = other->mConditionTurn;
    mConditionTurnNow = other->mConditionTurnNow;
}

PokemonRibbon *Pokemon::getRibbon()
{
    return &mRibbonData;
}

PokemonWaza *Pokemon::getPokemonWaza(u16 index)
{
    if (index < POKEMON_WAZA_COUNT) {
        return &mWaza[index];
    }
    return 0;
}

PokemonData *Pokemon::getPokemonDataPtr() const
{
    u16 id = getPokemonDataId();
    if (id >= *pokemon_data_number) {
        return 0;
    }
    return &pokemon_data[id];
}

unsigned long Pokemon::getCatchTrainerRnd() const
{
    return mCatchTrainerRnd;
}

void Pokemon::clear()
{
    memset(this, 0, sizeof(Pokemon));
}

void PokemonStatusRnd::setNimbleness(u8 value)
{
    mNimbleness = value < POKEMON_STATUS_RND_MAX ? value : POKEMON_STATUS_RND_MAX;
}

void PokemonStatusRnd::setSpeDef(u8 value)
{
    mSpeDef = value < POKEMON_STATUS_RND_MAX ? value : POKEMON_STATUS_RND_MAX;
}

void PokemonStatusRnd::setSpeAtk(u8 value)
{
    mSpeAtk = value < POKEMON_STATUS_RND_MAX ? value : POKEMON_STATUS_RND_MAX;
}

void PokemonStatusRnd::setPhyDef(u8 value)
{
    mPhyDef = value < POKEMON_STATUS_RND_MAX ? value : POKEMON_STATUS_RND_MAX;
}

void PokemonStatusRnd::setPhyAtk(u8 value)
{
    mPhyAtk = value < POKEMON_STATUS_RND_MAX ? value : POKEMON_STATUS_RND_MAX;
}

void PokemonStatusRnd::setMaxHp(u8 value)
{
    mMaxHp = value < POKEMON_STATUS_RND_MAX ? value : POKEMON_STATUS_RND_MAX;
}

u8 PokemonStatusRnd::getNimbleness() const
{
    return mNimbleness;
}

u8 PokemonStatusRnd::getSpeDef() const
{
    return mSpeDef;
}

u8 PokemonStatusRnd::getSpeAtk() const
{
    return mSpeAtk;
}

u8 PokemonStatusRnd::getPhyDef() const
{
    return mPhyDef;
}

u8 PokemonStatusRnd::getPhyAtk() const
{
    return mPhyAtk;
}

u8 PokemonStatusRnd::getMaxHp() const
{
    return mMaxHp;
}

