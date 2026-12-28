#include <types.h>
#include <CMenuGlobalState.h>
#include <CMetaMenu.h>
#include <GSmemory.h>
#include <GSgfx.h>
#include <GSmodel.h>
#include <GSprim.h>
#include <PocketVec.h>
#include <math.h>
#include <string.h>
#include <menuReliveHall.h>
#include <menuIds.h>
#include <messageIds.h>
#include <menuItemBios.h>
#include <menuPocketTool.h>
#include <menuPtSpriteWork.h>
#include <pokemonRelive.h>
#include <menuPokemonStatus.h>
#include <menuReliveMeter.h>
#include <menuPokemonCursor.h>
#include <relivehall.h>
#include <sprite.h>
#include <window.h>
#include <pcbox.h>
#include <winSprite.h>
#include <menuInfoWindow.h>
#include <winMsg.h>
#include <GSinput.h>
#include <GSmsg.h>
#include <msgctrl.h>
#include <zokusei.h>
#include <pokecolo.h>
#include <pokemonDataBios.h>
#include <CAnt.h>
#include <GSfsys.h>
#include <GSres.h>
#include <floor.h>
#include <camera.h>
#include <app/camera/CameraType.h>
#include <fsysResourceIds.h>
#include <fsysGroupIds.h>
#include <soundIds.h>
#include <scriptModel.h>
#include <new.h>

GSgfxColAu8 relivehallAisyou2ColorTbl[3] = {
    {40, 0, 255, 255},
    {40, 170, 255, 255},
    {200, 240, 255, 255},
};

long pcReliveHallSoundTbl[5] = {
    SOUND_SE_RELIVE_HALL_CURSOR,
    SOUND_SE_RELIVE_HALL_CONFIRM,
    SOUND_SE_RELIVE_HALL_CANCEL,
    SOUND_SE_MENU_OPEN,
    SOUND_SE_MENU_CLOSE,
};

static bool _isHologramTransition;

namespace {

#define RELIVE_HALL_DEG_TO_RAD(angle) ((angle) * M_PI / 180.0f)

enum ReliveHallStageModel {
    STAGE_MODEL_FLOOR,
    STAGE_MODEL_BACKGROUND,
    STAGE_MODEL_COUNT
};

enum ReliveHallCursorSlot {
    FIRST_DANCER_SLOT,
    LAST_DANCER_SLOT = 5,
    VISITOR_SLOT,
    PC_BOX_SLOT,
    EXIT_SLOT,
    CURSOR_SLOT_COUNT
};

static const float FULL_TURN = (float)(2.0 * M_PI);
static const float DANCER_DIR_DOWN_LEFT = RELIVE_HALL_DEG_TO_RAD(225.0f);
static const float DANCER_DIR_UP_LEFT = RELIVE_HALL_DEG_TO_RAD(315.0f);
static const int STAGE_PREVIEW_SPACING = 66;
static const int PASSION_METER_SEGMENTS = 13;
static const unsigned long WHITE_RGB = 0xFFFFFF00;
static const int CURSOR_SEARCH_ANGLE_STEP = 15;
static const int CURSOR_SEARCH_ANGLE_MAX = 60;
static const float STAGE_MARKER_SWEEP_RANGE = RELIVE_HALL_DEG_TO_RAD(360.0f * 1.2f);

const PocketVec<short> circlePosition = {320, 280};
const PocketVec<float> fcirclePosition = {320.0f, 280.0f};

s16 stageXAdjustTbl[CReliveHall::STAGE_MAX] = {
    0, 0, 0, 0, 1, 1, 1, 1, 2,
};

u8 starFadeTbl[9] = {
    255, 215, 175, 135, 95, 55, 0, 0, 0,
};

float blurScaleTbl[9] = {
    1.0f, 0.85f, 0.7f, 0.55f, 0.4f, 0.25f, 0.0f, 0.0f, 0.0f,
};

float starRollScaleTbl[10] = {
    1.1f, 0.85f, 1.0f, 0.9f, 1.1f, 0.9f, 0.85f, 1.1f, 1.0f, 0.85f,
};

float dancerDirectionTbl[5][4] = {
    {0.0f, 0.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 0.0f, 0.0f},
    {0.0f, M_PI, 0.0f, 0.0f},
    {0.0f, (float)(2.0 * M_PI / 3.0), (float)(4.0 * M_PI / 3.0), 0.0f},
    {DANCER_DIR_UP_LEFT, (float)(M_PI / 4.0), (float)(3.0 * M_PI / 4.0), DANCER_DIR_DOWN_LEFT},
};

float dancerDrawAngleTbl[5][4] = {
    {0.0f, 0.0f, 0.0f, 0.0f},
    {RELIVE_HALL_DEG_TO_RAD(83.0f), 0.0f, 0.0f, 0.0f},
    {RELIVE_HALL_DEG_TO_RAD(83.0f), RELIVE_HALL_DEG_TO_RAD(97.0f), 0.0f, 0.0f},
    {RELIVE_HALL_DEG_TO_RAD(83.0f), RELIVE_HALL_DEG_TO_RAD(111.0f), RELIVE_HALL_DEG_TO_RAD(248.0f), 0.0f},
    {RELIVE_HALL_DEG_TO_RAD(276.4f), RELIVE_HALL_DEG_TO_RAD(83.6f), RELIVE_HALL_DEG_TO_RAD(96.4f), RELIVE_HALL_DEG_TO_RAD(263.6f)},
};

float _markerDancerEmptyDirTbl[4][4] = {
    {0.0f, 0.0f, 0.0f, 0.0f},
    {M_PI, 0.0f, 0.0f, 0.0f},
    {(float)(M_PI / 2.0), (float)(3.0 * M_PI / 2.0), 0.0f, 0.0f},
    {(float)(M_PI / 3.0), M_PI, RELIVE_HALL_DEG_TO_RAD(300.0f), 0.0f},
};

PocketVec<short> _cursorPositionTblDefault[CURSOR_SLOT_COUNT] = {
    {-1, -1},
    {-1, -1},
    {-1, -1},
    {-1, -1},
    {-1, -1},
    {-1, -1},
    {320, 280},
    {198, 428},
    {539, 428},
};

GSgfxColAu8 _passion2ColorTbl[PASSION_METER_SEGMENTS] = {
    {40, 0, 255, 255},
    {40, 85, 255, 255},
    {40, 170, 255, 255},
    {120, 205, 255, 255},
    {200, 240, 255, 255},
    {200, 240, 255, 255},
    {200, 240, 255, 255},
    {200, 240, 255, 255},
    {200, 240, 255, 255},
    {200, 240, 255, 255},
    {200, 240, 255, 255},
    {200, 240, 255, 255},
    {200, 240, 255, 255},
};

float starScaleByCompatibility[3] = {
    0.6f, 0.8f, 1.0f,
};

struct SReliveHallCircleParam {
    long mLineWidth;
    float mFadeOuter;
    long mRadius;
    float mFadeInner;
};

SReliveHallCircleParam circleParamTbl[3] = {
    {1, 0.75f, 1, 0.3f},
    {2, 1.5f, 2, 0.6f},
    {3, 2.25f, 3, 0.9f},
};

long localWindowIdTbl[8] = {
    MENU_ID_RELIVE_HALL_MAIN,
    MENU_ID_RELIVE_HALL_STAGE_CURSOR,
    MENU_ID_RELIVE_HALL_STAGE_INFO,
    MENU_ID_PC_BOX_PARTY_LIST,
    MENU_ID_RELIVE_HALL_DIRECTION,
    MENU_ID_DUEL_PANEL_1,
    MENU_ID_TUTORIAL_TALK,
    MENU_ID_EMPTY_MENU,
};

struct SReliveHallMessageSet {
    long mCount;
    unsigned long mMessage[5];
};

SReliveHallMessageSet actionMenuCatchVisitorOnPokemon = {
    4, {MSG_RELIVE_HALL_CHANGE, MSG_RELIVE_HALL_CHANGE_PAIR, MSG_RELIVE_HALL_STATUS, MSG_RELIVE_HALL_CANCEL, 0},
};

SReliveHallMessageSet actionMenuCatchVisitor = {
    3, {MSG_RELIVE_HALL_CHANGE, MSG_RELIVE_HALL_STATUS, MSG_RELIVE_HALL_CANCEL, 0, 0},
};

SReliveHallMessageSet actionMenuCatchPokemonWithPair = {
    4, {MSG_RELIVE_HALL_PUT_DOWN, MSG_RELIVE_HALL_CHANGE_PAIR, MSG_RELIVE_HALL_STATUS, MSG_RELIVE_HALL_CANCEL, 0},
};

SReliveHallMessageSet actionMenuCatchPokemon = {
    3, {MSG_RELIVE_HALL_PUT_DOWN, MSG_RELIVE_HALL_STATUS, MSG_RELIVE_HALL_CANCEL, 0, 0},
};

SReliveHallMessageSet actionMenuPickupPokemonWithPair = {
    4, {MSG_RELIVE_HALL_PICK_UP, MSG_RELIVE_HALL_CHANGE_PAIR, MSG_RELIVE_HALL_STATUS, MSG_RELIVE_HALL_CANCEL, 0},
};

SReliveHallMessageSet actionMenuPickupPokemon = {
    3, {MSG_RELIVE_HALL_PICK_UP, MSG_RELIVE_HALL_STATUS, MSG_RELIVE_HALL_CANCEL, 0, 0},
};

struct SReliveHallMessageRecord {
    SReliveHallMessageSet *mSet;
    long mWork[2];
};

class CMenuReliveHall;
class SCircle;

CMenuReliveHall *pMenuReliveHall;
long _lastViewStage;

void _menuDrawReliveMeter(Pokemon *pokemon, long x, long y, long width, long height, u8 alpha,
                          GSgfxLayerID layer, long stage);

class SCircle {
public:
    void draw();
    void allSwOff();
    void setFade(u8 fade);
    void setSwPrime(int startDegree, int endDegree, bool on);
    void setSw(float startAngle, float endAngle, bool on);
    void drawPixelAll(int x, int y, int degree);
    void drawPixelOne(int x, int y, int degree);
    void init(float fadeOuter, int radius, float fadeInner, GSgfxColAu8 color);

private:
    static const long PIXEL_MAX = 10240;
    static const int BITMAP_STRIDE = 640;
    static const int BITMAP_SIZE = 32000;

    struct Pixel {
        s16 mDegree;
        u16 mX;
        u16 mY;
        u8 mAlpha;
    };

    float mFadeOuter;
    int mRadius;
    float mFadeInner;
    Pixel mPixels[PIXEL_MAX];
    int mPixelCount;
    GSivec2 mPositions[PIXEL_MAX];
    GSgfxColAu8 mColors[PIXEL_MAX];
    bool mSw[PIXEL_MAX];
    unsigned long *mBitmap;
    int mDegreeCount[361];
};

class CStick {
public:
    void update();

    u8 getOn() const
    {
        return mOn;
    }

    u8 getTrigger() const
    {
        return mTrigger;
    }

    float getDirection() const
    {
        return mDirection;
    }

private:
    friend class CMenuReliveHall;
    u8 mTrigger;
    u8 mOn;
    u8 mPrevOn;
    float mDirection;
    unsigned long mTimer;
};


class SPokemonView {
public:
    PocketVec<short> getPosition();
    Pokemon *getPokemon();
    Pokemon *getPokemonWithPickupOverride();
    long getIndex();

    bool isHidden() const
    {
        return mHidden;
    }

    float getDrawAngle() const
    {
        return mDrawAngle;
    }

    CAnt &getAnt()
    {
        return mAnt;
    }

private:
    friend class CMenuReliveHall;

    bool mEmptyDancer;
    bool mHidden;
    float mDirection;
    float mStartDirection;
    float mTargetDirection;
    CAnt mAnt;
    float mDrawAngle;
    float mStartDrawAngle;
    float mTargetDrawAngle;
};

class CMenuReliveHall : public CMetaMenu {
    enum State {
        STATE_IDLE,
        STATE_INIT,
        STATE_MAIN,
        STATE_ACTION_MENU,
        STATE_STATUS,
        STATE_CHANGE_CENTER,
        STATE_OPEN_PC_BOX,
        STATE_HOLDING_POKEMON,
        STATE_CONFIRM_EXIT,
        STATE_EXIT
    };

    enum AnimationState {
        ANIMATION_NONE,
        ANIMATION_CHANGE_STAGE,
        ANIMATION_MOVE_DANCERS,
        ANIMATION_SHOW_EMPTY_MARKERS,
        ANIMATION_SHOW_DANCER_MARKERS,
        ANIMATION_HIDE_DANCER_MARKERS,
        ANIMATION_MOVE_CURSOR,
        ANIMATION_EXCHANGE_POKEMON
    };

public:
    virtual void drawAll();
    virtual bool isAnimationStateNone();
    virtual void updateAll();

    void init(CMenuGlobalState &state);
    void initCircles();
    void main(CMenuGlobalState &state);
    void loadDatas();
    void unloadDatas();
    void setStage(int stage);
    void moveStage(int stage);

    void drawStarLightOne(long index, float x, float y, long trailIndex);
    void drawDancerHitEffect();
    void drawDancerStarLight();
    void drawStarHitEffect(float x, float y, float scale);
    float starTimeFromBorn(float &x, float &y, float angle);
    float calcStarDir(int index, int starCount);
    void infoMessageDisplay3Line(unsigned long messageID);
    void infoMessageDisplay(unsigned long messageID);
    void drawVisitorHitEffect();
    void drawVisitorStarLight(long index, SPokemonView *view);
    void drawVsitorLine(long index, SPokemonView *view);
    SPokemonView *getPokemonViewByClockwizePositionWithCatch(int position);
    void setCircleSw();
    void drawStagePokemon();
    void drawMarkers(bool draw);
    void draw9StageInfo();
    void drawStageCursor();
    void drawStatusPanel();
    bool catchInDancerSlot();
    void drawMainBG();
    void stateDirChangeWinDraw(long direction);
    void stateDirChangeProc();

