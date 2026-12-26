#include <mewwaza.h>
#include <GSthread.h>
#include <hero.h>
#include <heroMove.h>
#include <hsdRandom.h>
#include <menu.h>
#include <menuIds.h>
#include <menuMewWaza.h>
#include <menuPanel.h>
#include <menuSub.h>
#include <winMsg.h>

#define ABS(value) ((value) < 0 ? -(value) : (value))

static const s32 MEW_SCORE_FRACTION_BITS = 8;
#define MEW_SCORE_RATE(rate) (static_cast<s32>((rate) * (1 << MEW_SCORE_FRACTION_BITS)))

static const s32 MEW_POOL_POWER_LIMIT = 12;
static const s32 MEW_POOL_POWER_STEP = 4;
static const s32 MEW_POOL_RETRY_LIMIT = 2;
static const s32 MEW_POOL_DEFAULT_OFFSET = MEW_POOL_POWER_LIMIT * MEW_POOL_POWER_STEP;
static const s32 MEW_SEARCH_COUNT_MATCHES = 0;

static const u32 MEW_WEATHER_TEMPLATE_COUNT = 3;
static const u32 MEW_WEATHER_TEMPLATE_CHANCE = 30;
static const s32 MEW_CHANCE_SCALE = 100;
static const s32 MEW_BAKUCHI_PRIMARY_CHANCE = 60;
static const s32 MEW_ATTACK_DEFENSE_PRIMARY_CHANCE = 70;

static const u8 MEW_QUIZ_MESSAGE_SOUND = 1;
static const s32 MEW_ANSWER_X = 52;
static const s32 MEW_ANSWER_Y = 209;
static const s16 MEW_CONFIRM_X = 406;
static const s16 MEW_CONFIRM_Y = 192;

enum MEW_SCORE_KIND {
    MEW_SCORE_ATTACK = 'A',
    MEW_SCORE_COMBO = 'S',
    MEW_SCORE_GAMBLE = 'B'
};

enum MEW_WEATHER {
    MEW_WEATHER_NONE,
    MEW_WEATHER_SUNNY,
    MEW_WEATHER_RAIN
};

enum MEW_TEMPLATE_COMBO_INDEX {
    MEW_TEMPLATE_COMBO_RAIN_START = 7,
    MEW_TEMPLATE_COMBO_SUNNY_START = 10
};

struct MEWPOINTS {
    s16 power;
    s16 attack;
    s16 combo;
    s16 gamble;
    MEW_WEATHER weather;
};

MewWazaTemplate _wrktmplt;
MEWPOINTS mewPoints;

s32 _searchwaza(MWAZA* moveTable, s32 filter, u16* excludedMoves, s32 excludedCount,
                s32 matchNumber);

static inline u32 mewRand(u32 range)
{
    u16 random = HSD_Rand();

    return random % range;
}

static inline s32 selectAnswer(const u32* answers)
{
    s32 selectedSlot;
    do {
        selectedSlot = menuSubOpenSelect3(SELECT_WINDOW_NORMAL, answers, MEW_QUIZ_SLOT_COUNT,
                                         MEW_ANSWER_X, MEW_ANSWER_Y, MEW_QUIZ_FIRST_SLOT,
                                         MEW_QUIZ_SLOT_COUNT, true, false);
    } while (selectedSlot < 0);
    return selectedSlot;
}

static inline void openTutorMessage(u32 message)
{
    winMsgOpenFieldWithSE(message, true, false, MEW_QUIZ_MESSAGE_SOUND);
}

static inline void openLeadInMessage(void)
{
    const u32 messages[] = {
        MEW_QUIZ_I_SEE, MEW_QUIZ_HMM, MEW_QUIZ_NEXT_QUESTION, MEW_QUIZ_BY_THE_WAY,
        MEW_QUIZ_OH_I_SEE
    };

    openTutorMessage(messages[mewRand(sizeof(messages) / sizeof(messages[0]))]);
}

