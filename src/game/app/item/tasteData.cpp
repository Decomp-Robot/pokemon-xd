#include <itemBios.h>
#include <messageIds.h>

#define NATURE_BIT(nature) (1u << POKEMON_NATURE_##nature)

#define TASTE_AFFINITY(nature, likeMask, dislikeMask) \
    (((likeMask) & NATURE_BIT(nature)) ? TASTE_LIKE : \
     ((dislikeMask) & NATURE_BIT(nature)) ? TASTE_DISLIKE : TASTE_NEUTRAL)

#define TASTE_PROFILE(likeMask, dislikeMask) \
    { \
        TASTE_AFFINITY(HARDY, likeMask, dislikeMask), \
        TASTE_AFFINITY(LONELY, likeMask, dislikeMask), \
        TASTE_AFFINITY(BRAVE, likeMask, dislikeMask), \
        TASTE_AFFINITY(ADAMANT, likeMask, dislikeMask), \
        TASTE_AFFINITY(NAUGHTY, likeMask, dislikeMask), \
        TASTE_AFFINITY(BOLD, likeMask, dislikeMask), \
        TASTE_AFFINITY(DOCILE, likeMask, dislikeMask), \
        TASTE_AFFINITY(RELAXED, likeMask, dislikeMask), \
        TASTE_AFFINITY(IMPISH, likeMask, dislikeMask), \
        TASTE_AFFINITY(LAX, likeMask, dislikeMask), \
        TASTE_AFFINITY(TIMID, likeMask, dislikeMask), \
        TASTE_AFFINITY(HASTY, likeMask, dislikeMask), \
        TASTE_AFFINITY(SERIOUS, likeMask, dislikeMask), \
        TASTE_AFFINITY(JOLLY, likeMask, dislikeMask), \
        TASTE_AFFINITY(NAIVE, likeMask, dislikeMask), \
        TASTE_AFFINITY(MODEST, likeMask, dislikeMask), \
        TASTE_AFFINITY(MILD, likeMask, dislikeMask), \
        TASTE_AFFINITY(QUIET, likeMask, dislikeMask), \
        TASTE_AFFINITY(BASHFUL, likeMask, dislikeMask), \
        TASTE_AFFINITY(RASH, likeMask, dislikeMask), \
        TASTE_AFFINITY(CALM, likeMask, dislikeMask), \
        TASTE_AFFINITY(GENTLE, likeMask, dislikeMask), \
        TASTE_AFFINITY(SASSY, likeMask, dislikeMask), \
        TASTE_AFFINITY(CAREFUL, likeMask, dislikeMask), \
        TASTE_AFFINITY(QUIRKY, likeMask, dislikeMask), \
    }

#define TASTE_SPICY_DATA \
    { \
        MSG_FIGHT_TASTE_TOO_SPICY, \
        TASTE_PROFILE( \
            NATURE_BIT(LONELY) | NATURE_BIT(BRAVE) | NATURE_BIT(ADAMANT) | NATURE_BIT(NAUGHTY), \
            NATURE_BIT(BOLD) | NATURE_BIT(TIMID) | NATURE_BIT(MODEST) | NATURE_BIT(CALM)), \
    }

#define TASTE_DRY_DATA \
    { \
        MSG_FIGHT_TASTE_TOO_DRY, \
        TASTE_PROFILE( \
            NATURE_BIT(MODEST) | NATURE_BIT(MILD) | NATURE_BIT(QUIET) | NATURE_BIT(RASH), \
            NATURE_BIT(ADAMANT) | NATURE_BIT(IMPISH) | NATURE_BIT(JOLLY) | NATURE_BIT(CAREFUL)), \
    }

#define TASTE_SWEET_DATA \
    { \
        MSG_FIGHT_TASTE_TOO_SWEET, \
        TASTE_PROFILE( \
            NATURE_BIT(TIMID) | NATURE_BIT(HASTY) | NATURE_BIT(JOLLY) | NATURE_BIT(NAIVE), \
            NATURE_BIT(BRAVE) | NATURE_BIT(RELAXED) | NATURE_BIT(QUIET) | NATURE_BIT(SASSY)), \
    }

#define TASTE_BITTER_DATA \
    { \
        MSG_FIGHT_TASTE_TOO_BITTER, \
        TASTE_PROFILE( \
            NATURE_BIT(CALM) | NATURE_BIT(GENTLE) | NATURE_BIT(SASSY) | NATURE_BIT(CAREFUL), \
            NATURE_BIT(NAUGHTY) | NATURE_BIT(LAX) | NATURE_BIT(NAIVE) | NATURE_BIT(RASH)), \
    }

#define TASTE_SOUR_DATA \
    { \
        MSG_FIGHT_TASTE_TOO_SOUR, \
        TASTE_PROFILE( \
            NATURE_BIT(BOLD) | NATURE_BIT(RELAXED) | NATURE_BIT(IMPISH) | NATURE_BIT(LAX), \
            NATURE_BIT(LONELY) | NATURE_BIT(HASTY) | NATURE_BIT(MILD) | NATURE_BIT(GENTLE)), \
    }

TasteData taste_data[TASTE_COUNT] = {
    TASTE_SPICY_DATA,
    TASTE_DRY_DATA,
    TASTE_SWEET_DATA,
    TASTE_BITTER_DATA,
    TASTE_SOUR_DATA,
};

u32 taste_data_number = sizeof(taste_data) / sizeof(taste_data[0]);