    void actionStatus();
    Pokemon *actionStatusCallback(Pokemon *pokemon, MENU_POKEMON_CB_TYPE type);
    void actionPut();
    void actionPickup();
    void actionChange();
    void editAfterDp0VisitorCheck();
    void actionDecide(unsigned long itemID);
    long actionMenuMain();
    long actionYesNo()
    {
        unsigned long menuTbl[2] = { MSG_CHOICE_YES, MSG_CHOICE_NO };
        mInfoWindow.open(mGlobalState->mMode == CMenuGlobalState::TRANSITION_HOLOGRAM ? MSG_RELIVE_HALL_CONFIRM_HOLOGRAM_EXIT : MSG_RELIVE_HALL_CONFIRM_EXIT, false);
        long result = actionMenu(menuTbl, 2, 507, 140, 0);
        mInfoWindow.close();
        return result;
    }
    int getPassion(int *giveStageQuantity);
    int getTempo(bool withCatch);
    int getTempoPassion(int *giveStageQuantity, bool withCatch, bool useTempo);
    int getDirToAisyou(float angle);
    GSgfxColAu8 getCircleColorAisyou(float &angle, float &direction, int &compatibility, int position);
    GSgfxColAu8 positionToAisyouColor(int position, int partnerPosition);
    GSgfxColAu8 pokemonToAisyouColor(Pokemon *pokemon, Pokemon *partner);
    int pokemonToAisyou(Pokemon *pokemon, Pokemon *partner);
    long dancerPositionQuantityWithCatch();
    Pokemon *getVisitorWithCatch();
    Pokemon *getPokemonFromPositionWithCatch(int position);
    long cursorMoveDirSearch(PocketVec<short> *positions, int direction, int angleLimit);
    void cursorMoveDir(int direction);
    void animationStateUpdate();
    bool animationProcessButtonInterrupt();
    void animationDataReset();
    long getQuantityMarkerDancerEmpty();
    long getQuantityMarkerDancerOnPlusDancerEmpty();
    bool cursorHoldsDarkPokemon();
    bool cursorHoldsNonDarkPokemon();
    void cursorPositionDecideAtStageChange(int position);
    bool cursorHoldsDancer();
    void makeCursorPositionTbl(PocketVec<short> *tbl);
    void dancerMoveAnimationOne(SPokemonView &view, float rate);
    void dancerMoveAnimationAll(float rate);
    void dancerMoveAnimationKick(float *directions, float *drawAngles, bool withCursorSlot, float cursorDirection);
    void resetViewAll();
    Pokemon *getCurrentPokemonPointer();
    Pokemon *getStatusDisplayVisitorGetPointer();
    void resetStatusDisplayVisitor();
    void setStatusDisplayVisitor(Pokemon *pokemon);
    void aButtomAction();
    void stateMainProc();
    void loop();

private:
    friend class SPokemonView;