static s32 _fillTmplate(u16* moves, MEWPOINTS* points)
{
    s32 choiceReduction;
    s32 i;
    MWAZA* poolStart;
    MWAZA* pool;
    s32 retries;
    s32 choice;
    s32 powerOffset;

    if (points->power > MEW_POOL_POWER_LIMIT) {
        choiceReduction = points->power - MEW_POOL_POWER_LIMIT;
        powerOffset = MEW_POOL_DEFAULT_OFFSET;
    } else {
        powerOffset = points->power * MEW_POOL_POWER_STEP;
        choiceReduction = 0;
    }
    choiceReduction *= MEW_POOL_POWER_STEP;
    poolStart = &mWazaTbl[MEW_POOL_DEFAULT_OFFSET - powerOffset];
    pool = poolStart;
    retries = 0;

    for (i = 0; i < POKEMON_WAZA_COUNT; i++) {
        if (!(moves[i] & MEW_WAZA_WILDCARD)) {
            continue;
        }

        while (true) {
            s32 candidateCount = _searchwaza(pool, moves[i], moves, i, MEW_SEARCH_COUNT_MATCHES);

            if (candidateCount != 0) {
                choice = mewRand(candidateCount / 2 + candidateCount / 8 + 1);
                if (choice >= candidateCount) {
                    choice = 0;
                }
                if (choiceReduction != 0) {
                    if (choiceReduction <= choice) {
                        choice -= choiceReduction;
                        choiceReduction = 0;
                    } else {
                        choiceReduction -= choice;
                        choice = 0;
                    }
                }

                moves[i] = _searchwaza(pool, moves[i], moves, i, choice + 1);
                pool += choice + 1;
                break;
            }
            if (retries < MEW_POOL_RETRY_LIMIT) {
                pool = poolStart;
                retries++;
            } else {
                moves[i] = MEW_WAZA_ANY;
                if (poolStart != mWazaTbl) {
                    poolStart--;
                }
                pool = poolStart;
            }
        }
    }

    return 0;
}

