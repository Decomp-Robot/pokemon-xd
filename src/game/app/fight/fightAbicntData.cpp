#include "app/fight/fightAbicnt.h"

FightAbicntData fight_abicnt_data[] = {
    { 10, 40 }, // Stage -6
    { 10, 35 }, // Stage -5
    { 10, 30 }, // Stage -4
    { 10, 25 }, // Stage -3
    { 10, 20 }, // Stage -2
    { 10, 15 }, // Stage -1
    { 10, 10 }, // Stage 0
    { 15, 10 }, // Stage +1
    { 20, 10 }, // Stage +2
    { 25, 10 }, // Stage +3
    { 30, 10 }, // Stage +4
    { 35, 10 }, // Stage +5
    { 40, 10 }  // Stage +6
};

unsigned int fight_abicnt_data_number = sizeof(fight_abicnt_data) / sizeof(fight_abicnt_data[0]);