    u8 mReservedMenuState[4];
    long mSelectedStage;
    CReliveStage *mStage;
    SPokemonView mViews[CURSOR_SLOT_COUNT];
    long mSavedCursorPosition;
    SReliveHallMessageRecord mActionMenu;
    CStick mStick;
    SCircle mCircles[3];
    struct SStageAssets {
        unsigned long mScriptResources[STAGE_MODEL_COUNT];
        GSmodel *mModels[STAGE_MODEL_COUNT];
    } mStageAssets;
    CMenuPokemonCursor *mCursor;
    PocketVec<short> mCursorPositions[CURSOR_SLOT_COUNT];
    CInfoWindow mInfoWindow;
    long mTempoBase;
    Pokemon mStatusDisplayVisitor;
    bool mStatusDisplayVisitorValid;
    CState mSubState;
    struct SMarkerSection {
        u8 mStageMarkerAlpha;
        u8 mStarEffectAlpha;
        u8 mVisitorMarkerAlpha;
        u8 mEmptyMarkerAlpha;
        u8 mDancerMarkerAlpha;
        PocketVec<short> mSavedMarkerPositions[CURSOR_SLOT_COUNT];
        u8 mReservedMarkerData[38];
        struct STempoBoost {
            u8 mActive;
            float mRate;
        } mTempoBoost;
        inline void resetMarkers()
        {
            PocketVec<short> *position = mSavedMarkerPositions;
            for (unsigned long i = 0; i < CURSOR_SLOT_COUNT; i++, position++) {
                position->x = -1;
                position->y = -1;
            }
            mVisitorMarkerAlpha = 255;
            mDancerMarkerAlpha = 255;
            mEmptyMarkerAlpha = 255;
            mStarEffectAlpha = 255;
            mStageMarkerAlpha = 255;
            memset(&mTempoBoost, 0, sizeof(mTempoBoost));
        }
    } mMarkerSection;
    u8 mReservedTail[4];
};

void thisExec(CMenuGlobalState &state);
void thisFree();
void thisNew();
void _stateDirChangeProcHook(CMetaMenu *menu, long direction);
Pokemon *_cbMenuPokemonStatus(Pokemon *pokemon, MENU_POKEMON_CB_TYPE type, long id);
PocketVec<short> _circleDirToPosition(float angle);
void menuPtSpriteDrawArrow(unsigned short spriteID, unsigned long rgba, float roll, int y);
bool isDirRegionInReverseClockwise(float start, float end, float angle);
void _antZokuseiDraw(SPokemonView &view);
void _antDraw(SPokemonView &view);
void _antDraw(SPokemonView &view, PocketVec<short> position);
u8 rate01ToAlphaFrom50(float rate);
void _relivehallTempoBarSpriteSetting(tagWINDOW_WORK *window, unsigned long itemID, int tempo, u8 alpha,
                                      bool drawBar);

inline long SPokemonView::getIndex()
{
    return this - pMenuReliveHall->mViews;
}

static inline GSvec2 _mkVec(float x, float y)
{
    GSvec2 v;
    v.x = x;
    v.y = y;
    return v;
}

void CStick::update()
{
    mPrevOn = mOn;
    s8 leftY = GSinputGetLeftStickYData(GS_INPUT_PORT_1, false);
    s8 leftX = GSinputGetLeftStickXData(GS_INPUT_PORT_1, false);
    s8 rightY = GSinputGetRightStickYData(GS_INPUT_PORT_1, false);
    s8 rightX = GSinputGetRightStickXData(GS_INPUT_PORT_1, false);

    mDirection = 0.0f;
    if ((leftX < 0 ? -leftX : leftX) > 32 || (leftY < 0 ? -leftY : leftY) > 32)
    {
        mDirection = xy2dir((float)leftX, (float)leftY);
        mOn = true;
    }
    else if ((rightX < 0 ? -rightX : rightX) > 22 || (rightY < 0 ? -rightY : rightY) > 22)
    {
        mDirection = xy2dir((float)rightX, (float)rightY);
        mOn = true;
    }
    else
    {
        mOn = false;
    }

    mTrigger = false;
    bool held = false;
    if (mOn && !mPrevOn)
    {
        mTrigger = true;
    }
    else if (mOn && mOn == mPrevOn)
    {
        if (mTimer >= 12)
        {
            mTrigger = mOn;
        }
        else
        {
            held = true;
        }
    }
    if (held)
    {
        mTimer++;
    }
    else
    {
        mTimer = 0;
    }
}

u8 rate01ToAlphaFrom50(float rate)
{
    return (u8)(rate * 205.0f + 50.0f);
}

void _menuDrawReliveMeter(Pokemon *pokemon, long x, long y, long width, long height, u8 alpha,
                          GSgfxLayerID layer, long stage)
{
    menuDrawReliveMeter3(pokemon, x, y, width, height, alpha, layer);
}

Pokemon *SPokemonView::getPokemon()
{
    long index = getIndex();
    if (index < pMenuReliveHall->mStage->getDancerQuantity()) {
        return pMenuReliveHall->mStage->getDancerPointer(index);
    }
    if (index == VISITOR_SLOT) {
        return pMenuReliveHall->mStage->getVisitorPointer();
    }
    return NULL;
}

Pokemon *SPokemonView::getPokemonWithPickupOverride()
{
    if (pMenuReliveHall->mCursor->isCatchPokemon()) {
        long index = getIndex();
        long position = pMenuReliveHall->mCursor->getPositionIndex();
        if (position == index) {
            return pMenuReliveHall->mCursor->getPokemonPointer();
        }
    }
    return getPokemon();
}

PocketVec<short> SPokemonView::getPosition()
{
    return _circleDirToPosition(mDirection);
}

inline void CMenuReliveHall::initCircles()
{
    for (unsigned long i = 0; i < 3; i++) {
        mCircles[i].init(circleParamTbl[i].mFadeOuter, circleParamTbl[i].mRadius, circleParamTbl[i].mFadeInner, relivehallAisyou2ColorTbl[i]);
    }
}

void CMenuReliveHall::init(CMenuGlobalState &state)
{
    CMetaMenu::init(pcReliveHallSoundTbl);
    mSelectedStage = -1;
    mStage = NULL;
    memset(mViews, 0, sizeof(mViews));
    mSavedCursorPosition = 0;
    memset(&mActionMenu, 0, sizeof(mActionMenu));
    memset(&mStick, 0, sizeof(CStick));
    initCircles();
    memset(&mStageAssets, 0, sizeof(mStageAssets));
    mState.init();
    mGlobalState = NULL;
    mCursor = NULL;
    memset(mCursorPositions, 0, sizeof(mCursorPositions));
    mTempoBase = 0;
    pokemonInit(&mStatusDisplayVisitor);
    mStatusDisplayVisitorValid = false;
    if (state.mTutorial) {
        mTutorialInput = true;
    }
    mGlobalState = &state;
    mCursor = &mGlobalState->mCursor;
    mCursor->setPositionTable(mCursorPositions, 0);
    mState.init();
    mSubState.init();
    mMarkerSection.resetMarkers();
    localWindowSetTable(localWindowIdTbl);
    loadDatas();
    mInfoWindow.init(MENU_ID_DUEL_PANEL_1, MX_ITEM_RELIVE_HALL_INFO_WINDOW);
    mTutorialInfo.initTutorialTalk();
    setStage(relivehallGetLastViewStage());
}

void CMenuReliveHall::loadDatas()
{
    u32 group = floorGetCurrentGroupID();

    mStageAssets.mScriptResources[STAGE_MODEL_BACKGROUND] = scriptModelOpen(FSYS_RESOURCE_ID_RELIVE_HALL_BG_MODEL);
    mStageAssets.mModels[STAGE_MODEL_BACKGROUND] = (GSmodel *)GSresGetResource(group, mStageAssets.mScriptResources[STAGE_MODEL_BACKGROUND]);
    GSmodelStopTexAnimation(mStageAssets.mModels[STAGE_MODEL_BACKGROUND]);
    mStageAssets.mScriptResources[STAGE_MODEL_FLOOR] = scriptModelOpen(FSYS_RESOURCE_ID_RELIVE_HALL_STAGE_MODEL);
    mStageAssets.mModels[STAGE_MODEL_FLOOR] = (GSmodel *)GSresGetResource(group, mStageAssets.mScriptResources[STAGE_MODEL_FLOOR]);
    GSmodelStopTexAnimation(mStageAssets.mModels[STAGE_MODEL_FLOOR]);

    cameraPlayAnime(group, FSYS_RESOURCE_ID_RELIVE_HALL_CAMERA, 0.0f, true);
    cameraSetType(CAMERA_ANIMATION);

    GSmodelSetVisibility(mStageAssets.mModels[STAGE_MODEL_BACKGROUND], true);
    GSmodelSetVisibility(mStageAssets.mModels[STAGE_MODEL_FLOOR], true);
    localWindowCreateAll();
}

void CMenuReliveHall::unloadDatas()
{
    localWindowDeleteAll();
    GSmodelSetVisibility(mStageAssets.mModels[STAGE_MODEL_BACKGROUND], false);
    GSmodelSetVisibility(mStageAssets.mModels[STAGE_MODEL_FLOOR], false);
    scriptModelClose(mStageAssets.mScriptResources[STAGE_MODEL_BACKGROUND]);
    scriptModelClose(mStageAssets.mScriptResources[STAGE_MODEL_FLOOR]);
}

void CMenuReliveHall::main(CMenuGlobalState &state)
{
    PocketVec<short> entryPosition = state.mCursor.getPositionEntry();
    init(state);
    if (mGlobalState->mMode == CMenuGlobalState::TRANSITION_PC_BOX_POKEMON)
    {
        alphaFadeInKick();
        mSubState.mNext = ANIMATION_MOVE_CURSOR;
        memset(mSubState.mWork, 0, sizeof(mSubState.mWork));
        mCursor->setPosition(entryPosition);
    }
    else
    {
        systemFadeInKick();
    }

    mState.mNext = STATE_INIT;
    memset(mState.mWork, 0, sizeof(mState.mWork));
    loop();
    unloadDatas();
    mCursor->setPositionTableDummy();
    relivehallSetLastViewStage(mSelectedStage);
    CAnt::allRequestCancel();
    CAnt::waitEndOfReading();
}

void CMenuReliveHall::loop()
{
    long *work = mState.mWork;

    while (true)
    {
        mState.update();
        switch (mState.mCurrent)
        {
        case STATE_IDLE:
            break;
        case STATE_INIT:
            setState(STATE_MAIN, work);
            _isHologramTransition = mGlobalState->mMode == CMenuGlobalState::TRANSITION_HOLOGRAM;
            break;
        case STATE_MAIN:
            stateMainProc();
            break;
        case STATE_ACTION_MENU:
        {
            mInfoWindow.setMsgCtrlValue(MSGCTRL_VALUE_POKEMON, (unsigned long)getCurrentPokemonPointer()->getNicknamePtr());
            mInfoWindow.open(MSG_RELIVE_HALL_ACTION_PROMPT, false);
            long menuResult = actionMenuMain();
            mInfoWindow.close();
            bool darkReady = CReliveHall::getPointer()->isReliveReadyDarkLugiaExist();
            SReliveHallMessageSet *set = mActionMenu.mSet;
            actionDecide(set->mMessage[menuResult]);
            if (!darkReady && CReliveHall::getPointer()->isReliveReadyDarkLugiaExist())
            {
                infoMessageDisplay(MSG_RELIVE_HALL_LUGIA_READY);
            }
            DarkPokemon *darkPokemon = darkPokemonGetDarkPokemon(DARK_POKEMON_ID_LUGIA);
            if (CReliveHall::getPointer()->isReliveReadyDarkLugiaExist())
            {
                darkPokemon->setDarkPointDirect(0);
            }
            else if (darkPokemon->getStatus() == DARK_POKEMON_STATUS_RELIVED)
            {
                darkPokemon->setDarkPointDirect(0);
            }
            else
            {
                darkPokemon->setDarkPointDirect(darkPokemon->getInitDarkPointDirect());
            }
            break;
        }
        case STATE_STATUS:
            actionStatus();
            setState(STATE_MAIN, work);
            break;
        case STATE_CHANGE_CENTER:
            stateDirChangeProc();
            setState(STATE_MAIN, work);
            break;
        case STATE_OPEN_PC_BOX:
        {
            alphaFadeOutAndWait();
            CMenuGlobalState *globalState = mGlobalState;
            globalState->mMode = globalState->mResult;
            globalState->mResult = CMenuGlobalState::TRANSITION_PC_BOX_POKEMON;
            return;
        }
        case STATE_HOLDING_POKEMON:
            menuPtPlaySe(SOUND_SE_MENU_ERROR);
            infoMessageDisplay(MSG_RELIVE_HALL_CANNOT_EXIT_WHILE_HOLDING);
            setState(STATE_MAIN, work);
            break;
        case STATE_CONFIRM_EXIT:
            if (mGlobalState->mExit != 0)
            {
                setState(STATE_EXIT, work);
            }
            else if (mCursor->isCatchPokemon())
            {
                setState(STATE_HOLDING_POKEMON, work);
            }
            else
            {
                long result = actionYesNo();
                if (result == 0)
                {
                    setState(STATE_MAIN, work);
                }
                else
                {
                    setState(STATE_EXIT, work);
                }
            }
            break;
        case STATE_EXIT:
        {
            CMenuGlobalState::enumTransition result = CMenuGlobalState::TRANSITION_DEFAULT;
            if (mGlobalState->mCallFrom != CMenuGlobalState::CALL_FROM_RELIVE_HALL_TUTORIAL &&
                CReliveHall::getPointer()->isReliveReadyPokemonExist())
            {
                long callFrom = mGlobalState->mCallFrom;
                if (PCBOX::getPointer()->isPokemonFull())
                {
                    infoMessageDisplay3Line(MSG_RELIVE_HALL_POKEMON_READY_PC_FULL);
                    if (callFrom == CMenuGlobalState::CALL_FROM_HOLOGRAM)
                    {
                        result = CMenuGlobalState::TRANSITION_EXIT;
                    }
                }
                else
                {
                    infoMessageDisplay3Line(MSG_RELIVE_HALL_POKEMON_READY);
                }
            }
            CMenuGlobalState *globalState = mGlobalState;
            globalState->mMode = globalState->mResult;
            globalState->mResult = result;
            systemFadeOutSetAndWait(-1.0f);
            return;
        }
        default:
            break;
        }
    }
}

void CMenuReliveHall::stateMainProc()
{
    memset(&mStick, 0, sizeof(CStick));
    long *work = mState.mWork;
    DarkPokemon *dark;
    bool done = false;
    while (!done)
    {
        tagWINDOW_KEY *key = getKeyInfo();
        bool ready = CReliveHall::getPointer()->isReliveReadyDarkLugiaExist();
        bool trigger = (key->mKeyTrg | key->mKeyRepeat) != 0;
        if (trigger || mStick.getTrigger() != 0)
        {
            if (animationProcessButtonInterrupt())
            {
                return;
            }
        }
        if (mStick.getTrigger() != 0)
        {
            cursorMoveDir(mStick.getDirection() * 180.0f / M_PI);
        }
        else if (mStick.getOn() == 0 && trigger)
        {
            bool unhandled = false;
            switch (key->mKeyRepeat)
            {
            case WINDOW_KEY_UP:
                cursorMoveDir(0);
                break;
            case WINDOW_KEY_RIGHT:
                cursorMoveDir(90);
                break;
            case WINDOW_KEY_DOWN:
                cursorMoveDir(180);
                break;
            case WINDOW_KEY_LEFT:
                cursorMoveDir(270);
                break;
            case WINDOW_KEY_UP | WINDOW_KEY_RIGHT:
                cursorMoveDir(45);
                break;
            case WINDOW_KEY_DOWN | WINDOW_KEY_RIGHT:
                cursorMoveDir(135);
                break;
            case WINDOW_KEY_DOWN | WINDOW_KEY_LEFT:
                cursorMoveDir(225);
                break;
            case WINDOW_KEY_UP | WINDOW_KEY_LEFT:
                cursorMoveDir(315);
                break;
            case WINDOW_KEY_TRIGGER_L:
                moveStage(-1);
                break;
            case WINDOW_KEY_TRIGGER_R:
                moveStage(1);
                break;
            default:
                unhandled = true;
                break;
            }
            if (unhandled)
            {
                switch (key->mKeyTrg)
                {
                case WINDOW_KEY_ACCEPT:
                    if (mCursor->isCatchPokemon() == 0)
                    {
                        menuPtPlaySe(SOUND_SE_RELIVE_HALL_CONFIRM);
                    }
                    aButtomAction();
                    done = true;
                    break;
                case WINDOW_KEY_CANCEL:
                    if (mCursor->isCatchPokemon() == 0)
                    {
                        menuPtPlaySe(SOUND_SE_RELIVE_HALL_CANCEL);
                    }
                    setState(STATE_CONFIRM_EXIT, work);
                    done = true;
                    break;
                case WINDOW_KEY_X:
                case WINDOW_KEY_Y:
                    mCursor->setHighlight(!mCursor->getHighlight());
                    break;
                case WINDOW_KEY_Z:
                    menuPtPlaySe(SOUND_SE_RELIVE_HALL_CONFIRM);
                    setState(STATE_OPEN_PC_BOX, work);
                    break;
                }
            }
        }
        updateAll();
        if (!ready)
        {
            if (CReliveHall::getPointer()->isReliveReadyDarkLugiaExist())
            {
                infoMessageDisplay(MSG_RELIVE_HALL_LUGIA_READY);
            }
        }
        dark = darkPokemonGetDarkPokemon(DARK_POKEMON_ID_LUGIA);
        if (CReliveHall::getPointer()->isReliveReadyDarkLugiaExist())
        {
            dark->setDarkPointDirect(0);
        }
        else if (dark->getStatus() == DARK_POKEMON_STATUS_RELIVED)
        {
            dark->setDarkPointDirect(0);
        }
        else
        {
            dark->setDarkPointDirect(dark->getInitDarkPointDirect());
        }
        if (mState.mNext != -1)
        {
            return;
        }
    }
}

void CMenuReliveHall::aButtomAction()
{
    memset(&mActionMenu, 0, sizeof(mActionMenu));
    mActionMenu.mWork[0] = -1;
    mActionMenu.mWork[1] = -1;
    switch (mCursor->getPositionIndex()) {
    case FIRST_DANCER_SLOT:
    case 1:
    case 2:
    case 3:
    case 4:
    case LAST_DANCER_SLOT: {
        bool withCatch = false;
        if (mCursor->isCatchPokemon()) {
            if (!mCursor->getPokemonPointer()->isDarkPokemon()) {
                withCatch = true;
            }
        }
        if (withCatch != 0) {
            if (mCursor->getPositionIndex() < mStage->getDancerQuantity()) {
                if (mCursor->getHighlight()) {
                    actionChange();
                } else {
                    mActionMenu.mSet = &actionMenuCatchVisitor;
                }
            } else {
                if (mCursor->getHighlight()) {
                    actionPut();
                } else {
                    mActionMenu.mSet = &actionMenuCatchPokemon;
                }
            }
        } else {
            if (mCursor->getPositionIndex() >= mStage->getDancerQuantity()) {
                break;
            }
            if (mCursor->getHighlight()) {
                actionPickup();
            } else {
                mActionMenu.mSet = &actionMenuPickupPokemon;
            }
        }
        break;
    }
    case VISITOR_SLOT: {
        int pair = mStage->getDancerQuantity() >= 2;
        bool withCatch = false;
        if (mCursor->isCatchPokemon()) {
            if (mCursor->getPokemonPointer()->isDarkPokemon()) {
                withCatch = true;
            }
        }
        if (withCatch != 0) {
            if (mViews[VISITOR_SLOT].mAnt.mResource != 0) {
                if (mCursor->getHighlight()) {
                    actionChange();
                } else {
                    mActionMenu.mSet = pair != 0 ? &actionMenuCatchVisitorOnPokemon : &actionMenuCatchVisitor;
                }
            } else {
                if (mCursor->getHighlight()) {
                    actionPut();
                } else {
                    mActionMenu.mSet = pair != 0 ? &actionMenuCatchPokemonWithPair : &actionMenuCatchPokemon;
                }
            }
        } else {
            if (mViews[VISITOR_SLOT].mAnt.mResource == 0) {
                break;
            }
            if (mCursor->getHighlight()) {
                actionPickup();
            } else {
                mActionMenu.mSet = pair != 0 ? &actionMenuPickupPokemonWithPair : &actionMenuPickupPokemon;
            }
        }
        break;
    }
    case PC_BOX_SLOT:
        setState(STATE_OPEN_PC_BOX);
        break;
    case EXIT_SLOT:
        setState(STATE_CONFIRM_EXIT);
        break;
    }
    if (mActionMenu.mSet != NULL) {
        setState(STATE_ACTION_MENU);
    }
}

void CMenuReliveHall::setStatusDisplayVisitor(Pokemon *pokemon)
{
    mStatusDisplayVisitorValid = true;
    if (pokemon == NULL)
    {
        pokemonInit(&mStatusDisplayVisitor);
    }
    else
    {
        memcpy(&mStatusDisplayVisitor, pokemon, sizeof(Pokemon));
    }
}

void CMenuReliveHall::resetStatusDisplayVisitor()
{
    pokemonInit(&mStatusDisplayVisitor);
    mStatusDisplayVisitorValid = false;
}

Pokemon *CMenuReliveHall::getStatusDisplayVisitorGetPointer()
{
    if (mCursor->getPositionIndex() == VISITOR_SLOT && mStatusDisplayVisitorValid)
    {
        if (pokemonCheckValid(&mStatusDisplayVisitor))
        {
            return &mStatusDisplayVisitor;
        }
        return NULL;
    }
    return getVisitorWithCatch();
}

Pokemon *CMenuReliveHall::getCurrentPokemonPointer()
{
    Pokemon *result = NULL;
    if (mCursor->isCatchPokemon())
    {
        result = mCursor->getPokemonPointer();
    }
    else
    {
        long position = mCursor->getPositionIndex();
        bool isDancerPosition = position >= FIRST_DANCER_SLOT && position <= LAST_DANCER_SLOT;
        if (isDancerPosition)
        {
            result = mStage->getDancerPointer(position);
        }
        else if (position == VISITOR_SLOT)
        {
            result = mStage->getVisitorPointer();
        }
    }
    return result;
}

void CMenuReliveHall::moveStage(int stage)
{
    menuPtPlaySe(SOUND_SE_RELIVE_HALL_STAGE_CHANGE);
    long nextStage = mSelectedStage + stage;
    if (nextStage < 0)
    {
        nextStage = CReliveHall::STAGE_MAX - 1;
    }
    else if (nextStage >= CReliveHall::STAGE_MAX)
    {
        nextStage = 0;
    }
    setStage(nextStage);
}

void CMenuReliveHall::setStage(int stage)
{
    long prevStage = mSelectedStage;
    mSelectedStage = stage;
    mStage = CReliveHall::getPointer()->getStage(mSelectedStage);
    GSmodelSetTexAnimIndex(mStageAssets.mModels[STAGE_MODEL_FLOOR], mSelectedStage);
    GSmodelSetTexAnimType(mStageAssets.mModels[STAGE_MODEL_FLOOR], 0);
    GSmodelStartTexAnimation(mStageAssets.mModels[STAGE_MODEL_FLOOR]);
    cursorPositionDecideAtStageChange(prevStage);
    resetViewAll();
    mSubState.mNext = ANIMATION_CHANGE_STAGE;
    memset(mSubState.mWork, 0, sizeof(mSubState.mWork));
}

void CMenuReliveHall::resetViewAll()
{
    memset(mViews, 0, sizeof(mViews));
    Pokemon *visitor = mStage->getVisitorPointer();
    memset(&mViews[VISITOR_SLOT].mAnt, 0, sizeof(CAnt));
    if (visitor != NULL)
    {
        mViews[VISITOR_SLOT].mAnt.initByPokemonAndSetColorAnimationInReliveHallVisitor(visitor);
        mViews[VISITOR_SLOT].mAnt.setAnimation(0);
    }
    long quantity = mStage->getDancerQuantity();
    long i;
    for (i = 0; i < quantity; i++)
    {
        SPokemonView &view = mViews[i];
        Pokemon *dancer = mStage->getDancerPointer(i);
        float direction = dancerDirectionTbl[quantity][i];
        view.mTargetDirection = direction;
        view.mStartDirection = direction;
        view.mDirection = direction;
        float drawAngle = dancerDrawAngleTbl[quantity][i];
        view.mTargetDrawAngle = drawAngle;
        view.mStartDrawAngle = drawAngle;
        view.mDrawAngle = drawAngle;
        view.mEmptyDancer = false;
        view.mAnt.initByPokemon(dancer);
        view.mAnt.setAnimation(1);
    }
    long emptyQuantity = getQuantityMarkerDancerEmpty();
    if (emptyQuantity != 0)
    {
        for (long j = 0; j < emptyQuantity; i++, j++)
        {
            SPokemonView &view = mViews[i];
            float direction = _markerDancerEmptyDirTbl[quantity][j];
            view.mEmptyDancer = true;
            view.mDirection = direction;
            view.mStartDirection = view.mDirection;
            view.mTargetDirection = view.mDirection;
        }
    }
    setCircleSw();
    makeCursorPositionTbl(mCursorPositions);
}

void CMenuReliveHall::dancerMoveAnimationKick(float *directions, float *drawAngles, bool withCursorSlot, float cursorDirection)
{
    long quantity = mStage->getDancerQuantity();
    for (long i = 0; i < quantity; i++)
    {
        SPokemonView &view = mViews[i];
        view.mStartDirection = view.mDirection;
        float direction = directions[i];
        view.mTargetDirection = direction;
        view.mDirection = direction;
        view.mStartDrawAngle = view.mDrawAngle;
        float drawAngle = drawAngles[i];
        view.mTargetDrawAngle = drawAngle;
        view.mDrawAngle = drawAngle;
    }
    if (withCursorSlot)
    {
        SPokemonView &view = mViews[mCursor->getPositionIndex()];
        view.mStartDirection = view.mDirection;
        view.mTargetDirection = cursorDirection;
        view.mDirection = cursorDirection;
        float drawAngle = view.mDrawAngle;
        view.mTargetDrawAngle = drawAngle;
        view.mDrawAngle = drawAngle;
        view.mStartDrawAngle = drawAngle;
    }
    setCircleSw();
    mSubState.mNext = ANIMATION_MOVE_DANCERS;
    memset(mSubState.mWork, 0, sizeof(mSubState.mWork));
    makeCursorPositionTbl(mCursorPositions);
}

void CMenuReliveHall::dancerMoveAnimationAll(float rate)
{
    long quantity = mStage->getDancerQuantity();
    for (int i = 0; i < quantity; i++)
    {
        dancerMoveAnimationOne(mViews[i], rate);
    }
    bool dancerPosition = mStage->getDancerQuantity() <= mCursor->getPositionIndex() && mCursor->getPositionIndex() <= LAST_DANCER_SLOT;
    if (dancerPosition)
    {
        dancerMoveAnimationOne(mViews[mCursor->getPositionIndex()], rate);
    }
    setCircleSw();
    makeCursorPositionTbl(mCursorPositions);
}

void CMenuReliveHall::dancerMoveAnimationOne(SPokemonView &view, float rate)
{
    float delta = dirSubHalf(view.mStartDirection, view.mTargetDirection);
    float step = rate * delta;
    view.mDirection = view.mTargetDirection + step;
    float drawDelta = dirSubHalf(view.mStartDrawAngle, view.mTargetDrawAngle);
    float absDelta = drawDelta < 0.0f ? -drawDelta : drawDelta;
    if (absDelta > (float)(M_PI / 2.0))
    {
        view.mDrawAngle = view.mTargetDrawAngle;
    }
    else
    {
        float angle = rate * drawDelta;
        view.mDrawAngle = view.mTargetDrawAngle + angle;
    }
}

inline bool CMenuReliveHall::cursorHoldsDancer()
{
    bool holdsNonDarkPokemon = false;
    if (mCursor->isCatchPokemon())
    {
        CMenuPokemonCursor *cursor = mCursor;
        if (!cursor->getPokemonPointer()->isDarkPokemon())
        {
            holdsNonDarkPokemon = true;
        }
    }
    return holdsNonDarkPokemon;
}

void CMenuReliveHall::makeCursorPositionTbl(PocketVec<short> *tbl)
{
    memcpy(tbl, _cursorPositionTblDefault, sizeof(_cursorPositionTblDefault));
    bool catchDark = false;
    if (mCursor->isCatchPokemon() && mCursor->getPokemonPointer()->isDarkPokemon())
    {
        catchDark = true;
    }
    if (!catchDark)
    {
        for (long i = 0; i < getQuantityMarkerDancerOnPlusDancerEmpty(); ++i)
        {
            tbl[i] = mViews[i].getPosition();
        }
    }
    bool holdingNonDarkPokemon = cursorHoldsDancer();
    if (holdingNonDarkPokemon || (!mCursor->isCatchPokemon() && mStage->getVisitorPointer() == NULL))
    {
        tbl[VISITOR_SLOT].x = -1;
        tbl[VISITOR_SLOT].y = -1;
    }
}

inline bool CMenuReliveHall::cursorHoldsDarkPokemon()
{
    bool holdsDarkPokemon = false;
    if (mCursor->isCatchPokemon())
    {
        CMenuPokemonCursor *cursor = mCursor;
        Pokemon *pokemon = cursor->getPokemonPointer();
        if (pokemon->isDarkPokemon())
        {
            holdsDarkPokemon = true;
        }
    }
    return holdsDarkPokemon;
}

inline bool CMenuReliveHall::cursorHoldsNonDarkPokemon()
{
    bool holdsNonDarkPokemon = false;
    if (mCursor->isCatchPokemon())
    {
        Pokemon *pokemon = mCursor->getPokemonPointer();
        if (!pokemon->isDarkPokemon())
        {
            holdsNonDarkPokemon = true;
        }
    }
    return holdsNonDarkPokemon;
}

void CMenuReliveHall::cursorPositionDecideAtStageChange(int position)
{
    if (position == -1 && mGlobalState->mMode == CMenuGlobalState::TRANSITION_PC_BOX_POKEMON)
    {
        position = PC_BOX_SLOT;
    }
    else
    {
        long previousDancerQuantity = -1;
        if (position != -1)
        {
            previousDancerQuantity = CReliveHall::getPointer()->getStage(position)->getDancerQuantity();
        }
        long cursorPosition = mCursor->getPositionIndex();
        position = cursorPosition;
        if (cursorPosition == VISITOR_SLOT)
        {
            if (mStage->getVisitorPointer() == NULL)
            {
                bool holdingDarkPokemon = false;
                if (mCursor->isCatchPokemon())
                {
                    CMenuPokemonCursor *cursor = mCursor;
                    if (cursor->getPokemonPointer()->isDarkPokemon())
                    {
                        holdingDarkPokemon = true;
                    }
                }
                if (!holdingDarkPokemon)
                {
                    position = -1;
                }
            }
        }
        else
        {
            bool dancerPosition = cursorPosition >= FIRST_DANCER_SLOT && cursorPosition <= LAST_DANCER_SLOT;
            if (dancerPosition)
            {
                if (previousDancerQuantity != mStage->getDancerQuantity())
                {
                    position = -1;
                }
            }
        }
        if (position == -1)
        {
            bool holdingNonDarkPokemon = false;
            if (mCursor->isCatchPokemon())
            {
                Pokemon *pokemon = mCursor->getPokemonPointer();
                if (!pokemon->isDarkPokemon())
                {
                    holdingNonDarkPokemon = true;
                }
            }
            if ((!holdingNonDarkPokemon && mStage->getVisitorPointer() != NULL) || cursorHoldsDarkPokemon())
            {
                position = VISITOR_SLOT;
            }
            else
            {
                bool holdingDarkPokemon = false;
                if (mCursor->isCatchPokemon())
                {
                    CMenuPokemonCursor *cursor = mCursor;
                    if (cursor->getPokemonPointer()->isDarkPokemon())
                    {
                        holdingDarkPokemon = true;
                    }
                }
                if ((!holdingDarkPokemon && mStage->getDancerQuantity() != 0) || cursorHoldsNonDarkPokemon())
                {
                    position = FIRST_DANCER_SLOT;
                }
                else
                {
                    position = PC_BOX_SLOT;
                }
            }
        }
    }
    mCursor->setPositionIndex(position);
}

long CMenuReliveHall::getQuantityMarkerDancerOnPlusDancerEmpty()
{
    long quantity = mStage->getDancerQuantity();
    return quantity + getQuantityMarkerDancerEmpty();
}

long CMenuReliveHall::getQuantityMarkerDancerEmpty()
{
    static long tbl[5] = {1, 1, 2, 3, 0};
    if (!mCursor->isCatchPokemon())
    {
        return 0;
    }
    long quantity = mStage->getDancerQuantity();
    return tbl[quantity];
}

void CMenuReliveHall::animationDataReset()
{
    for (unsigned long i = 0; i < CURSOR_SLOT_COUNT; i++)
    {
        SPokemonView *view = &mViews[i];
        view->mHidden = 0;
        view->mAnt.mHideFlag = 0;
        float direction = view->mStartDirection;
        view->mDirection = direction;
        view->mTargetDirection = direction;
        float drawAngle = view->mStartDrawAngle;
        view->mDrawAngle = drawAngle;
        view->mTargetDrawAngle = drawAngle;
    }
    makeCursorPositionTbl(mCursorPositions);
    mMarkerSection.resetMarkers();
}

bool isDirRegionInReverseClockwise(float start, float end, float angle)
{
    if (angle > end)
    {
        return angle <= start || start <= end;
    }
    return angle <= start && start <= end;
}

bool CMenuReliveHall::animationProcessButtonInterrupt()
{
    CState *s = &mSubState;
    if (s->mCurrent != ANIMATION_NONE)
    {
        s->mNext = ANIMATION_NONE;
        memset(s->mWork, 0, sizeof(s->mWork));
        animationStateUpdate();
    }
    return false;
}

void CMenuReliveHall::animationStateUpdate()
{
    mSubState.update();
    switch (mSubState.mCurrent)
    {
    case ANIMATION_NONE:
        if (!mSubState.mTime)
        {
            animationDataReset();
            resetStatusDisplayVisitor();
            mCursor->setAnimationOff();
            setCircleSw();
        }
        break;
    case ANIMATION_CHANGE_STAGE:
    {
        if (!mSubState.mTime)
        {
            animationDataReset();
        }
        float rate = mSubState.mTime / 0.6f;
        rate = 1.0f < rate ? 1.0f : rate;
        u8 alpha = (u8)(255.0f * rate);
        mMarkerSection.mVisitorMarkerAlpha = alpha;
        mMarkerSection.mDancerMarkerAlpha = alpha;
        mMarkerSection.mEmptyMarkerAlpha = alpha;
        mMarkerSection.mStarEffectAlpha = alpha;
        mMarkerSection.mStageMarkerAlpha = alpha;
        for (u32 i = 0; i < 3; i++)
        {
            mCircles[i].setFade(mMarkerSection.mStageMarkerAlpha);
        }
        float baseAngle;
        if (mSelectedStage <= 3)
        {
            baseAngle = RELIVE_HALL_DEG_TO_RAD(320.0f);
        }
        else if (mSelectedStage == 4)
        {
            baseAngle = RELIVE_HALL_DEG_TO_RAD(5.0f);
        }
        else
        {
            baseAngle = RELIVE_HALL_DEG_TO_RAD(50.0f);
        }
        long quantity = getQuantityMarkerDancerOnPlusDancerEmpty();
        float moved = STAGE_MARKER_SWEEP_RANGE * rate;
        if (moved < RELIVE_HALL_DEG_TO_RAD(359.0f))
        {
            float angle = dirRefresh2PI(baseAngle - moved);
            for (long i = 0; i < quantity; i++)
            {
                mViews[i].mHidden =
                    !isDirRegionInReverseClockwise(dirRefresh2PI(mViews[i].mDirection), baseAngle, angle);
            }
            mViews[VISITOR_SLOT].mHidden = true;
        }
        else
        {
            for (long i = 0; i < quantity; i++)
            {
                mViews[i].mHidden = false;
            }
        }
        if (rate >= 1.0f)
        {
            mSubState.mNext = ANIMATION_NONE;
            memset(mSubState.mWork, 0, sizeof(mSubState.mWork));
        }
        break;
    }
    case ANIMATION_MOVE_DANCERS:
    {
        if (!mSubState.mTime)
        {
            mMarkerSection.mEmptyMarkerAlpha = 0;
            mMarkerSection.mTempoBoost.mActive = 1;
        }
        float rate = mSubState.mTime / 0.2f;
        rate = rate < 1.0f ? rate : 1.0f;
        dancerMoveAnimationAll(rate);
        if (rate >= 1.0f)
        {
            mSubState.mNext = ANIMATION_SHOW_EMPTY_MARKERS;
            memset(mSubState.mWork, 0, sizeof(mSubState.mWork));
        }
        mMarkerSection.mTempoBoost.mRate = rate;
        break;
    }
    case ANIMATION_SHOW_EMPTY_MARKERS:
    {
        long alpha = (long)(255.0f * mSubState.mTime / 0.1f);
        if (alpha > 255)
        {
            alpha = 255;
        }
        mMarkerSection.mEmptyMarkerAlpha = (u8)alpha;
        if (mMarkerSection.mEmptyMarkerAlpha < 255)
        {
            break;
        }
        CState *st = &mSubState;
        st->mNext = ANIMATION_NONE;
        memset(st->mWork, 0, sizeof(st->mWork));
        break;
    }
    case ANIMATION_SHOW_DANCER_MARKERS:
    {
        long alpha = (long)(255.0f * mSubState.mTime / 0.1f);
        mMarkerSection.mDancerMarkerAlpha = (u8)(alpha > 255 ? 255 : alpha);
        if (alpha < 255)
        {
            break;
        }
        CState *st = &mSubState;
        st->mNext = ANIMATION_NONE;
        memset(st->mWork, 0, sizeof(st->mWork));
        break;
    }
    case ANIMATION_HIDE_DANCER_MARKERS:
    {
        if (!mSubState.mTime)
        {
            mMarkerSection.mEmptyMarkerAlpha = 255;
            mMarkerSection.mDancerMarkerAlpha = 255;
        }
        long alpha = (long)(255.0f * mSubState.mTime / 0.1f);
        u8 fade = (u8)(255 - (alpha > 255 ? 255 : alpha));
        mMarkerSection.mDancerMarkerAlpha = fade;
        mMarkerSection.mEmptyMarkerAlpha = fade;
        if (alpha < 255)
        {
            break;
        }
        CState *st = &mSubState;
        st->mNext = ANIMATION_NONE;
        memset(st->mWork, 0, sizeof(st->mWork));
        break;
    }
    case ANIMATION_MOVE_CURSOR:
    {
        if (!mSubState.mTime)
        {
            mCursor->setAnimationState(CMenuPokemonCursor::ANIMATION_MOVE);
        }
        float rate = mSubState.mTime / 0.1f;
        mCursor->setAnimationTime(rate < 1.0f ? rate : 1.0f);
        setCircleSw();
        if (rate >= 1.0f)
        {
            mSubState.mNext = ANIMATION_NONE;
            memset(mSubState.mWork, 0, sizeof(mSubState.mWork));
        }
        break;
    }
    case ANIMATION_EXCHANGE_POKEMON:
    {
        if (!mSubState.mTime)
        {
            mCursor->setAnimationState(CMenuPokemonCursor::ANIMATION_EXCHANGE);
            mViews[mCursor->getPositionIndex()].getAnt().mHideFlag = 1;
            mMarkerSection.mTempoBoost.mActive = 1;
        }
        float rate = mSubState.mTime / 0.25f;
        float boost = rate < 1.0f ? rate : 1.0f;
        mCursor->setAnimationTime(rate < 1.0f ? rate : 1.0f);
        if (rate >= 1.0f)
        {
            mSubState.mNext = ANIMATION_NONE;
            memset(mSubState.mWork, 0, sizeof(mSubState.mWork));
        }
        mMarkerSection.mTempoBoost.mRate = boost;
        break;
    }
    }
}

void CMenuReliveHall::cursorMoveDir(int direction)
{
    long result;
    long limit = CURSOR_SEARCH_ANGLE_STEP;
    do
    {
        result = cursorMoveDirSearch(mCursorPositions, direction, limit + 1);
        if (result != -1)
        {
            break;
        }
        limit += CURSOR_SEARCH_ANGLE_STEP;
    } while (limit <= CURSOR_SEARCH_ANGLE_MAX);
    if (result != -1)
    {
        menuPtPlaySe(SOUND_SE_RELIVE_HALL_CURSOR);
        mCursor->setPositionIndex(result);
        mSubState.mNext = ANIMATION_MOVE_CURSOR;
        memset(mSubState.mWork, 0, sizeof(mSubState.mWork));
    }
}

long CMenuReliveHall::cursorMoveDirSearch(PocketVec<short> *positions, int direction, int angleLimit)
{
    static PocketVec<short> pcBoxApproachPositions[2] = {
        {336, 428},
        {379, 428},
    };
    const int searchCount = CURSOR_SLOT_COUNT + sizeof(pcBoxApproachPositions) / sizeof(pcBoxApproachPositions[0]);
    float best = 1000.0f;
    int current = mCursor->getPositionIndex();
    long result = -1;
    PocketVec<short> target = positions[current];
    PocketVec<short> tbl[searchCount];
    memcpy(tbl, positions, sizeof(mCursorPositions));
    memcpy(&tbl[CURSOR_SLOT_COUNT], pcBoxApproachPositions, sizeof(pcBoxApproachPositions));
    for (long i = 0; i < searchCount; i++)
    {
        if (current == PC_BOX_SLOT && i >= CURSOR_SLOT_COUNT)
        {
            break;
        }
        if (i == mCursor->getPositionIndex())
        {
            continue;
        }
        if (tbl[i].x == -1)
        {
            continue;
        }
        long targetDir = xyxy2dirDegree(tbl[i], target);
        long diff = degreeSubHalf(direction, targetDir);
        diff = diff > 0 ? diff : -diff;
        if (diff > angleLimit)
        {
            continue;
        }
        float distance = xyxy2distance(tbl[i], target);
        if (best > distance)
        {
            best = distance;
            result = i;
        }
    }
    if (result >= CURSOR_SLOT_COUNT)
    {
        result = PC_BOX_SLOT;
    }
    return result;
}

Pokemon *CMenuReliveHall::getPokemonFromPositionWithCatch(int position)
{
    if (mCursor->isCatchPokemon() && position == mCursor->getPositionIndex())
    {
        return mCursor->getPokemonPointer();
    }
    if (position < mStage->getDancerQuantity())
    {
        return mStage->getDancerPointer(position);
    }
    if (position == VISITOR_SLOT)
    {
        return mStage->getVisitorPointer();
    }
    return NULL;
}

Pokemon *CMenuReliveHall::getVisitorWithCatch()
{
    return getPokemonFromPositionWithCatch(VISITOR_SLOT);
}

long CMenuReliveHall::dancerPositionQuantityWithCatch()
{
    long quantity = mStage->getDancerQuantity();
    bool withCatch = false;
    if (mCursor->isCatchPokemon())
    {
        if (!mCursor->getPokemonPointer()->isDarkPokemon())
        {
            withCatch = true;
        }
    }
    if (withCatch)
    {
        long positionIndex = mCursor->getPositionIndex();
        bool dancerPosition = mStage->getDancerQuantity() <= positionIndex &&
                              mCursor->getPositionIndex() <= LAST_DANCER_SLOT;
        if (dancerPosition)
        {
            quantity++;
        }
    }
    return quantity;
}

int CMenuReliveHall::pokemonToAisyou(Pokemon *pokemon, Pokemon *partner)
{
    int aisyou = reliveHallPokemonToAisyou(pokemon, partner);
    if (aisyou == RELIVE_HALL_AISYOU_MISSING)
    {
        return 0;
    }
    return aisyou;
}

GSgfxColAu8 CMenuReliveHall::pokemonToAisyouColor(Pokemon *pokemon, Pokemon *partner)
{
    int aisyou = reliveHallPokemonToAisyou(pokemon, partner);
    if (aisyou == RELIVE_HALL_AISYOU_MISSING)
    {
        return GSgfxColAu8_Black;
    }
    return relivehallAisyou2ColorTbl[aisyou];
}

GSgfxColAu8 CMenuReliveHall::positionToAisyouColor(int position, int partnerPosition)
{
    Pokemon *pokemon = getPokemonFromPositionWithCatch(position);
    Pokemon *partner = getPokemonFromPositionWithCatch(partnerPosition);
    return pokemonToAisyouColor(pokemon, partner);
}

GSgfxColAu8 CMenuReliveHall::getCircleColorAisyou(float &angle, float &direction, int &compatibility, int position)
{
    long quantity = dancerPositionQuantityWithCatch();
    SPokemonView *view = getPokemonViewByClockwizePositionWithCatch(position);
    SPokemonView *next = getPokemonViewByClockwizePositionWithCatch((position + 1) % quantity);
    compatibility = pokemonToAisyou(view->getPokemonWithPickupOverride(), next->getPokemonWithPickupOverride());
    GSgfxColAu8 color = relivehallAisyou2ColorTbl[compatibility];
    angle = view->mDirection;
    direction = next->mDirection;
    return color;
}

int CMenuReliveHall::getDirToAisyou(float angle)
{
    long quantity = dancerPositionQuantityWithCatch();
    for (long i = 0; i < quantity; i++)
    {
        SPokemonView *view = getPokemonViewByClockwizePositionWithCatch(i);
        SPokemonView *next = getPokemonViewByClockwizePositionWithCatch((i + 1) % quantity);
        if (isDirRegionIn(angle, view->mDirection, next->mDirection))
        {
            return pokemonToAisyou(view->getPokemonWithPickupOverride(), next->getPokemonWithPickupOverride());
        }
    }
    return -1;
}

int CMenuReliveHall::getTempoPassion(int *giveStageQuantity, bool withCatch, bool useTempo)
{
    int value;
    CReliveHall *hall = CReliveHall::getPointer();
    long stageIndex = mSelectedStage;
    CReliveStage *stage = hall->getStage(stageIndex);
    CReliveStage *work = NULL;
    CReliveStage *backup = NULL;
    if (withCatch)
    {
        backup = (CReliveStage *)GSmemAllocClr(sizeof(CReliveStage));
        work = (CReliveStage *)GSmemAllocClr(sizeof(CReliveStage));
        Pokemon *centerPokemon = stage->getDancerPointer(stage->mCenterDancer);
        u32 centerId = 0;
        if (centerPokemon != NULL)
        {
            centerId = centerPokemon->getPokemonDataId();
        }
        work->init();
        Pokemon *visitor = getStatusDisplayVisitorGetPointer();
        if (visitor != NULL)
        {
            memcpy(&work->mVisitor, visitor, sizeof(Pokemon));
        }
        int centerIndex = 0;
        long quantity = dancerPositionQuantityWithCatch();
        for (int i = 0; i < quantity; i++)
        {
            Pokemon *pokemon = getPokemonViewByClockwizePositionWithCatch(i)->getPokemonWithPickupOverride();
            memcpy(&work->mDancers[i], pokemon, sizeof(Pokemon));
            if (centerId == pokemon->getPokemonDataId())
            {
                centerIndex = i;
            }
        }
        work->mCenterDancer = (s8)centerIndex;
        memcpy(&backup->mDancers[0], &stage->mDancers[0], sizeof(Pokemon));
        memcpy(&backup->mDancers[1], &stage->mDancers[1], sizeof(Pokemon));
        memcpy(&backup->mDancers[2], &stage->mDancers[2], sizeof(Pokemon));
        memcpy(&backup->mDancers[3], &stage->mDancers[3], sizeof(Pokemon));
        memcpy(&backup->mVisitor, &stage->mVisitor, sizeof(Pokemon));
        backup->mCenterDancer = stage->mCenterDancer;
        memcpy(&stage->mDancers[0], &work->mDancers[0], sizeof(Pokemon));
        memcpy(&stage->mDancers[1], &work->mDancers[1], sizeof(Pokemon));
        memcpy(&stage->mDancers[2], &work->mDancers[2], sizeof(Pokemon));
        memcpy(&stage->mDancers[3], &work->mDancers[3], sizeof(Pokemon));
        memcpy(&stage->mVisitor, &work->mVisitor, sizeof(Pokemon));
        stage->mCenterDancer = work->mCenterDancer;
    }
    CReliveStage *current = CReliveHall::getPointer()->getStage(stageIndex);
    value = useTempo ? current->getTempo() : current->getPassion();
    if (giveStageQuantity != NULL)
    {
        *giveStageQuantity = 0;
        if (stage->isBonusGet())
        {
            *giveStageQuantity = CReliveHall::getPointer()->getReliveGiveStageQuantity();
        }
    }
    if (work != NULL)
    {
        memcpy(&stage->mDancers[0], &backup->mDancers[0], sizeof(Pokemon));
        memcpy(&stage->mDancers[1], &backup->mDancers[1], sizeof(Pokemon));
        memcpy(&stage->mDancers[2], &backup->mDancers[2], sizeof(Pokemon));
        memcpy(&stage->mDancers[3], &backup->mDancers[3], sizeof(Pokemon));
        memcpy(&stage->mVisitor, &backup->mVisitor, sizeof(Pokemon));
        stage->mCenterDancer = backup->mCenterDancer;
        if (work != NULL)
        {
            GSmemFree(work);
        }
        if (backup != NULL)
        {
            GSmemFree(backup);
        }
    }
    return value;
}

int CMenuReliveHall::getTempo(bool withCatch)
{
    return getTempoPassion(NULL, withCatch, true);
}

int CMenuReliveHall::getPassion(int *giveStageQuantity)
{
    return getTempoPassion(giveStageQuantity, true, false);
}

long CMenuReliveHall::actionMenuMain()
{
    static long yTbl[7] = {0, 0, 0, 121, 100, 0, 0};
    SReliveHallMessageSet *set = mActionMenu.mSet;
    return actionMenu(set->mMessage, set->mCount, 471, yTbl[set->mCount], 0);
}

void CMenuReliveHall::actionDecide(unsigned long itemID)
{
    switch (itemID)
    {
    case MSG_RELIVE_HALL_CHANGE:
        actionChange();
        break;
    case MSG_RELIVE_HALL_CHANGE_PAIR:
        setState(STATE_CHANGE_CENTER);
        break;
    case MSG_RELIVE_HALL_STATUS:
        setState(STATE_STATUS);
        break;
    case MSG_RELIVE_HALL_CANCEL:
        break;
    case MSG_RELIVE_HALL_PUT_DOWN:
        actionPut();
        break;
    case MSG_RELIVE_HALL_PICK_UP:
        actionPickup();
        break;
    default:
        break;
    }
    if (mState.mNext == -1)
    {
        setState(STATE_MAIN);
    }
}

void CMenuReliveHall::editAfterDp0VisitorCheck()
{
    Pokemon *visitor = mStage->getVisitorPointer();
    if (visitor != NULL && !visitor->getDarkPoint() && mStage->getDancerQuantity() == 0)
    {
        msgctrlSetValue(MSGCTRL_VALUE_POKEMON, (unsigned long)visitor->getNicknamePtr());
        infoMessageDisplay3Line(MSG_RELIVE_HALL_READY_VISITOR_WITHOUT_DANCERS);
    }
}

void CMenuReliveHall::actionChange()
{
    mTempoBase = getTempo(false);
    if (mCursor->getPositionIndex() == VISITOR_SLOT)
    {
        setStatusDisplayVisitor(mCursor->getPokemonPointer());
    }
    Pokemon pokemon = *mCursor->getPokemonPointer();
    bool dancerPosition = false;
    int position = mCursor->getPositionIndex();
    if (position >= FIRST_DANCER_SLOT && position <= LAST_DANCER_SLOT)
    {
        dancerPosition = true;
    }
    if (dancerPosition)
    {
        mStage->exchangeDancer(pokemon, position);
    }
    else
    {
        mStage->exchangeVisitor(pokemon);
    }
    mCursor->setPokemon(&pokemon);
    mSubState.mNext = ANIMATION_EXCHANGE_POKEMON;
    memset(mSubState.mWork, 0, sizeof(mSubState.mWork));
    resetViewAll();
    editAfterDp0VisitorCheck();
}

void CMenuReliveHall::actionPickup()
{
    mTempoBase = getTempo(false);
    menuPtPlaySe(SOUND_SE_RELIVE_HALL_PICK_UP);
    bool pickedDancer = false;
    bool dancerPosition = false;
    int position = mCursor->getPositionIndex();
    float direction = mViews[position].mDirection;
    float start[4];
    float end[4];
    if (position >= FIRST_DANCER_SLOT && position <= LAST_DANCER_SLOT)
    {
        dancerPosition = true;
    }
    if (dancerPosition)
    {
        pickedDancer = true;
        long quantity = mStage->getDancerQuantity();
        Pokemon picked;
        mStage->pickupDancer(picked, mCursor->getPositionIndex());
        mCursor->setPokemon(&picked);
        s8 oldCenter = mStage->mCenterDancer;
        s8 center = oldCenter;
        if ((long)oldCenter > mCursor->getPositionIndex())
        {
            center--;
        }
        if ((long)center >= mStage->getDancerQuantity())
        {
            center = 0;
        }
        mStage->mCenterDancer = center;
        int count = 0;
        for (int i = 0; i < quantity; i++)
        {
            if (i == mCursor->getPositionIndex())
            {
                continue;
            }
            end[count] = mViews[i].mDrawAngle;
            start[count] = mViews[i].mDirection;
            count++;
        }
    }
    else if (position == VISITOR_SLOT)
    {
        memcpy(mMarkerSection.mSavedMarkerPositions, mCursorPositions, sizeof(mCursorPositions));
        Pokemon picked;
        mStage->pickupVisitor(picked);
        mCursor->setPokemon(&picked);
    }
    long index = mCursor->getPositionIndex();
    bool validPosition = index >= FIRST_DANCER_SLOT && index <= LAST_DANCER_SLOT;
    if (validPosition)
    {
        long newPosition;
        if (mStage->getDancerQuantity() == 3 && index == FIRST_DANCER_SLOT)
        {
            newPosition = LAST_DANCER_SLOT;
        }
        else
        {
            newPosition = index - 1;
            if (newPosition < FIRST_DANCER_SLOT)
            {
                newPosition = FIRST_DANCER_SLOT;
            }
            newPosition += mStage->getDancerQuantity();
        }
        mCursor->setPositionIndex(newPosition);
    }
    resetViewAll();
    if (pickedDancer)
    {
        dancerMoveAnimationKick(start, end, true, direction);
    }
    else
    {
        mSubState.mNext = ANIMATION_HIDE_DANCER_MARKERS;
        memset(mSubState.mWork, 0, sizeof(mSubState.mWork));
    }
    editAfterDp0VisitorCheck();
}

void CMenuReliveHall::actionPut()
{
    mTempoBase = getTempo(false);
    menuPtPlaySe(SOUND_SE_RELIVE_HALL_PUT_DOWN);
    long position = mCursor->getPositionIndex();
    int slot = -1;
    bool dancerPosition = position >= FIRST_DANCER_SLOT && position <= LAST_DANCER_SLOT;
    float start[4];
    float end[4];
    if (dancerPosition)
    {
        long quantity = mStage->getDancerQuantity();
        if (quantity == 0)
        {
            slot = 0;
        }
        else if (quantity == 3 && (long)mCursor->getPositionIndex() == LAST_DANCER_SLOT)
        {
            slot = 0;
        }
        else
        {
            slot = mCursor->getPositionIndex() - mStage->getDancerQuantity();
            slot++;
        }
        mStage->insertDancer(*mCursor->getPokemonPointer(), slot);
        s8 center = mStage->mCenterDancer;
        if (quantity != 0 && (long)center >= slot)
        {
            center++;
        }
        mStage->mCenterDancer = center;
        mCursor->setPositionIndex(slot);
        float *startPtr = start;
        float *endPtr = end;
        int k = 0;
        for (int i = 0; i < quantity + 1; i++)
        {
            if (i != slot)
            {
                *startPtr = mViews[k].mDirection;
                *endPtr = mViews[k].mDrawAngle;
                k++;
            }
            else
            {
                *startPtr = mViews[position].mDirection;
                *endPtr = 0.0f;
            }
            startPtr++;
            endPtr++;
        }
    }
    else if (position == VISITOR_SLOT)
    {
        mStage->putVisitor(*mCursor->getPokemonPointer());
    }
    resetViewAll();
    if (slot != -1)
    {
        dancerMoveAnimationKick(start, end, false, -1.0f);
        SPokemonView &view = mViews[mCursor->getPositionIndex()];
        float drawAngle = view.mStartDrawAngle;
        view.mTargetDrawAngle = drawAngle;
        view.mDrawAngle = drawAngle;
    }
    else
    {
        mSubState.mNext = ANIMATION_SHOW_DANCER_MARKERS;
        memset(mSubState.mWork, 0, sizeof(mSubState.mWork));
    }
    editAfterDp0VisitorCheck();
}

Pokemon *CMenuReliveHall::actionStatusCallback(Pokemon *pokemon, MENU_POKEMON_CB_TYPE type)
{
    if (mCursor->isCatchPokemon())
    {
        return pokemon;
    }
    long quantity = mStage->getDancerQuantity();
    long *position = &mSavedCursorPosition;
    if (type == MENU_POKEMON_CB_CURSOR_LEFT)
    {
        if (*position == VISITOR_SLOT)
        {
            if (quantity != 0)
            {
                *position = quantity - 1;
            }
        }
        else if (*position > 0)
        {
            (*position)--;
        }
    }
    else if (type == MENU_POKEMON_CB_CURSOR_RIGHT)
    {
        if (*position < quantity)
        {
            (*position)++;
            if (*position >= quantity)
            {
                if (mStage->getVisitorPointer() != NULL)
                {
                    *position = VISITOR_SLOT;
                }
                else
                {
                    *position = quantity - 1;
                }
            }
        }
    }
    if (*position < quantity)
    {
        pokemon = mStage->getDancerPointer(*position);
    }
    else if (*position == VISITOR_SLOT)
    {
        pokemon = mStage->getVisitorPointer();
    }
    return pokemon;
}

Pokemon *_cbMenuPokemonStatus(Pokemon *pokemon, MENU_POKEMON_CB_TYPE type, long id)
{
    return pMenuReliveHall->actionStatusCallback(pokemon, type);
}

void CMenuReliveHall::actionStatus()
{
    systemFadeOutSetAndWait(-1.0f);
    unloadDatas();
    GSfsysReadWait(FSYS_GROUP_ID_PCBOX_POCKET_MENU);
    Pokemon *pokemon = getCurrentPokemonPointer();
    mSavedCursorPosition = mCursor->getPositionIndex();
    menuPokemonStatusOpenFromPcBox(pokemon, _cbMenuPokemonStatus, 0);
    mCursor->setPositionIndex(mSavedCursorPosition);
    GSfsysFree(FSYS_GROUP_ID_PCBOX_POCKET_MENU);
    GSresFreeGroup(FSYS_GROUP_ID_PCBOX_POCKET_MENU);
    loadDatas();
    systemFadeInKick();
}

void _stateDirChangeProcHook(CMetaMenu *menu, long direction)
{
    static_cast<CMenuReliveHall *>(menu)->stateDirChangeWinDraw(direction);
}

void CMenuReliveHall::stateDirChangeProc()
{
    memset(&mStick, 0, sizeof(CStick));
    mCursor->setDraw(false);
    mMarkerSection.mStarEffectAlpha = 0;
    windowSearchID(MENU_ID_RELIVE_HALL_DIRECTION);
    int center = mStage->mCenterDancer;
    int oldCenter = center;
    memset(&mStick, 0, sizeof(CStick));

    mInfoWindow.setMsgCtrlValue(MSGCTRL_VALUE_POKEMON, (unsigned long)getCurrentPokemonPointer()->getNicknamePtr());
    mInfoWindow.open(MSG_RELIVE_HALL_CHANGE_CENTER_PROMPT, false);
    localWindowEntry(MENU_ID_RELIVE_HALL_DIRECTION, 0, _stateDirChangeProcHook);

    bool finished = false;
    do
    {
        u8 on = mStick.mOn;
        float target = mStick.mDirection;
        tagWINDOW_KEY *key = getKeyInfo();
        long keyTrg = key->mKeyTrg;
        switch (keyTrg)
        {
        case WINDOW_KEY_ACCEPT:
            menuPtPlaySe(SOUND_SE_RELIVE_HALL_CONFIRM);
            finished = true;
            break;
        case WINDOW_KEY_CANCEL:
            mStage->mCenterDancer = oldCenter;
            menuPtPlaySe(SOUND_SE_RELIVE_HALL_CANCEL);
            finished = true;
            break;
        default:
            break;
        }

        if (!finished)
        {
            u16 repeat = key->mKeyRepeat;
            switch (repeat)
            {
            case WINDOW_KEY_UP:
                on = 1;
                target = 0.0f;
                break;
            case WINDOW_KEY_RIGHT:
                on = 1;
                target = (float)(M_PI / 2.0);
                break;
            case WINDOW_KEY_DOWN:
                on = 1;
                target = M_PI;
                break;
            case WINDOW_KEY_LEFT:
                on = 1;
                target = (float)(3.0 * M_PI / 2.0);
                break;
            case WINDOW_KEY_UP | WINDOW_KEY_RIGHT:
                on = 1;
                target = (float)(M_PI / 4.0);
                break;
            case WINDOW_KEY_DOWN | WINDOW_KEY_RIGHT:
                on = 1;
                target = (float)(3.0 * M_PI / 4.0);
                break;
            case WINDOW_KEY_DOWN | WINDOW_KEY_LEFT:
                on = 1;
                target = DANCER_DIR_DOWN_LEFT;
                break;
            case WINDOW_KEY_UP | WINDOW_KEY_LEFT:
                on = 1;
                target = DANCER_DIR_UP_LEFT;
                break;
            default:
                break;
            }

            if (on != 0)
            {
                float bestDistance = M_PI;
                int bestIndex = 0;
                for (int i = 0; i < mStage->getDancerQuantity(); i++)
                {
                    PocketVec<short> position = mViews[i].getPosition();
                    float angle = xyxy2dir(position, circlePosition);
                    float delta = dirSubHalf(angle, target) < 0.0f ?
                                  -dirSubHalf(angle, target) : dirSubHalf(angle, target);
                    if (bestDistance > delta)
                    {
                        bestDistance = delta;
                        bestIndex = i;
                    }
                }
                if (center != bestIndex)
                {
                    menuPtPlaySe(SOUND_SE_RELIVE_HALL_CURSOR);
                }
                mStage->mCenterDancer = bestIndex;
                center = bestIndex;
            }
        }

        updateAll();
    } while (!finished);

    localWindowRemove(MENU_ID_RELIVE_HALL_DIRECTION);
    mInfoWindow.close();
    mCursor->setDraw(true);
    mMarkerSection.mStarEffectAlpha = 255;
}

void CMenuReliveHall::stateDirChangeWinDraw(long direction)
{
    menuPtWindowWorkDraw(direction);
    unsigned long color;
    int center = mStage->mCenterDancer;
    color = rate01ToAlphaFrom50(sin(M_PI * calcAnimationTimeRate0to1(0.5f))) | WHITE_RGB;

    for (int i = 0; i < mStage->getDancerQuantity(); i++)
    {
        PocketVec<short> position = mViews[i].getPosition();
        float rotation = xyxy2dir(position, circlePosition);
        if (i == center)
        {
            menuPtSpriteDrawArrow(TOOL_SPRITE_RELIVE_HALL_CENTER_DANCER_ARROW, color, rotation, 0);
        }
        menuPtSpriteDrawArrow(TOOL_SPRITE_RELIVE_HALL_DANCER_ARROW, GSgfxColAu8To32(positionToAisyouColor(VISITOR_SLOT, i)), rotation, -12);
    }
}

void CMenuReliveHall::drawAll()
{
    animationStateUpdate();
    drawMainBG();
    drawStageCursor();
    GSprimSetup2DRender(GSgfxLayerFindByID(GSGFX_LAYER_MENU));
    GSprimSetLineWidth(1.0f);
    GSprimSetBlendMode(GS_GFX_BLEND_ALPHA);

    SPokemonView *view = NULL;
    int aisyou = -1;
    if (dancerPositionQuantityWithCatch() != 0 && getVisitorWithCatch() != NULL)
    {
        if (mStage->mCenterDancer != -1)
        {
            view = &mViews[mStage->mCenterDancer];
            Pokemon *pokemon = getPokemonFromPositionWithCatch(mStage->mCenterDancer);
            aisyou = pokemonToAisyou(getStatusDisplayVisitorGetPointer(), pokemon);
        }
    }
    if (aisyou != -1)
    {
        drawVisitorStarLight(aisyou, view);
    }

    drawDancerStarLight();
    drawMarkers(true);
    for (unsigned int i = 0; i < 3; i++)
    {
        mCircles[i].draw();
    }
    if (aisyou != -1)
    {
        drawVsitorLine(aisyou, view);
    }
    drawStatusPanel();
    draw9StageInfo();
    drawMarkers(false);
    drawVisitorHitEffect();
    drawDancerHitEffect();
    drawStagePokemon();
    alphaFadeDraw();
    mCursor->draw();
    localWindowDrawAll();
    CAnt::systemUpdate(true);
    menuDrawReliveUpdate();
    mInfoWindow.draw();
    mTutorialInfo.draw();
}

void CMenuReliveHall::drawMainBG()
{
    tagWINDOW_WORK *window = windowSearchID(MENU_ID_RELIVE_HALL_MAIN);
    bool hasVisitor = getVisitorWithCatch();
    int giveStageQuantity;
    int passion = getPassion(&giveStageQuantity);
    int activeCount;
    if (passion <= 0)
    {
        activeCount = 0;
    }
    else if (passion <= 27)
    {
        activeCount = 1;
    }
    else if (passion <= 52)
    {
        activeCount = 2;
    }
    else if (passion <= 90)
    {
        activeCount = 3;
    }
    else if (passion < CReliveStage::PASSION_MAX_WITHOUT_BONUS)
    {
        activeCount = 4;
    }
    else
    {
        activeCount = giveStageQuantity + 4;
    }

    float rate = calcAnimationTimeRate0to1(0.8f);
    float unit = 1.0f / (2 * PASSION_METER_SEGMENTS);
    int segment = (int)(rate / unit);
    float remaining;
    float partial;
    rate = rate - (float)segment * unit;
    partial = rate;
    partial *= 2 * PASSION_METER_SEGMENTS;
    remaining = 1.0f - partial;

    for (int i = 0; i < PASSION_METER_SEGMENTS; i++)
    {
        tagSPRITE_WORK *sprite = menuPtSpriteWorkGetByItemID(window, MX_ITEM_RELIVE_HALL_PASSION_SEGMENT, i);
        sprite->mColor = GSgfxColAu8To32(_passion2ColorTbl[i]);

        if (i < activeCount && hasVisitor)
        {
            u8 alpha;
            if (segment < PASSION_METER_SEGMENTS)
            {
                if (i < segment)
                {
                    alpha = 255;
                }
                else if (i == segment)
                {
                    alpha = rate01ToAlphaFrom50(partial);
                }
                else
                {
                    alpha = 70;
                }
            }
            else
            {
                int offset = segment - PASSION_METER_SEGMENTS;
                if (i < offset)
                {
                    alpha = 70;
                }
                else if (i == offset)
                {
                    alpha = rate01ToAlphaFrom50(remaining);
                }
                else
                {
                    alpha = 255;
                }
            }
            menuPtSpriteWorkSetSw(window, sprite, true);
            sprite->mRgba.mAlpha = alpha;
        }
        else
        {
            menuPtSpriteWorkSetSw(window, sprite, false);
        }
    }

    menuPtSpriteWorkSetSw(window, MX_ITEM_RELIVE_HALL_PASSION_FRAME, 0, hasVisitor);
    menuPtSpriteWorkSetSw(window, MX_ITEM_RELIVE_HALL_PREVIEW_TEMPO_BAR, 0, false);
    menuPtSpriteWorkSetSw(window, MX_ITEM_RELIVE_HALL_TEMPO_BAR, 0, false);
    int dancerQuantity = dancerPositionQuantityWithCatch();
    menuPtSpriteWorkSetSw(window, MX_ITEM_RELIVE_HALL_TEMPO_FRAME, 0, dancerQuantity != 0);
    menuPtSpriteWorkSetSw(window, MX_ITEM_RELIVE_HALL_TEMPO_LABEL, 0, dancerPositionQuantityWithCatch() != 0);
    menuPtSpriteWorkSetSw(window, MX_ITEM_RELIVE_HALL_VISITOR_EXTRA_LABEL, 0, hasVisitor);
    menuPtSpriteWorkSetSw(window, MX_ITEM_RELIVE_HALL_VISITOR_LABEL, 0, hasVisitor);
    menuPtWindowWorkDraw(window);
}

inline bool CMenuReliveHall::catchInDancerSlot()
{
    bool isCatch, inRange;
    inRange = false;
    isCatch = false;
    if (mCursor->isCatchPokemon())
    {
        CMenuPokemonCursor *cursor = mCursor;
        if (!cursor->getPokemonPointer()->isDarkPokemon())
        {
            isCatch = true;
        }
    }
    if (isCatch)
    {
        bool positionValid = mCursor->getPositionIndex() >= FIRST_DANCER_SLOT && mCursor->getPositionIndex() <= LAST_DANCER_SLOT;
        if (positionValid)
        {
            inRange = true;
        }
    }
    return inRange;
}

void CMenuReliveHall::drawStatusPanel()
{
    tagWINDOW_WORK *window = windowSearchID(MENU_ID_RELIVE_HALL_MAIN);
    Pokemon *visitor = getStatusDisplayVisitorGetPointer();
    if (visitor != NULL)
    {
        MENU_ITEM_dd_ *item = menuItemBiosGetPtr(window->mMenuID, MX_ITEM_RELIVE_HALL_VISITOR_METER);
        _menuDrawReliveMeter(visitor, item->mX, item->mY, item->mWidth, item->mHeight, 255, window->mLayerID,
                             mSelectedStage);

        u16 spriteID[2];
        for (int i = 0; i < 2; i++)
        {
            spriteID[i] = zokuseiGetPokemonSpriteID(visitor->getPokemonDataPtr(), i);
        }
        tagSPRITE_WORK *sprite0 = menuPtSpriteWorkGetByItemID(window, MX_ITEM_RELIVE_HALL_VISITOR_TYPE_LEFT, 0);
        tagSPRITE_WORK *sprite1 = menuPtSpriteWorkGetByItemID(window, MX_ITEM_RELIVE_HALL_VISITOR_TYPE_RIGHT, 0);
        if (spriteID[0] == spriteID[1])
        {
            menuPtSpriteDraw(spriteID[0], (sprite0->mX + sprite1->mX) / 2, (sprite0->mY + sprite1->mY) / 2);
        }
        else
        {
            menuPtSpriteDraw(spriteID[0], sprite0->mX, sprite0->mY);
            menuPtSpriteDraw(spriteID[1], sprite1->mX, sprite1->mY);
        }
    }

    if (visitor != NULL)
    {
        switch (pokecoloGetCountryCode())
        {
        case POKECOLO_COUNTRY_CODE_JAPAN:
        {
            tagSPRITE_WORK *sprite = menuPtSpriteWorkGetByItemID(window, MX_ITEM_RELIVE_HALL_VISITOR_NAME, 0);
            msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE,
                            (unsigned long)GSmsgGetStringPtr(pokemonDataBiosGetName(visitor->getPokemonDataPtr())));
            GSmsgPrint2(window->mLayerID, sprite->mX, sprite->mY, -1, MSG_POKEMON_SPECIES_FORMAT);
            break;
        }
        case POKECOLO_COUNTRY_CODE_USA:
        case POKECOLO_COUNTRY_CODE_EUROPE:
        {
            msgctrlSetValue(MSGCTRL_VALUE_MENU_MESSAGE, (unsigned long)visitor->getNicknamePtr());
            tagSPRITE_WORK *sprite = menuPtSpriteWorkGetByItemID(window, MX_ITEM_RELIVE_HALL_VISITOR_NAME, 0);
            GSmsgPrint2(window->mLayerID, sprite->mX, sprite->mY, -1, MSG_POKEMON_NICKNAME_FORMAT);
            break;
        }
        }

        tagSPRITE_WORK *levelSprite = menuPtSpriteWorkGetByItemID(window, MX_ITEM_RELIVE_HALL_VISITOR_LEVEL, 0);
        msgctrlSetValue(MSGCTRL_VALUE_NUMBER, (unsigned long)visitor->getLevel());
        GSmsgPrint2(window->mLayerID, levelSprite->mX, levelSprite->mY, -1, MSG_POKEMON_LEVEL_FORMAT);

        switch (pokecoloGetCountryCode())
        {
        case POKECOLO_COUNTRY_CODE_USA:
        case POKECOLO_COUNTRY_CODE_EUROPE:
        {
            tagSPRITE_WORK *sprite = menuPtSpriteWorkGetByItemID(window, MX_ITEM_RELIVE_HALL_VISITOR_EXTRA_LABEL, 0);
            GSmsgPrint2(window->mLayerID, sprite->mX, sprite->mY, -1, MSG_RELIVE_HALL_VISITOR_EXTRA_LABEL);
            break;
        }
        }
    }

