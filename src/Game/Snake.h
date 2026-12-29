#ifndef GAME_SNAKE_H
#define GAME_SNAKE_H

#include "Runtime.h"

namespace SnakeGame
{
    constexpr uint8_t MaxHighScores = 5;

    void initialize();
    void handleShortPress();
    void update();
    uint8_t getHighScoreCount();
    uint32_t getHighScore(uint8_t index);
} // namespace SnakeGame

#endif
