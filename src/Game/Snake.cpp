#include "Game/Snake.h"

#include <Preferences.h>
#include <cstring>

#include "Game/GameSettings.h"

namespace SnakeGame
{
    namespace
    {
        constexpr uint8_t BoardWidth = 32;
        constexpr uint8_t BoardHeight = 15;
        constexpr uint16_t BoardCellCount = BoardWidth * BoardHeight;
        constexpr uint32_t InitialMoveIntervalMs = 180;
        constexpr uint32_t MinimumMoveIntervalMs = 70;
        constexpr uint32_t SpeedUpPerFoodMs = 5;

        enum class Direction : uint8_t
        {
            Right,
            Down,
            Left,
            Up
        };

        uint16_t segments[BoardCellCount] = {};
        uint16_t length = 0;
        uint16_t food = 0;
        uint32_t score = 0;
        uint32_t nextMoveAt = 0;
        uint32_t moveIntervalMs = InitialMoveIntervalMs;
        uint8_t activeDifficulty = 1;
        Direction direction = Direction::Right;
        bool paused = false;
        bool gameOver = false;
        bool needsRedraw = true;
        uint32_t highScores[MaxHighScores] = {};
        bool highScoresLoaded = false;

        uint32_t initialMoveInterval()
        {
            return InitialMoveIntervalMs - (activeDifficulty - 1) * 20;
        }

        uint32_t minimumMoveInterval()
        {
            return MinimumMoveIntervalMs - (activeDifficulty - 1) * 5;
        }

        void loadHighScores()
        {
            if (highScoresLoaded)
                return;

            Preferences preferences;
            if (!preferences.begin("snake", true))
            {
                Serial.println("[Snake] Could not open high-score storage");
                highScoresLoaded = true;
                return;
            }

            const size_t storedSize = preferences.getBytesLength("scores");
            if (storedSize == sizeof(highScores))
            {
                if (preferences.getBytes("scores", highScores, sizeof(highScores)) !=
                    sizeof(highScores))
                {
                    memset(highScores, 0, sizeof(highScores));
                    Serial.println("[Snake] Failed to read high scores");
                }
            }
            else if (storedSize != 0)
            {
                Serial.println("[Snake] Invalid high-score data; using empty list");
            }

            preferences.end();
            highScoresLoaded = true;
        }

        void recordHighScore()
        {
            loadHighScores();
            if (score == 0)
                return;

            uint8_t insertAt = MaxHighScores;
            for (uint8_t i = 0; i < MaxHighScores; ++i)
            {
                if (score > highScores[i])
                {
                    insertAt = i;
                    break;
                }
            }
            if (insertAt == MaxHighScores)
                return;

            uint32_t previousScores[MaxHighScores];
            memcpy(previousScores, highScores, sizeof(highScores));
            for (uint8_t i = MaxHighScores - 1; i > insertAt; --i)
                highScores[i] = highScores[i - 1];
            highScores[insertAt] = score;

            Preferences preferences;
            if (!preferences.begin("snake", false))
            {
                memcpy(highScores, previousScores, sizeof(highScores));
                Serial.println("[Snake] Could not open high-score storage");
                return;
            }

            const size_t written = preferences.putBytes("scores", highScores, sizeof(highScores));
            preferences.end();
            if (written != sizeof(highScores))
            {
                memcpy(highScores, previousScores, sizeof(highScores));
                Serial.println("[Snake] Failed to save high scores");
            }
        }

        bool isOccupied(uint16_t cell, uint16_t occupiedLength)
        {
            for (uint16_t i = 0; i < occupiedLength; ++i)
            {
                if (segments[i] == cell)
                    return true;
            }
            return false;
        }

        bool spawnFood()
        {
            const uint16_t start = static_cast<uint16_t>(random(BoardCellCount));
            for (uint16_t offset = 0; offset < BoardCellCount; ++offset)
            {
                const uint16_t candidate = (start + offset) % BoardCellCount;
                if (!isOccupied(candidate, length))
                {
                    food = candidate;
                    return true;
                }
            }
            return false;
        }