    {
        tagSPRITE_WORK *sprite = menuPtSpriteWorkGetByItemID(window, MX_ITEM_RELIVE_HALL_STAGE_LABEL, 0);
        msgctrlSetValue(MSGCTRL_VALUE_DIGIT, (unsigned long)(mSelectedStage + 1));
        GSmsgPrint2(window->mLayerID, sprite->mX, sprite->mY, -1, MSG_RELIVE_HALL_STAGE_NUMBER_FORMAT);
    }

    {
        unsigned long messageID = MSG_RELIVE_HALL_STAGE_PANEL_LABEL;
        tagSPRITE_WORK *sprite = menuPtSpriteWorkGetByItemID(window, MX_ITEM_RELIVE_HALL_STAGE_PANEL_LABEL, 0);
        int messageWidth = (short)(GSmsgGetMessageSize(messageID) >> 16);
        s16 offset = sprite->mWidth / 2 - messageWidth / 2;
        int x = sprite->mX + offset;
        GSmsgPrint2(window->mLayerID, x, sprite->mY, -1, messageID);
    }

    {
        unsigned long messageID = MSG_RELIVE_HALL_FOOTER_LABEL;
        tagSPRITE_WORK *sprite = menuPtSpriteWorkGetByItemID(window, MX_ITEM_RELIVE_HALL_FOOTER_LABEL, 0);
        int messageWidth = (short)(GSmsgGetMessageSize(messageID) >> 16);
        s16 offset = sprite->mWidth / 2 - messageWidth / 2;
        int x = sprite->mX + offset;
        GSmsgPrint2(window->mLayerID, x, sprite->mY, -1, messageID);
    }

