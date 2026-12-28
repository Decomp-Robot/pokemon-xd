#include <pokemonBios.h>

// Ability name and description message ids indexed by TOKUSEI_DATA_ID.
PokemonTokuseiData pokemon_tokusei_data[] = {
    // TOKUSEI_DATA_ID_NONE
    {{0, 0, 0, 0}, 0, 0},
    // TOKUSEI_DATA_ID_STENCH
    {{0, 0, 0, 0}, 3101, 3301},
    // TOKUSEI_DATA_ID_DRIZZLE
    {{0, 0, 0, 0}, 3102, 3302},
    // TOKUSEI_DATA_ID_SPEED_BOOST
    {{0, 0, 0, 0}, 3103, 3303},
    // TOKUSEI_DATA_ID_BATTLE_ARMOR
    {{0, 0, 0, 0}, 3104, 3375},
    // TOKUSEI_DATA_ID_STURDY
    {{0, 0, 0, 0}, 3105, 3305},
    // TOKUSEI_DATA_ID_DAMP
    {{0, 0, 0, 0}, 3106, 3306},
    // TOKUSEI_DATA_ID_LIMBER
    {{0, 0, 0, 0}, 3107, 3307},
    // TOKUSEI_DATA_ID_SAND_VEIL
    {{0, 0, 0, 0}, 3108, 3308},
    // TOKUSEI_DATA_ID_STATIC
    {{0, 0, 0, 0}, 3109, 3309},
    // TOKUSEI_DATA_ID_VOLT_ABSORB
    {{0, 0, 0, 0}, 3110, 3310},
    // TOKUSEI_DATA_ID_WATER_ABSORB
    {{0, 0, 0, 0}, 3111, 3311},
    // TOKUSEI_DATA_ID_OBLIVIOUS
    {{0, 0, 0, 0}, 3112, 3312},
    // TOKUSEI_DATA_ID_CLOUD_NINE
    {{0, 0, 0, 0}, 3113, 3377},
    // TOKUSEI_DATA_ID_COMPOUND_EYES
    {{0, 0, 0, 0}, 3114, 3314},
    // TOKUSEI_DATA_ID_INSOMNIA
    {{0, 0, 0, 0}, 3115, 3315},
    // TOKUSEI_DATA_ID_COLOR_CHANGE
    {{0, 0, 0, 0}, 3116, 3316},
    // TOKUSEI_DATA_ID_IMMUNITY
    {{0, 0, 0, 0}, 3117, 3317},
    // TOKUSEI_DATA_ID_FLASH_FIRE
    {{0, 0, 0, 0}, 3118, 3318},
    // TOKUSEI_DATA_ID_SHIELD_DUST
    {{0, 0, 0, 0}, 3119, 3319},
    // TOKUSEI_DATA_ID_OWN_TEMPO
    {{0, 0, 0, 0}, 3120, 3320},
    // TOKUSEI_DATA_ID_SUCTION_CUPS
    {{0, 0, 0, 0}, 3121, 3321},
    // TOKUSEI_DATA_ID_INTIMIDATE
    {{0, 0, 0, 0}, 3122, 3322},
    // TOKUSEI_DATA_ID_SHADOW_TAG
    {{0, 0, 0, 0}, 3123, 3371},
    // TOKUSEI_DATA_ID_ROUGH_SKIN
    {{0, 0, 0, 0}, 3124, 3324},
    // TOKUSEI_DATA_ID_WONDER_GUARD
    {{0, 0, 0, 0}, 3125, 3325},
    // TOKUSEI_DATA_ID_LEVITATE
    {{0, 0, 0, 0}, 3126, 3326},
    // TOKUSEI_DATA_ID_EFFECT_SPORE
    {{0, 0, 0, 0}, 3127, 3327},
    // TOKUSEI_DATA_ID_SYNCHRONIZE
    {{0, 0, 0, 0}, 3128, 3328},
    // TOKUSEI_DATA_ID_CLEAR_BODY
    {{0, 0, 0, 0}, 3129, 3373},
    // TOKUSEI_DATA_ID_NATURAL_CURE
    {{0, 0, 0, 0}, 3130, 3330},
    // TOKUSEI_DATA_ID_LIGHTNING_ROD
    {{0, 0, 0, 0}, 3131, 3331},
    // TOKUSEI_DATA_ID_SERENE_GRACE
    {{0, 0, 0, 0}, 3132, 3332},
    // TOKUSEI_DATA_ID_SWIFT_SWIM
    {{0, 0, 0, 0}, 3133, 3333},
    // TOKUSEI_DATA_ID_CHLOROPHYLL
    {{0, 0, 0, 0}, 3134, 3334},
    // TOKUSEI_DATA_ID_ILLUMINATE
    {{0, 0, 0, 0}, 3135, 3335},
    // TOKUSEI_DATA_ID_TRACE
    {{0, 0, 0, 0}, 3136, 3336},
    // TOKUSEI_DATA_ID_HUGE_POWER
    {{0, 0, 0, 0}, 3137, 3374},
    // TOKUSEI_DATA_ID_POISON_POINT
    {{0, 0, 0, 0}, 3138, 3338},
    // TOKUSEI_DATA_ID_INNER_FOCUS
    {{0, 0, 0, 0}, 3139, 3339},
    // TOKUSEI_DATA_ID_MAGMA_ARMOR
    {{0, 0, 0, 0}, 3140, 3340},
    // TOKUSEI_DATA_ID_WATER_VEIL
    {{0, 0, 0, 0}, 3141, 3341},
    // TOKUSEI_DATA_ID_MAGNET_PULL
    {{0, 0, 0, 0}, 3142, 3342},
    // TOKUSEI_DATA_ID_SOUNDPROOF
    {{0, 0, 0, 0}, 3143, 3343},
    // TOKUSEI_DATA_ID_RAIN_DISH
    {{0, 0, 0, 0}, 3144, 3344},
    // TOKUSEI_DATA_ID_SAND_STREAM
    {{0, 0, 0, 0}, 3145, 3345},
    // TOKUSEI_DATA_ID_PRESSURE
    {{0, 0, 0, 0}, 3146, 3346},
    // TOKUSEI_DATA_ID_THICK_FAT
    {{0, 0, 0, 0}, 3147, 3347},
    // TOKUSEI_DATA_ID_EARLY_BIRD
    {{0, 0, 0, 0}, 3148, 3348},
    // TOKUSEI_DATA_ID_FLAME_BODY
    {{0, 0, 0, 0}, 3149, 3349},
    // TOKUSEI_DATA_ID_RUN_AWAY
    {{0, 0, 0, 0}, 3150, 3350},
    // TOKUSEI_DATA_ID_KEEN_EYE
    {{0, 0, 0, 0}, 3151, 3351},
    // TOKUSEI_DATA_ID_HYPER_CUTTER
    {{0, 0, 0, 0}, 3152, 3352},
    // TOKUSEI_DATA_ID_PICKUP
    {{0, 0, 0, 0}, 3153, 3353},
    // TOKUSEI_DATA_ID_TRUANT
    {{0, 0, 0, 0}, 3154, 3354},
    // TOKUSEI_DATA_ID_HUSTLE
    {{0, 0, 0, 0}, 3155, 3355},
    // TOKUSEI_DATA_ID_CUTE_CHARM
    {{0, 0, 0, 0}, 3156, 3356},
    // TOKUSEI_DATA_ID_PLUS
    {{0, 0, 0, 0}, 3157, 3357},
    // TOKUSEI_DATA_ID_MINUS
    {{0, 0, 0, 0}, 3158, 3358},
    // TOKUSEI_DATA_ID_FORECAST
    {{0, 0, 0, 0}, 3159, 3359},
    // TOKUSEI_DATA_ID_STICKY_HOLD
    {{0, 0, 0, 0}, 3160, 3360},
    // TOKUSEI_DATA_ID_SHED_SKIN
    {{0, 0, 0, 0}, 3161, 3361},
    // TOKUSEI_DATA_ID_GUTS
    {{0, 0, 0, 0}, 3162, 3362},
    // TOKUSEI_DATA_ID_MARVEL_SCALE
    {{0, 0, 0, 0}, 3163, 3363},
    // TOKUSEI_DATA_ID_LIQUID_OOZE
    {{0, 0, 0, 0}, 3164, 3364},
    // TOKUSEI_DATA_ID_OVERGROW
    {{0, 0, 0, 0}, 3165, 3365},
    // TOKUSEI_DATA_ID_BLAZE
    {{0, 0, 0, 0}, 3166, 3366},
    // TOKUSEI_DATA_ID_TORRENT
    {{0, 0, 0, 0}, 3167, 3367},
    // TOKUSEI_DATA_ID_SWARM
    {{0, 0, 0, 0}, 3168, 3368},
    // TOKUSEI_DATA_ID_ROCK_HEAD
    {{0, 0, 0, 0}, 3169, 3369},
    // TOKUSEI_DATA_ID_DROUGHT
    {{0, 0, 0, 0}, 3170, 3370},
    // TOKUSEI_DATA_ID_ARENA_TRAP
    {{0, 0, 0, 0}, 3171, 3371},
    // TOKUSEI_DATA_ID_VITAL_SPIRIT
    {{0, 0, 0, 0}, 3172, 3372},
    // TOKUSEI_DATA_ID_WHITE_SMOKE
    {{0, 0, 0, 0}, 3173, 3373},
    // TOKUSEI_DATA_ID_PURE_POWER
    {{0, 0, 0, 0}, 3174, 3374},
    // TOKUSEI_DATA_ID_SHELL_ARMOR
    {{0, 0, 0, 0}, 3175, 3375},
    // TOKUSEI_DATA_ID_UNUSED
    {{0, 0, 0, 0}, 3176, 0},
    // TOKUSEI_DATA_ID_AIR_LOCK
    {{0, 0, 0, 0}, 3177, 3377}
};

u32 pokemon_tokusei_data_number = sizeof(pokemon_tokusei_data) / sizeof(pokemon_tokusei_data[0]);