static MewWazaTemplate* _getWazaFromTmpl(s32 kind, MEWPOINTS* points)
{
    MewWazaTemplate* templates = wazaTmplTbl[kind];
    u16 preferredGroup;
    s32 preferenceChance;
    s32 matchingCount;
    s32 choice;
    s32 matchingIndex;
    MewWazaTemplate* entry;

    switch (kind) {
    case MEW_TEMPLATE_COMBO:
        if (points->attack > points->gamble && points->attack >= 0) {
            preferredGroup = MEW_TEMPLATE_GROUP_OFFENSIVE_COMBO;
        } else if (points->attack >= 0) {
            preferredGroup = MEW_TEMPLATE_GROUP_SECONDARY;
        } else {
            preferredGroup = MEW_TEMPLATE_GROUP_PRIMARY;
        }
        preferenceChance = MEW_CHANCE_SCALE;
        if (points->weather == MEW_WEATHER_SUNNY && mewRand(MEW_CHANCE_SCALE) < MEW_WEATHER_TEMPLATE_CHANCE) {
            return templates + MEW_TEMPLATE_COMBO_SUNNY_START + mewRand(MEW_WEATHER_TEMPLATE_COUNT);
        }
        if (points->weather == MEW_WEATHER_RAIN && mewRand(MEW_CHANCE_SCALE) < MEW_WEATHER_TEMPLATE_CHANCE) {
            return templates + MEW_TEMPLATE_COMBO_RAIN_START + mewRand(MEW_WEATHER_TEMPLATE_COUNT);
        }
        break;
    case MEW_TEMPLATE_BAKUCHI:
        preferredGroup = MEW_TEMPLATE_GROUP_PRIMARY;
        preferenceChance = MEW_BAKUCHI_PRIMARY_CHANCE;
        break;
    case MEW_TEMPLATE_KENJITSU:
    case MEW_TEMPLATE_RANDOM:
        preferredGroup = MEW_TEMPLATE_GROUP_PRIMARY;
        preferenceChance = MEW_CHANCE_SCALE;
        break;
    case MEW_TEMPLATE_ATTACK:
        preferredGroup = MEW_TEMPLATE_GROUP_PRIMARY;
        preferenceChance = MEW_ATTACK_DEFENSE_PRIMARY_CHANCE;
        break;
    case MEW_TEMPLATE_DEFENSE:
        preferredGroup = MEW_TEMPLATE_GROUP_PRIMARY;
        preferenceChance = MEW_ATTACK_DEFENSE_PRIMARY_CHANCE;
        break;
    }

    if (preferenceChance == MEW_CHANCE_SCALE || preferenceChance > (s32)mewRand(MEW_CHANCE_SCALE)) {
        matchingCount = 0;
        for (entry = templates; entry->present != 0; entry++) {
            if (entry->selectionGroup == preferredGroup) {
                matchingCount++;
            }
        }
        if (matchingCount == 0) {
            return NULL;
        }
        choice = mewRand(matchingCount);
        matchingIndex = 0;
        for (entry = templates; entry->present != 0; entry++) {
            if (entry->selectionGroup == preferredGroup) {
                if (matchingIndex == choice) {
                    return entry;
                }
                matchingIndex++;
            }
        }
        return NULL;
    } else {
        matchingCount = 0;
        for (entry = templates; entry->present != 0; entry++) {
            if (entry->selectionGroup != preferredGroup) {
                matchingCount++;
            }
        }
        if (matchingCount == 0) {
            return NULL;
        }
        choice = mewRand(matchingCount);
        matchingIndex = 0;
        for (entry = templates; entry->present != 0; entry++) {
            if (entry->selectionGroup != preferredGroup) {
                if (matchingIndex == choice) {
                    return entry;
                }
                matchingIndex++;
            }
        }
        return NULL;
    }
}

static MEW_TEMPLATE_KIND _tmplSelect(MEWPOINTS* points)
{
    enum MEW_SCORE_SLOT {
        MEW_SCORE_SLOT_ATTACK,
        MEW_SCORE_SLOT_COMBO,
        MEW_SCORE_SLOT_GAMBLE,
        MEW_SCORE_SLOT_COUNT
    };

    u8 scoreKind[MEW_SCORE_SLOT_COUNT];
    s32 score[MEW_SCORE_SLOT_COUNT];
    s32 i;
    s32 j;
    s32 savedScore;
    u8 savedKind;

    score[MEW_SCORE_SLOT_ATTACK] = points->attack;
    score[MEW_SCORE_SLOT_COMBO] = points->combo;
    score[MEW_SCORE_SLOT_GAMBLE] = points->gamble;
    scoreKind[MEW_SCORE_SLOT_ATTACK] = MEW_SCORE_ATTACK;
    scoreKind[MEW_SCORE_SLOT_COMBO] = MEW_SCORE_COMBO;
    scoreKind[MEW_SCORE_SLOT_GAMBLE] = MEW_SCORE_GAMBLE;

    for (i = 0; i < MEW_SCORE_SLOT_COUNT - 1; i++) {
        for (j = i + 1; j < MEW_SCORE_SLOT_COUNT; j++) {
            if (score[i] < score[j]) {
                savedScore = score[i];
                score[i] = score[j];
                score[j] = savedScore;
                savedKind = scoreKind[i];
                scoreKind[i] = scoreKind[j];
                scoreKind[j] = savedKind;
            }
        }
    }

    const MEW_SCORE_KIND topKind = static_cast<MEW_SCORE_KIND>(scoreKind[0]);
    if (topKind == MEW_SCORE_COMBO && score[0] != score[1]) {
        return MEW_TEMPLATE_COMBO;
    }
    if (topKind == MEW_SCORE_GAMBLE && score[0] != score[1]) {
        return MEW_TEMPLATE_BAKUCHI;
    }
    if (topKind == MEW_SCORE_ATTACK && score[0] != score[1]) {
        if (static_cast<MEW_SCORE_KIND>(scoreKind[2]) == MEW_SCORE_GAMBLE && score[1] > score[2]
            && score[2] <= 0) {
            return MEW_TEMPLATE_KENJITSU;
        }
        return MEW_TEMPLATE_ATTACK;
    }

    const MEW_SCORE_KIND bottomKind = static_cast<MEW_SCORE_KIND>(scoreKind[2]);
    if (bottomKind == MEW_SCORE_COMBO && score[0] == score[1] && score[0] > score[2]) {
        return MEW_TEMPLATE_ATTACK;
    }
    if (bottomKind == MEW_SCORE_GAMBLE && score[0] == score[1] && score[0] > score[2]) {
        return MEW_TEMPLATE_KENJITSU;
    }
    if (bottomKind == MEW_SCORE_ATTACK && score[0] == score[1] && score[0] > score[2]) {
        return MEW_TEMPLATE_DEFENSE;
    }

    points->power += ABS(points->attack);
    points->power += ABS(points->combo);
    points->power += ABS(points->gamble);
    return MEW_TEMPLATE_RANDOM;
}