    {
        tagSPRITE_WORK *sprite = menuPtSpriteWorkGetByItemID(window, MX_ITEM_RELIVE_HALL_EXIT_LABEL, 0);
        unsigned long messageID = MSG_RELIVE_HALL_EXIT_LABEL;
        if (_isHologramTransition != 0)
        {
            messageID = MSG_RELIVE_HALL_HOLOGRAM_EXIT_LABEL;
        }
        int messageWidth = (short)(GSmsgGetMessageSize(messageID) >> 16);
        s16 offset = sprite->mWidth / 2 - messageWidth / 2;
        int x = sprite->mX + offset;
        GSmsgPrint2(window->mLayerID, x, sprite->mY, -1, messageID);
    }

    if (mMarkerSection.mTempoBoost.mActive != 0)
    {
        menuPtSpriteWorkSetSw(window, MX_ITEM_RELIVE_HALL_PREVIEW_TEMPO_BAR, 0, false);
        int base = mTempoBase;
        int now = getTempo(false);
        int diff = now - base;
        int tempo = (int)(mMarkerSection.mTempoBoost.mRate * (float)diff + (float)base);
        _relivehallTempoBarSpriteSetting(window, MX_ITEM_RELIVE_HALL_TEMPO_BAR, tempo, 255, true);
    }
    else
    {
        bool inRange = catchInDancerSlot();
        u8 alphaTempo = 0;
        if (inRange)
        {
            alphaTempo = 255;
        }
        _relivehallTempoBarSpriteSetting(window, MX_ITEM_RELIVE_HALL_PREVIEW_TEMPO_BAR, getTempo(true), alphaTempo, true);

        u8 alphaBar = 255;
        if (inRange)
        {
            alphaBar = rate01ToAlphaFrom50(calcAnimationTimeRate0to1to0(0.6f));
        }
        _relivehallTempoBarSpriteSetting(window, MX_ITEM_RELIVE_HALL_TEMPO_BAR, getTempo(false), alphaBar, true);
    }
}

