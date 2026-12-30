#ifndef GAME_SETTINGS_H
#define GAME_SETTINGS_H

#include <Arduino.h>

namespace GameSettings
{
    constexpr uint8_t MaxDifficultyLevel = 5;

    extern uint8_t difficultyLevel;
} // namespace GameSettings

#endif