static inline s32 scaleScore(s32 score, s32 rate)
{
    return (rate * score) >> MEW_SCORE_FRACTION_BITS;
}

static inline void scaleStyleScore(MEWPOINTS* points, s32 rate)
{
    if (ABS(points->attack) > ABS(points->combo) && ABS(points->attack) > ABS(points->gamble)) {
        points->attack = scaleScore(points->attack, rate);
    } else if (ABS(points->combo) > ABS(points->attack) && ABS(points->combo) > ABS(points->gamble)) {
        points->combo = scaleScore(points->combo, rate);
    } else {
        points->gamble = scaleScore(points->gamble, rate);
    }
}

static void _question_5(MEWPOINTS* points)
{
    s32 questionIndex;
    s32 selectedSlot;
    s32 rateOffset;
    u32 answers[MEW_QUIZ_SLOT_COUNT];

    questionIndex = mewRand(sizeof(mewques5) / sizeof(mewques5[0]));
    openTutorMessage(mewques5[questionIndex]);
    answers[MEW_QUIZ_FIRST_SLOT] =
        mewans5[questionIndex * MEW_QUIZ_SLOT_COUNT + MEW_QUIZ_FIRST_SLOT];
    answers[MEW_QUIZ_SECOND_SLOT] =
        mewans5[questionIndex * MEW_QUIZ_SLOT_COUNT + MEW_QUIZ_SECOND_SLOT];
    selectedSlot = selectAnswer(answers);
    winMsgClose(true);

    switch (questionIndex) {
    case MEW_QUIZ5_ROBOT_INDEX: {
        const s32 minRate = MEW_SCORE_RATE(0.6);
        const s32 rateLimit = MEW_SCORE_RATE(2.5);

        rateOffset = mewRand(rateLimit - minRate);
        if (static_cast<u8>(selectedSlot) == MEW_QUIZ_FIRST_SLOT) {
            points->power = scaleScore(points->power, rateOffset + minRate);
        } else {
            scaleStyleScore(points, rateOffset + minRate);
        }
        if (static_cast<u8>(selectedSlot) == MEW_QUIZ_FIRST_SLOT) {
            points->weather = MEW_WEATHER_SUNNY;
        } else {
            points->weather = MEW_WEATHER_RAIN;
        }
        break;
    }
    case MEW_QUIZ5_COOL_ADMIN_INDEX: {
        const s32 minRate = MEW_SCORE_RATE(0.7);
        const s32 rateLimit = MEW_SCORE_RATE(2.2);

        rateOffset = mewRand(rateLimit - minRate);
        if (static_cast<u8>(selectedSlot) == MEW_QUIZ_FIRST_SLOT) {
            points->power = scaleScore(points->power, rateOffset + minRate);
        } else {
            scaleStyleScore(points, rateOffset + minRate);
        }
        break;
    }
    case MEW_QUIZ5_STRONG_TRAINER_INDEX: {
        const s32 minRate = MEW_SCORE_RATE(0.8);
        const s32 rateLimit = MEW_SCORE_RATE(2.0);

        rateOffset = mewRand(rateLimit - minRate);
        if (static_cast<u8>(selectedSlot) == MEW_QUIZ_FIRST_SLOT) {
            points->power = scaleScore(points->power, rateOffset + minRate);
        } else {
            scaleStyleScore(points, rateOffset + minRate);
        }
        break;
    }
    case MEW_QUIZ5_SMART_ADMIN_INDEX: {
        const s32 minRate = MEW_SCORE_RATE(1.0);
        const s32 rateLimit = MEW_SCORE_RATE(1.8);

        rateOffset = mewRand(rateLimit - minRate);
        if (static_cast<u8>(selectedSlot) == MEW_QUIZ_FIRST_SLOT) {
            points->power = scaleScore(points->power, rateOffset + minRate);
        } else {
            scaleStyleScore(points, rateOffset + minRate);
        }
        break;
    }
    case MEW_QUIZ5_FAVORITE_UNDERLING_INDEX: {
        const s32 minRate = MEW_SCORE_RATE(1.2);
        const s32 rateLimit = MEW_SCORE_RATE(1.4);

        rateOffset = mewRand(rateLimit - minRate);
        if (static_cast<u8>(selectedSlot) == MEW_QUIZ_FIRST_SLOT) {
            points->power = scaleScore(points->power, rateOffset + minRate);
        } else {
            scaleStyleScore(points, rateOffset + minRate);
        }
        break;
    }
    }
}