void CMenuReliveHall::drawStageCursor()
{
    relivehallDrawStageInfoCursor(mSelectedStage, getTempo(true), dancerPositionQuantityWithCatch(), getStatusDisplayVisitorGetPointer(), true);
}

void CMenuReliveHall::draw9StageInfo()
{
    relivehallDraw9StageNumber(mSelectedStage);
    relivehallDraw9StageInfo(mSelectedStage);
}

void CMenuReliveHall::drawMarkers(bool draw)
{
    PocketVec<short> *markers;
    if (mMarkerSection.mSavedMarkerPositions[0].x != -1)
    {
        markers = mMarkerSection.mSavedMarkerPositions;
    }
    else
    {
        markers = mCursorPositions;
    }
    for (int i = 0; i <= VISITOR_SLOT; i++)
    {
        if (mViews[i].isHidden())
        {
            continue;
        }

        unsigned short spriteID = TOOL_SPRITE_RELIVE_HALL_POKEMON_MARKER;
        u8 alpha;
        if (i == VISITOR_SLOT)
        {
            alpha = mMarkerSection.mVisitorMarkerAlpha;
        }
        else if (i >= mStage->getDancerQuantity())
        {
            spriteID = TOOL_SPRITE_RELIVE_HALL_EMPTY_MARKER;
            alpha = mMarkerSection.mEmptyMarkerAlpha;
        }
        else
        {
            alpha = mMarkerSection.mDancerMarkerAlpha;
        }
        if (alpha == 0)
        {
            continue;
        }

        short x = markers[i].x;
        if (x == -1)
        {
            continue;
        }
        unsigned long color = (unsigned long)alpha | WHITE_RGB;
        if (draw)
        {
            if (spriteID != TOOL_SPRITE_RELIVE_HALL_POKEMON_MARKER)
            {
                continue;
            }
            menuPtSpriteDrawCenterColor(TOOL_SPRITE_RELIVE_HALL_POKEMON_MARKER_OVERLAY, x, markers[i].y, color);
        }
        else
        {
            menuPtSpriteDrawCenterColor(spriteID, x, markers[i].y, color);
        }
    }
}

