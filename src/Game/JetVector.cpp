#include "Game/JetVector.h"

#include <Preferences.h>
#include <cstring>

namespace JetVectorGame
{
    namespace
    {
        uint32_t highScores[MaxHighScores] = {};
        bool highScoresLoaded = false;
    } // namespace

    uint8_t prevJetPos = 255;
    uint8_t JetPos = JetCenterPos;
    bool jetMissileActive = false;
    uint8_t jetMissileY = MissileStartY;
    uint8_t jetMissileX = JetCenterPos;
    uint32_t lastMissileFrameAt = 0;
    bool jetObstacleActive[MaxJetObstacles] = {};
    uint8_t jetObstacleX[MaxJetObstacles] = {};
    uint8_t jetObstacleY[MaxJetObstacles] = {};
    uint32_t lastObstacleFrameAt[MaxJetObstacles] = {};
    uint32_t nextObstacleSpawnAt = 0;
    uint32_t jetScore = 0;
    uint32_t lastScoreUpdateAt = 0;
    uint8_t jetDifficulty = 1;
    uint8_t configuredDifficulty = 1;
    bool jetGameOver = false;

    void loadHighScores()
    {
        if (highScoresLoaded)
            return;

        Preferences preferences;
        if (!preferences.begin("jetvector", true))
        {
            Serial.println("[JetVector] Could not open high-score storage");
            highScoresLoaded = true;
            return;
        }

        const size_t storedSize = preferences.getBytesLength("scores");
        if (storedSize == sizeof(highScores))
        {
            if (preferences.getBytes("scores", highScores, sizeof(highScores)) !=
                sizeof(highScores))
            {
                Serial.println("[JetVector] Failed to read high scores");
                memset(highScores, 0, sizeof(highScores));
            }
        }
        else if (storedSize != 0)
        {
            Serial.println("[JetVector] Invalid high-score data; using empty list");
        }

        preferences.end();
        highScoresLoaded = true;
    }

    bool recordHighScore(uint32_t score)
    {
        loadHighScores();
        if (score == 0)
            return false;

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
            return false;

        uint32_t previousScores[MaxHighScores];
        memcpy(previousScores, highScores, sizeof(highScores));
        for (uint8_t i = MaxHighScores - 1; i > insertAt; --i)
            highScores[i] = highScores[i - 1];
        highScores[insertAt] = score;

        Preferences preferences;
        if (!preferences.begin("jetvector", false))
        {
            memcpy(highScores, previousScores, sizeof(highScores));
            Serial.println("[JetVector] Could not open high-score storage");
            return false;
        }

        const size_t written = preferences.putBytes("scores", highScores, sizeof(highScores));
        preferences.end();
        if (written != sizeof(highScores))
        {
            memcpy(highScores, previousScores, sizeof(highScores));
            Serial.println("[JetVector] Failed to save high scores");
            return false;
        }

        return true;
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
} // namespace JetVectorGame