static void _question_4(MEWPOINTS* points)
{
    const s32 maxPowerMultiplier = 3;
    const s32 minScientistGambleChange = 2;
    const s32 maxScientistGambleChange = 4;
    const s32 scientistGambleRollCount = maxScientistGambleChange - minScientistGambleChange + 1;
    const s32 maxTeamGambleChange = 4;

    s32 questionIndex;
    s32 selectedSlot;
    s16 bonus;
    s16 powerFactor;
    u32 answers[MEW_QUIZ_SLOT_COUNT];

    openLeadInMessage();
    questionIndex = mewRand(sizeof(mewques4) / sizeof(mewques4[0]));
    openTutorMessage(mewques4[questionIndex]);
    answers[MEW_QUIZ_FIRST_SLOT] =
        mewans4[questionIndex * MEW_QUIZ_SLOT_COUNT + MEW_QUIZ_FIRST_SLOT];
    answers[MEW_QUIZ_SECOND_SLOT] =
        mewans4[questionIndex * MEW_QUIZ_SLOT_COUNT + MEW_QUIZ_SECOND_SLOT];
    selectedSlot = selectAnswer(answers);
    winMsgClose(true);

    switch (questionIndex) {
    case MEW_QUIZ4_TOWN_INDEX:
        if (static_cast<u8>(selectedSlot) == MEW_QUIZ_FIRST_SLOT) {
            points->gamble -= 3;
            points->power *= 2;
        } else {
            points->gamble += 3;
            powerFactor = mewRand(maxPowerMultiplier);
            points->power *= powerFactor + 1;
        }
        break;
    case MEW_QUIZ4_SCIENTIST_INDEX:
        if (static_cast<u8>(selectedSlot) == MEW_QUIZ_FIRST_SLOT) {
            bonus = mewRand(scientistGambleRollCount);
            points->gamble -= bonus + minScientistGambleChange;
            points->power *= 2;
        } else {
            bonus = mewRand(scientistGambleRollCount);
            points->gamble += bonus + minScientistGambleChange;
            powerFactor = mewRand(maxPowerMultiplier);
            points->power *= powerFactor + 1;
        }
        break;
    case MEW_QUIZ4_TEAM_INDEX:
        if (static_cast<u8>(selectedSlot) == MEW_QUIZ_FIRST_SLOT) {
            points->gamble -= mewRand(maxTeamGambleChange) + 1;
            points->power *= 2;
        } else {
            points->gamble += mewRand(maxTeamGambleChange) + 1;
            powerFactor = mewRand(maxPowerMultiplier);
            points->power *= powerFactor + 1;
        }
        break;
    }
}