void _antDraw(SPokemonView &view, PocketVec<short> position)
{
    if (view.isHidden())
    {
        return;
    }
    view.getAnt().drawAndUpdate(position);
}

void _antDraw(SPokemonView &view)
{
    if (view.isHidden())
    {
        return;
    }
    view.getAnt().drawAndUpdate(view.getPosition());
}

void _antZokuseiDraw(SPokemonView &view)
{
    if (view.isHidden())
    {
        return;
    }

    u16 spriteID[2];
    PocketVec<short> pos = view.getPosition();
    int x = (int)(pos.x + 81.0f * (float)sin(view.getDrawAngle()));
    PocketVec<short> pos2 = view.getPosition();
    float cs = (float)cos(view.getDrawAngle());
    int y = (int)(pos2.y + 81.0f * -cs);

    for (int i = 0; i < 2; i++)
    {
        spriteID[i] = zokuseiGetPokemonSpriteID(view.getPokemon()->getPokemonDataPtr(), i);
    }

    if (spriteID[0] == spriteID[1])
    {
        menuPtSpriteDraw(spriteID[0], x - 36, y - 9);
    }
    else
    {
        menuPtSpriteDraw(spriteID[0], x - 36, y - 20);
        menuPtSpriteDraw(spriteID[1], x - 36, y + 2);
    }
}

void CMenuReliveHall::drawStagePokemon()
{
    long quantity = mStage->getDancerQuantity();
    for (int i = 0; i < quantity; i++)
    {
        SPokemonView &view = mViews[i];
        _antZokuseiDraw(view);
        _antDraw(view);
    }
    _antDraw(mViews[VISITOR_SLOT], circlePosition);
}

void CMenuReliveHall::setCircleSw()
{
    long quantity = dancerPositionQuantityWithCatch();
    if (quantity == 0)
    {
        for (u32 i = 0; i < 3; i++)
        {
            mCircles[i].allSwOff();
        }
        return;
    }

    for (int i = 0; i < quantity; i++)
    {
        float angle;
        float direction;
        int compatibility;
        getCircleColorAisyou(angle, direction, compatibility, i);
        for (u32 j = 0; j < 3; j++)
        {
            if ((int)j == compatibility)
            {
                mCircles[j].setSw(angle, direction, true);
            }
            else
            {
                mCircles[j].setSw(angle, direction, false);
            }
        }
    }
}

SPokemonView *CMenuReliveHall::getPokemonViewByClockwizePositionWithCatch(int position)
{
    if (position == VISITOR_SLOT)
    {
        return &mViews[VISITOR_SLOT];
    }

    bool isCatch = false;
    if (mCursor->isCatchPokemon())
    {
        Pokemon *pokemon = mCursor->getPokemonPointer();
        if (!pokemon->isDarkPokemon())
        {
            isCatch = true;
        }
    }

    if (isCatch)
    {
        int positionIndex = mCursor->getPositionIndex();
        if (positionIndex >= mStage->getDancerQuantity())
        {
            long quantity = mStage->getDancerQuantity();
            int index = mCursor->getPositionIndex();
            if (position < index - quantity + 1)
            {
                return &mViews[position];
            }
            if (position == index - quantity + 1)
            {
                return &mViews[index];
            }
            return &mViews[position - 1];
        }
    }
    return &mViews[position];
}

static inline void drawLine(GSgfxColAu8 startColor, GSgfxColAu8 endColor,
                            const GSvec2 &start, const GSvec2 &end)
{
    GSprimDraw2DLine(&startColor, &endColor, start.x, start.y, end.x, end.y);
}

void CMenuReliveHall::drawVsitorLine(long index, SPokemonView *view)
{
    if (mViews[VISITOR_SLOT].mHidden)
    {
        return;
    }

    GSgfxColAu8 color = relivehallAisyou2ColorTbl[index];
    color.a = color.a * mMarkerSection.mStageMarkerAlpha / 255;
    long lineWidth = circleParamTbl[index].mLineWidth;
    float posX, posY;
    posY = view->getPosition().y;
    PocketVec<short> positionX = view->getPosition();
    posX = positionX.x;
    const float &deltaX = posX - fcirclePosition.x;
    const float &deltaY = posY - fcirclePosition.y;
    float direction = xy2dir(deltaX, deltaY);
    float angle = (float)(M_PI / 2.0) + direction;
    for (float t = 0.0f; t < (float)lineWidth; t += 0.5f)
    {
        float span = t - lineWidth / 2;
        float dx;
        float dy;
        dx = (float)sin(angle);
        dx = span * dx;
        dy = span * -(float)cos(angle);
        GSvec2 p1 = _mkVec(fcirclePosition.x + dx, fcirclePosition.y + dy);
        GSvec2 p2 = _mkVec(posX + dx, posY + dy);
        drawLine(color, color, p1, p2);
    }
}

void CMenuReliveHall::drawVisitorStarLight(long index, SPokemonView *view)
{
    float rate = calcAnimationTimeRate0to1(1.5f);
    float sn;
    float radius = 90.0f * rate;
    PocketVec<short> position = view->getPosition();
    float direction = xyxy2dir(position, circlePosition);

    for (long i = 0; i < 6; i++)
    {
        float scale = radius - (float)(5 * i);
        if (scale < 0.0f)
        {
            continue;
        }
        sn = (float)sin(direction);
        float cs = -(float)cos(direction);
        drawStarLightOne(index, 320.0f + scale * sn, 280.0f + scale * cs, i);
    }
}

void CMenuReliveHall::drawVisitorHitEffect()
{
    if (dancerPositionQuantityWithCatch() == 0 || getVisitorWithCatch() == NULL)
    {
        return;
    }

    if (mStage->mCenterDancer == -1)
    {
        return;
    }

    float rate = calcAnimationTimeRate0to1(1.5f);
    drawStarHitEffect(320.0f, 280.0f, 1.5f * rate);
}

void CMenuReliveHall::infoMessageDisplay(unsigned long messageID)
{
    mInfoWindow.exec(*this, messageID, true);
}

void CMenuReliveHall::infoMessageDisplay3Line(unsigned long messageID)
{
    winMsgOpen(2, messageID, 1, 0);
    winMsgClose(1);
}

float CMenuReliveHall::calcStarDir(int index, int starCount)
{
    float rate = calcAnimationTimeRate0to1(6.0f);
    float ratio = (float)index / (float)starCount;
    return 2.0f * (ratio * M_PI) + rate * FULL_TURN;
}

float CMenuReliveHall::starTimeFromBorn(float &x, float &y, float angle)
{
    long quantity = dancerPositionQuantityWithCatch();
    for (long i = 0; i < quantity; i++)
    {
        SPokemonView *view = getPokemonViewByClockwizePositionWithCatch(i);
        SPokemonView *next = getPokemonViewByClockwizePositionWithCatch((i + 1) % quantity);
        if (isDirRegionIn(angle, view->mDirection, next->mDirection))
        {
            float sn = (float)sin(view->mDirection);
            x = 90.0f * sn + 320.0f;
            float cs = (float)cos(view->mDirection);
            y = 90.0f * -cs + 280.0f;
            float diff = dirSubOne(angle, view->mDirection);
            return 6.0f * (diff / FULL_TURN);
        }
    }
    return 0.0f;
}

void CMenuReliveHall::drawStarHitEffect(float x, float y, float scale)
{
    if (scale < 0.5f)
    {
        float t = scale / 0.5f;
        u8 alpha = (u8)(255.0f * (1.0f - t));
        alpha = alpha * mMarkerSection.mStarEffectAlpha / 255;
        unsigned long color = WHITE_RGB | (alpha & 255);
        menuPtSpriteDrawAndRollScale(TOOL_SPRITE_RELIVE_HALL_STAR_HIT, color, x, y, 0.0f, 0.5f + t);
    }
}

void CMenuReliveHall::drawDancerStarLight()
{
    long quantity = dancerPositionQuantityWithCatch();
    if (quantity == 0)
    {
        return;
    }

    int dancers = mStage->getDancerQuantity();
    if (dancers == 0 && quantity == 1)
    {
        dancers = 1;
    }

    for (int i = 0; i < dancers; i++)
    {
        float angle = calcStarDir(i, dancers);
        float sn;
        float cs;
        for (int j = 0; j < 6; j++)
        {
            float dir = angle - (float)(M_PI / 45.0) * (float)j;
            sn = (float)sin(dir);
            cs = (float)cos(dir);
            drawStarLightOne(getDirToAisyou(dir), 90.0f * sn + 320.0f, 90.0f * -cs + 280.0f, j);
        }
    }
}

void CMenuReliveHall::drawDancerHitEffect()
{
    long quantity = dancerPositionQuantityWithCatch();
    if (quantity == 0)
    {
        return;
    }

    int dancers = mStage->getDancerQuantity();
    if (dancers == 0 && quantity == 1)
    {
        dancers = 1;
    }

    for (int i = 0; i < dancers; i++)
    {
        float x;
        float y;
        float time = starTimeFromBorn(x, y, calcStarDir(i, dancers));
        drawStarHitEffect(x, y, time);
    }
}