        void finishGame()
        {
            gameOver = true;
            recordHighScore();
            needsRedraw = true;
        }

        void turn(int rotation)
        {
            if (rotation == 0 || gameOver || paused)
                return;

            const uint8_t current = static_cast<uint8_t>(direction);
            const uint8_t next = static_cast<uint8_t>((current + (rotation > 0 ? 1 : 3)) % 4);
            if (length > 1 && (next + 2) % 4 == current)
                return;

            direction = static_cast<Direction>(next);
            needsRedraw = true;
        }

        bool advance()
        {
            const uint16_t head = segments[0];
            int x = head % BoardWidth;
            int y = head / BoardWidth;
            switch (direction)
            {
            case Direction::Right:
                ++x;
                break;
            case Direction::Down:
                ++y;
                break;
            case Direction::Left:
                --x;
                break;
            case Direction::Up:
                --y;
                break;
            }

            if (x < 0 || x >= BoardWidth || y < 0 || y >= BoardHeight)
            {
                finishGame();
                return false;
            }

            const uint16_t nextHead = static_cast<uint16_t>(y * BoardWidth + x);
            const bool willGrow = nextHead == food;
            const uint16_t collisionLength = willGrow ? length : length - 1;
            if (isOccupied(nextHead, collisionLength))
            {
                finishGame();
                return false;
            }

            if (willGrow)
            {
                if (length == BoardCellCount)
                {
                    finishGame();
                    return false;
                }
                ++length;
                ++score;
                buzzer.playOnceTone(NOTE_C6, 100);
                const uint32_t initialInterval = initialMoveInterval();
                const uint32_t minimumInterval = minimumMoveInterval();
                const uint32_t speedReduction = score * SpeedUpPerFoodMs;
                moveIntervalMs = speedReduction >= initialInterval - minimumInterval
                                     ? minimumInterval
                                     : initialInterval - speedReduction;
            }

            for (uint16_t i = length - 1; i > 0; --i)
                segments[i] = segments[i - 1];
            segments[0] = nextHead;

            if (willGrow && !spawnFood())
                finishGame();

            needsRedraw = true;
            return true;
        }
    } // namespace

    void initialize()
    {
        loadHighScores();
        length = 4;
        const uint16_t startX = BoardWidth / 2;
        const uint16_t startY = BoardHeight / 2;
        const uint16_t head = startY * BoardWidth + startX;
        for (uint16_t i = 0; i < length; ++i)
            segments[i] = head - i;

        score = 0;
        direction = Direction::Right;
        paused = false;
        gameOver = false;
        activeDifficulty = GameSettings::difficultyLevel;
        moveIntervalMs = initialMoveInterval();
        randomSeed(micros());
        nextMoveAt = millis() + moveIntervalMs;
        needsRedraw = true;
        if (!spawnFood())
            finishGame();
    }

    void handleShortPress()
    {
        InputManager::consumeShortPress();
        if (gameOver)
        {
            initialize();
            return;
        }

        paused = !paused;
        nextMoveAt = millis() + moveIntervalMs;
        needsRedraw = true;
    }

    void update()
    {
        const int rotation = getEncoderDirection();
        turn(rotation);

        const uint32_t now = millis();
        if (!gameOver && !paused && static_cast<int32_t>(now - nextMoveAt) >= 0)
        {
            nextMoveAt = now + moveIntervalMs;
            advance();
        }

        if (!needsRedraw)
            return;

        oled.DrawSnakeScene(segments, length, food, score, paused, gameOver);
        needsRedraw = false;
    }

    uint8_t getHighScoreCount()
    {
        loadHighScores();
        uint8_t count = 0;
        while (count < MaxHighScores && highScores[count] > 0)
            ++count;
        return count;
    }

    uint32_t getHighScore(uint8_t index)
    {
        loadHighScores();
        return index < MaxHighScores ? highScores[index] : 0;
    }
} // namespace SnakeGame