static void _question_3(MEWPOINTS* points)
{
    const s32 maxRandomStyleBonus = 3;

    u32 firstAnswerIndex;
    u32 secondAnswerIndex;
    s32 selectedSlot;
    s32 answerIndex;
    u32 answers[MEW_QUIZ_SLOT_COUNT];
    s16 bonus;

    openLeadInMessage();
    openTutorMessage(MEW_QUIZ3_QUESTION);
    firstAnswerIndex = mewRand(sizeof(mewans3) / sizeof(mewans3[0]));
    secondAnswerIndex = firstAnswerIndex;
    while (secondAnswerIndex == firstAnswerIndex) {
        secondAnswerIndex = mewRand(sizeof(mewans3) / sizeof(mewans3[0]));
    }
    answers[MEW_QUIZ_FIRST_SLOT] = mewans3[firstAnswerIndex];
    answers[MEW_QUIZ_SECOND_SLOT] = mewans3[secondAnswerIndex];
    selectedSlot = selectAnswer(answers);
    answerIndex = (selectedSlot == MEW_QUIZ_FIRST_SLOT) ? firstAnswerIndex : secondAnswerIndex;
    winMsgClose(true);

    switch (answerIndex) {
    case MEW_QUIZ3_STRIKE_FIRST_INDEX:
        points->attack += 2;
        break;
    case MEW_QUIZ3_ALL_OUT_ATTACK_INDEX:
        bonus = mewRand(maxRandomStyleBonus);
        points->attack += bonus + 1;
        break;
    case MEW_QUIZ3_NEVER_GIVE_UP_INDEX:
        bonus = mewRand(maxRandomStyleBonus);
        points->combo += bonus + 1;
        break;
    case MEW_QUIZ3_LOSS_IS_WIN_INDEX: {
        const s32 lossRollRange = 10;
        const s32 minLossComboBonus = -1;
        const s32 maxLossComboBonus = 3;

        if (mewRand(lossRollRange) < lossRollRange / 2) {
            points->attack -= 2;
        } else {
            bonus = mewRand(maxLossComboBonus - minLossComboBonus + 1);
            points->combo += bonus + minLossComboBonus;
        }
        break;
    }
    }
}

static inline void _question_1(MEWPOINTS* points)
{
    u32 firstAnswerIndex;
    u32 secondAnswerIndex;
    s32 selectedSlot;
    s32 answerIndex;
    u32 answers[MEW_QUIZ_SLOT_COUNT];

    openTutorMessage(MEW_QUIZ1_QUESTION);
    firstAnswerIndex = mewRand(sizeof(mewans1) / sizeof(mewans1[0]));
    secondAnswerIndex = firstAnswerIndex;
    while (secondAnswerIndex == firstAnswerIndex) {
        secondAnswerIndex = mewRand(sizeof(mewans1) / sizeof(mewans1[0]));
    }
    answers[MEW_QUIZ_FIRST_SLOT] = mewans1[firstAnswerIndex];
    answers[MEW_QUIZ_SECOND_SLOT] = mewans1[secondAnswerIndex];
    selectedSlot = selectAnswer(answers);
    answerIndex = (selectedSlot == MEW_QUIZ_FIRST_SLOT) ? firstAnswerIndex : secondAnswerIndex;
    winMsgClose(true);

    switch (answerIndex) {
    case MEW_QUIZ1_COLLECTIBLES_INDEX:
        points->power += 2;
        points->combo = mewRand(3) + 1;
        break;
    case MEW_QUIZ1_FRIENDS_INDEX:
        points->power += 3;
        points->combo = 1;
        break;
    case MEW_QUIZ1_TREASURES_INDEX: {
        const s32 comboVariation = 1;
        points->power += 4;
        points->combo = -(mewRand(2 * comboVariation + 1) - comboVariation);
        break;
    }
    }
}