void CMenuReliveHall::drawStarLightOne(long index, float x, float y, long trailIndex)
{
    long rate = calcAnimationTimeRate0toX(0.032f * 10.0f, 10);
    float sc = starRollScaleTbl[((unsigned long)(rate + trailIndex)) % 10];
    float sa = starScaleByCompatibility[index];
    GSgfxColAu8 color = relivehallAisyou2ColorTbl[index];
    color.a = starFadeTbl[trailIndex] * mMarkerSection.mStarEffectAlpha / 255;
    menuPtSpriteDrawAndRollScale(TOOL_SPRITE_RELIVE_HALL_STARLIGHT, GSgfxColAu8To32(color), x, y, 0.0f,
        sa * blurScaleTbl[trailIndex] * sc);
}

void menuPtSpriteDrawArrow(unsigned short spriteID, unsigned long rgba, float roll, int y)
{
    MenuSpriteValue *sprite = menuSpriteBiosGetValPtr(menuSpriteBiosGetPtr(spriteID));
    GStexture *texture = (GStexture *)GSresGetResourceAllGroup(sprite->mDrawValue);
    GSgfxColAu8 color = {0, 0, 0, 0};
    color.r = rgba >> 24;
    color.g = rgba >> 16;
    color.b = rgba >> 8;
    color.a = rgba;
    float sx = sprite->mX;
    float sy = sprite->mY;
    float width = sprite->mWidth;
    float height = sprite->mHeight;
    static GSvec2 xy[4];
    static GSvec2 st[4];
    st[0].x = st[1].x = sx / GStextureGetXsize(texture);
    st[2].x = st[3].x = (sx + width) / GStextureGetXsize(texture);
    st[1].y = st[2].y = sy / GStextureGetYsize(texture);
    st[0].y = st[3].y = (sy + height) / GStextureGetYsize(texture);
    xy[0].x = xy[1].x = 0.0f;
    xy[2].x = xy[3].x = width;
    xy[1].y = xy[2].y = 0.0f;
    xy[0].y = xy[3].y = height;
    for (long i = 0; i < 4; ++i) {
        xy[i].y -= height;
        xy[i].y += y;
        xy[i].x -= width / 2.0f;
    }
    float vx, cs, sn, angle, vy;
    angle = -roll;
    for (long i = 0; i < 4; ++i) {
        vx = xy[i].x;
        vy = xy[i].y;
        cs = (float)cos(angle);
        sn = (float)sin(angle);
        xy[i].x = vy * sn + vx * cs;
        sn = (float)sin(angle);
        cs = (float)cos(angle);
        xy[i].y = vy * cs - vx * sn;
    }
    for (long i = 0; i < 4; ++i) {
        xy[i].x += 320.0f;
        xy[i].y += 280.0f;
    }
    GSprimSetQuadVertexOrder(GS_PRIM_VERTEX_ORDER_PERIMETER_QUADS);
    GSprimSetBlendMode(GS_GFX_BLEND_ALPHA);
    GSgfxVF *vf = GSgfxVFBuildTemp(GX_POS_XY, GX_F32, 0, 0, 1, GX_RGBA8, 1, GX_TEX_ST, GX_F32);
    GSgfxSetupRenderAndSelect(vf);
    GSgfxSetTUnitUserColorArg(0, GX_CC_RASC, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
    GSgfxSetTUnitUserColorOp(0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GSgfxSetTUnitUserAlphaArg(0, GSGFX_TUNIT_A_ZERO, GSGFX_TUNIT_A_RASA, GSGFX_TUNIT_A_TEXA, GSGFX_TUNIT_A_ZERO);
    GSgfxSetTUnitUserAlphaOp(0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GSgfxSelectTexture(0, texture);
    GSgfxSetPrimitiveType(GSGFX_QUADS);
    GSgfxBeginSurface(4);
    for (long i = 0; i < 4; ++i) {
        GSgfxVertex2f(xy[i].x, xy[i].y);
        GSgfxColor4u8(color.r, color.g, color.b, color.a);
        GSgfxTexCoord2f(st[i].x, st[i].y);
    }
    GSgfxEndSurface();
}

PocketVec<short> _circleDirToPosition(float angle)
{
    PocketVec<short> position;

    position.x = (short)(90.0f * (float)sin(angle) + 320.0f);
    position.y = (short)(280.0f - 90.0f * (float)cos(angle));
    return position;
}

void SCircle::init(float fadeOuter, int radius, float fadeInner, GSgfxColAu8 color)
{
    memset(this, 0, sizeof(SCircle));
    mFadeOuter = fadeOuter;
    mRadius = radius;
    mFadeInner = fadeInner;
    mBitmap = (unsigned long *)GSmemAllocClr(BITMAP_SIZE);
    mPixelCount = 0;

    float angle = 0.0f;
    int prevX = -1;
    int prevY = -1;
    int prevDegree = -1;
    while (angle < FULL_TURN) {
        int x = (int)(90.0f * (float)sin(angle)) + 320;
        int y = (int)(90.0f * -(float)cos(angle)) + 280;
        int degree = (int)degreeRefresh360((long)(180.0f * angle / M_PI));

        if (degree != prevDegree) {
            mDegreeCount[degree] = mPixelCount;
        }
        if (x != prevX || y != prevY) {
            drawPixelAll(x, y, degree);
            prevX = x;
            prevY = y;
        }
        prevDegree = degree;
        angle += RELIVE_HALL_DEG_TO_RAD(0.5f);
    }

    mDegreeCount[360] = mPixelCount;

    for (int i = 0; i < mPixelCount; i++) {
        int dx = mPixels[i].mX - 320;
        dx = (dx > 0) ? dx : -dx;
        int dy = mPixels[i].mY - 280;
        dy = (dy > 0) ? dy : -(mPixels[i].mY - 280);
        double d = fabs(sqrtf((float)(dx * dx + dy * dy)) - 90.0f);
        if ((float)d <= mFadeInner) {
            mPixels[i].mAlpha = 255;
        } else if ((float)d < mFadeOuter) {
            mPixels[i].mAlpha = (u8)(255.0f * (mFadeOuter - (float)d) / (mFadeOuter - mFadeInner));
        } else {
            mPixels[i].mAlpha = 0;
        }
    }

    for (int i = 0; i < mPixelCount; i++) {
        mPositions[i].x = mPixels[i].mX;
        mPositions[i].y = mPixels[i].mY;
    }

    for (int i = 0; i < mPixelCount; i++) {
        mColors[i] = color;
    }

    memset(mSw, 0, sizeof(mSw));
    if (mBitmap != NULL) {
        GSmemFree(mBitmap);
        mBitmap = NULL;
    }
}

void SCircle::drawPixelOne(int x, int y, int degree)
{
    if (!getBitTable(mBitmap, y * BITMAP_STRIDE + x)) {
        Pixel &pixel = mPixels[mPixelCount++];

        pixel.mX = x;
        pixel.mY = y;
        pixel.mAlpha = 255;
        pixel.mDegree = degree;
        setBitTable(mBitmap, pixel.mY * BITMAP_STRIDE + pixel.mX, true);
    }
}

void SCircle::drawPixelAll(int x, int y, int degree)
{
    for (int i = -mRadius; i <= mRadius; i++) {
        for (int j = -mRadius; j <= mRadius; j++) {
            drawPixelOne(x + i, y + j, degree);
        }
    }
}

void SCircle::setSw(float startAngle, float endAngle, bool on)
{
    int startDegree = (int)degreeRefresh360((long)(180.0f * startAngle / M_PI));
    int endDegree = (int)degreeRefresh360((long)(180.0f * endAngle / M_PI));

    if (endDegree == 0) {
        endDegree = 360;
    }
    if (startDegree > endDegree) {
        setSwPrime(startDegree, 360, on);
        setSwPrime(0, endDegree, on);
    } else {
        setSwPrime(startDegree, endDegree, on);
    }
}

void SCircle::setSwPrime(int startDegree, int endDegree, bool on)
{
    int start = mDegreeCount[startDegree];
    int end = mDegreeCount[endDegree];

    for (int i = start; i < end; i++) {
        mSw[i] = on;
        if (on) {
            mColors[i].a = mPixels[i].mAlpha;
        } else {
            mColors[i].a = 0;
        }
    }
}

void SCircle::setFade(u8 fade)
{
    for (int i = 0; i < mPixelCount; i++) {
        if (mSw[i] != 0) {
            mColors[i].a = (u8)(mPixels[i].mAlpha * fade / 255);
        }
    }
}

void SCircle::allSwOff()
{
    for (int i = 0; i < mPixelCount; i++) {
        mSw[i] = 0;
        mColors[i].a = 0;
    }
}

void SCircle::draw()
{
    GSprimSetBlendMode(GS_GFX_BLEND_ALPHA);
    GSprimDraw2DPixelListC(mPositions, mPixelCount, mColors);
}

void thisNew()
{
    pMenuReliveHall = new (GSmemAllocClr(sizeof(CMenuReliveHall))) CMenuReliveHall;
}

void thisFree()
{
    if (pMenuReliveHall != NULL) {
        GSmemFree(pMenuReliveHall);
        pMenuReliveHall = NULL;
    }
}

void thisExec(CMenuGlobalState &state)
{
    thisNew();
    pMenuReliveHall->main(state);
    thisFree();
}

void _relivehallTempoBarSpriteSetting(tagWINDOW_WORK *window, unsigned long itemID, int tempo, u8 alpha,
                                      bool drawBar)
{
    float rate = relivehallTempoToRate(tempo);
    GSgfxColAu8 color = relivehallAisyou2ColorTbl[relivehallTempoToLevel(tempo)];
    color.a = alpha;
    if (drawBar) {
        tagSPRITE_WORK *sprite = menuPtSpriteWorkGetByItemID(window, itemID, 0);
        menuPtSpriteWorkSetWidthRateColor(window, itemID, 0, 1.0f, color);
        spriteSetScissor(window->mLayerID, sprite->mX, sprite->mY, (long)((float)sprite->mWidth * rate),
                         sprite->mHeight);
        spriteSetEnv(window->mLayerID);
        winSpriteDraw(window, sprite);
        spriteSetOffset(window->mLayerID, 0, 0);
        spriteClearScissor(window->mLayerID);
        spriteSetEnv(window->mLayerID);
    } else {
        menuPtSpriteWorkSetWidthRateColor(window, itemID, 0, rate, color);
    }
}

}

void relivehallDrawStageInfoCursor(long stage, int tempo, int dancers, Pokemon *visitor, bool showCursor)
{
    tagWINDOW_WORK *window = windowSearchID(MENU_ID_RELIVE_HALL_STAGE_CURSOR);
    int x = stage * STAGE_PREVIEW_SPACING;
    window->mScrollX = x;
    window->mScrollX += stageXAdjustTbl[stage];
    _relivehallTempoBarSpriteSetting(window, MX_ITEM_RELIVE_HALL_STAGE_CURSOR_TEMPO_BAR, tempo, 255, false);
    menuPtSpriteWorkSetSw(window, MX_ITEM_RELIVE_HALL_STAGE_CURSOR_TEMPO_FRAME, 0, dancers != 0);
    menuPtSpriteWorkSetSw(window, MX_ITEM_RELIVE_HALL_STAGE_CURSOR_SELECTED, 0, showCursor);
    menuPtSpriteWorkSetSw(window, MX_ITEM_RELIVE_HALL_STAGE_CURSOR_UNSELECTED, 0, !showCursor);
    menuPtWindowWorkDraw(window);
    if (visitor != NULL) {
        x += stageXAdjustTbl[stage];
        MENU_ITEM_dd_ *item = menuItemBiosGetPtr(MENU_ID_RELIVE_HALL_STAGE_CURSOR, MX_ITEM_RELIVE_HALL_STAGE_CURSOR_VISITOR_METER);
        _menuDrawReliveMeter(visitor, item->mX + x, item->mY, item->mWidth, item->mHeight, 255,
                             window->mLayerID, stage);
    }
}

void relivehallDraw9StageNumber(int selectedStage)
{
    for (int i = 0; i < CReliveHall::STAGE_MAX; i++) {
        MENU_ITEM_dd_ *item = menuPtItemGetByMenuIdAndItemId(MENU_ID_RELIVE_HALL_STAGE_INFO, MX_ITEM_RELIVE_HALL_OVERVIEW_STAGE_NUMBER, i);
        u8 alpha;
        if (i == selectedStage) {
            alpha = 255;
        } else {
            alpha = 60;
        }
        menuPtItemDrawAlpha(item, alpha);
    }
}

void relivehallDraw9StageInfo(int selectedStage)
{
    for (int i = 0; i < CReliveHall::STAGE_MAX; i++) {
        if (i == selectedStage) {
            continue;
        }
        int xAdjust = stageXAdjustTbl[i];
        int stageX = i * STAGE_PREVIEW_SPACING;
        stageX += xAdjust;
        CReliveStage *stage = CReliveHall::getPointer()->getStage(i);
        Pokemon *visitor = CReliveHall::getPointer()->getStage(i)->getVisitorPointer();
        MENU_ITEM_dd_ *item;
        if (visitor != NULL) {
            item = menuItemBiosGetPtr(MENU_ID_RELIVE_HALL_STAGE_INFO, MX_ITEM_RELIVE_HALL_OVERVIEW_VISITOR_METER);
            tagWINDOW_WORK *window = windowSearchID(MENU_ID_RELIVE_HALL_STAGE_INFO);
            _menuDrawReliveMeter(visitor, item->mX + stageX, item->mY, item->mWidth, item->mHeight, 255,
                                 window->mLayerID, i);
        }
        if (stage->getDancerQuantity() != 0) {
            menuPtItemDrawOffset(menuItemBiosGetPtr(MENU_ID_RELIVE_HALL_STAGE_INFO, MX_ITEM_RELIVE_HALL_OVERVIEW_TEMPO_FRAME), stageX, 0);
            int tempo = stage->getTempo();
            unsigned long color = GSgfxColAu8To32(relivehallAisyou2ColorTbl[relivehallTempoToLevel(tempo)]);
            item = menuItemBiosGetPtr(MENU_ID_RELIVE_HALL_STAGE_INFO, MX_ITEM_RELIVE_HALL_OVERVIEW_TEMPO_BAR);
            menuPtItemDrawOffsetXWColor(item, stageX, (long)((float)item->mWidth * relivehallTempoToRate(tempo)),
                                        color);
        }
    }
}

float relivehallTempoToRate(int tempo)
{
    return (float)tempo / (float)CReliveStage::TEMPO_MAX;
}

int relivehallTempoToLevel(int tempo)
{
    if (tempo <= 26) {
        return RELIVE_HALL_AISYOU_POOR;
    }
    if (tempo <= 53) {
        return RELIVE_HALL_AISYOU_GOOD;
    }
    return RELIVE_HALL_AISYOU_BEST;
}

long relivehallGetLastViewStage()
{
    return _lastViewStage;
}

void relivehallSetLastViewStage(long stage)
{
    _lastViewStage = stage;
}

void menuReliveHallExecFromPcBox(CMenuGlobalState &state)
{
    thisExec(state);
}

namespace {

void CMenuReliveHall::updateAll()
{
    if (mTutorialInput == 0) {
        mStick.update();
    }
    CMetaMenu::updateAll();
}

bool CMenuReliveHall::isAnimationStateNone()
{
    return mSubState.mCurrent == ANIMATION_NONE;
}

}