static inline void _question_2(MEWPOINTS* points)
{
    u32 firstAnswerIndex;
    u32 secondAnswerIndex;
    s32 selectedSlot;
    s32 answerIndex;
    u32 answers[MEW_QUIZ_SLOT_COUNT];

    openLeadInMessage();
    openTutorMessage(MEW_QUIZ2_QUESTION);
    firstAnswerIndex = mewRand(sizeof(mewans2) / sizeof(mewans2[0]));
    secondAnswerIndex = firstAnswerIndex;
    while (secondAnswerIndex == firstAnswerIndex) {
        secondAnswerIndex = mewRand(sizeof(mewans2) / sizeof(mewans2[0]));
    }
    answers[MEW_QUIZ_FIRST_SLOT] = mewans2[firstAnswerIndex];
    answers[MEW_QUIZ_SECOND_SLOT] = mewans2[secondAnswerIndex];
    selectedSlot = selectAnswer(answers);
    answerIndex = (selectedSlot == MEW_QUIZ_FIRST_SLOT) ? firstAnswerIndex : secondAnswerIndex;
    winMsgClose(true);

    switch (answerIndex) {
    case MEW_QUIZ2_STRONG_INDEX:
        points->attack += 2;
        break;
    case MEW_QUIZ2_KIND_INDEX:
        points->attack -= 2;
        break;
    case MEW_QUIZ2_WEIRD_INDEX:
        points->gamble += 3;
        break;
    case MEW_QUIZ2_YOU_DECIDE_INDEX: {
        const s32 attackVariation = 3;
        points->attack = mewRand(2 * attackVariation + 1) - attackVariation;
        break;
    }
    }
}

s32 _mewSequence(MEWPOINTS* points)
{
    MewWazaTemplate* generatedTemplate;
    s32 menuID;
    s32 dialogResult;

    heroMoveInitEvent();
    GSthreadSwitch();
    points->power = 0;
    points->attack = 0;
    points->combo = 0;
    points->gamble = 0;
    points->weather = MEW_WEATHER_NONE;

    _question_1(points);
    _question_2(points);
    _question_3(points);
    _question_4(points);
    _question_5(points);
    if (points->gamble > 0) {
        points->power += mewRand(points->gamble * 2 + 1) - points->gamble;
        if (points->power < 0) {
            points->power = 0;
        }
    }

    generatedTemplate = _getWazaFromTmpl(_tmplSelect(points), points);
    if (generatedTemplate == NULL) {
        return -1;
    }
    _wrktmplt = *generatedTemplate;
    if (_fillTmplate(_wrktmplt.waza, points) != 0) {
        return -1;
    }

    openTutorMessage(MEW_QUIZ_RESULT_INTRO);
    menuID = menuMewWazaGetMenuDataID();
    winMsgClose(true);
    menuID = static_cast<u16>(menuID);
    menuOpen(menuID, false);
    dialogResult = menuSubOpenYesNo(MENU_SUB_YES_NO_FIELD_DIALOG, MEW_CONFIRM_X, MEW_CONFIRM_Y,
                                   MENU_SUB_YES_NO_YES);
    menuClose(menuID);
    menuCloseSync(menuID, true);
    heroMoveTermEvent();
    return dialogResult;
}
