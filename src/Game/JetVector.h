#ifndef JETVECTOR_H
#define JETVECTOR_H

#include "Runtime.h"

namespace JetVectorGame
{

    constexpr uint8_t JetMinPos = 0;
    constexpr uint8_t JetCenterPos = 58;
    constexpr uint8_t JetMaxPos = 115;
    constexpr uint8_t JetMoveStep = 10;
    constexpr uint8_t MissileStartY = 38;
    constexpr uint8_t MissileStep = 2;
    constexpr uint32_t MissileFrameIntervalMs = 25;
    constexpr uint8_t MissileWidth = 2;
    constexpr uint8_t MissileHeight = 4;
    constexpr uint8_t ObstacleRadius = 4;
    constexpr uint32_t ObstacleFrameIntervalMs = 65;
    constexpr uint32_t MinObstacleFrameIntervalMs = 22;
    constexpr uint32_t ScoreUpdateIntervalMs = 1000;
    constexpr uint32_t ObstacleDestroyBonusScore = 5;
    constexpr uint8_t MaxJetObstacles = 4;
    constexpr uint8_t MaxJetDifficulty = 5;
    constexpr uint32_t ObstacleSpawnIntervalMs = 1000;
    constexpr uint32_t MinObstacleSpawnIntervalMs = 350;
    constexpr uint32_t ObstacleSpawnReductionPerLevelMs = 170;
    constexpr uint32_t ObstacleFallReductionPerLevelMs = 11;
    constexpr uint8_t MaxHighScores = 5;

    extern uint8_t prevJetPos;
    extern uint8_t JetPos;
    extern bool jetMissileActive;
    extern uint8_t jetMissileY;
    extern uint8_t jetMissileX;
    extern uint32_t lastMissileFrameAt;
    extern bool jetObstacleActive[MaxJetObstacles];
    extern uint8_t jetObstacleX[MaxJetObstacles];
    extern uint8_t jetObstacleY[MaxJetObstacles];
    extern uint32_t lastObstacleFrameAt[MaxJetObstacles];
    extern uint32_t nextObstacleSpawnAt;
    extern uint32_t jetScore;
    extern uint32_t lastScoreUpdateAt;
    extern uint8_t jetDifficulty;
    extern uint8_t configuredDifficulty;
    extern bool jetGameOver;

    void loadHighScores();
    bool recordHighScore(uint32_t score);
    uint8_t getHighScoreCount();
    uint32_t getHighScore(uint8_t index);

    inline void initialize()
    {
        JetPos = JetCenterPos;
        prevJetPos = 255;
        jetMissileActive = false;
        jetMissileY = MissileStartY;
        jetMissileX = JetCenterPos;
        for (uint8_t i = 0; i < MaxJetObstacles; ++i)
        {
            jetObstacleActive[i] = false;
            jetObstacleX[i] = 0;
            jetObstacleY[i] = ObstacleRadius;
            lastObstacleFrameAt[i] = 0;
        }
        jetScore = 0;
        jetDifficulty = configuredDifficulty;
        jetGameOver = false;

        randomSeed(micros());
        lastScoreUpdateAt = millis();
        nextObstacleSpawnAt = lastScoreUpdateAt + random(300, 700);
    }

    inline void update()
    {
        if (jetGameOver)
        {
            if (!InputManager::buttonEvents.shortPress)
            {
                return;
            }

            initialize();
            getEncoderDirection();
            InputManager::buttonEvents.shortPress = false;
        }

        bool redraw = false;
        const uint32_t now = millis();
        const int direction = getEncoderDirection();
        const uint32_t elapsedSinceScore = now - lastScoreUpdateAt;

        if (elapsedSinceScore >= ScoreUpdateIntervalMs)
        {
            const uint32_t survivalPoints = elapsedSinceScore / ScoreUpdateIntervalMs;
            jetScore += survivalPoints;
            lastScoreUpdateAt += survivalPoints * ScoreUpdateIntervalMs;
            redraw = true;
        }

        if (direction > 0)
        {
            JetPos = JetPos >= JetMaxPos - JetMoveStep ? JetMaxPos : JetPos + JetMoveStep;
            redraw = true;
        }
        else if (direction < 0)
        {
            JetPos = JetPos <= JetMoveStep ? JetMinPos : JetPos - JetMoveStep;
            redraw = true;
        }

        if (InputManager::buttonEvents.shortPress && !jetMissileActive)
        {
            jetMissileActive = true;
            jetMissileY = MissileStartY;
            jetMissileX = JetPos;
            lastMissileFrameAt = now;
            redraw = true;
        }

        if (jetMissileActive && now - lastMissileFrameAt >= MissileFrameIntervalMs)
        {
            lastMissileFrameAt = now;
            if (jetMissileY <= MissileStep)
            {
                jetMissileActive = false;
            }
            else
            {
                jetMissileY -= MissileStep;
            }
            redraw = true;
        }

        if (static_cast<int32_t>(now - nextObstacleSpawnAt) >= 0)
        {
            int freeSlot = -1;
            for (uint8_t i = 0; i < MaxJetObstacles; ++i)
            {
                if (!jetObstacleActive[i])
                {
                    freeSlot = i;
                    break;
                }
            }

            const uint32_t spawnReduction = (jetDifficulty - 1) * ObstacleSpawnReductionPerLevelMs;
            const uint32_t spawnInterval =
                spawnReduction >= ObstacleSpawnIntervalMs - MinObstacleSpawnIntervalMs
                    ? MinObstacleSpawnIntervalMs
                    : ObstacleSpawnIntervalMs - spawnReduction;
            if (freeSlot >= 0)
            {
                const uint8_t slot = static_cast<uint8_t>(freeSlot);
                jetObstacleX[slot] =
                    static_cast<uint8_t>(random(ObstacleRadius, 128 - ObstacleRadius));
                jetObstacleY[slot] = ObstacleRadius;
                jetObstacleActive[slot] = true;
                lastObstacleFrameAt[slot] = now;
                nextObstacleSpawnAt = now + spawnInterval;
                redraw = true;
            }
            else
            {
                nextObstacleSpawnAt = now + MinObstacleSpawnIntervalMs;
            }
        }

        const uint32_t fallReduction = (jetDifficulty - 1) * ObstacleFallReductionPerLevelMs;
        const uint32_t obstacleFrameInterval =
            fallReduction >= ObstacleFrameIntervalMs - MinObstacleFrameIntervalMs
                ? MinObstacleFrameIntervalMs
                : ObstacleFrameIntervalMs - fallReduction;
        for (uint8_t i = 0; i < MaxJetObstacles; ++i)
        {
            if (!jetObstacleActive[i] || now - lastObstacleFrameAt[i] < obstacleFrameInterval)
            {
                continue;
            }

            lastObstacleFrameAt[i] = now;
            if (jetObstacleY[i] >= 64 - ObstacleRadius)
            {
                jetObstacleActive[i] = false;
            }
            else
            {
                ++jetObstacleY[i];
            }
            redraw = true;
        }

        if (jetMissileActive)
        {
            const int missileCenterX = jetMissileX + 6;
            const int missileCenterY = jetMissileY + MissileHeight / 2;
            const int collisionRadiusX = ObstacleRadius + MissileWidth / 2;
            const int collisionRadiusY = ObstacleRadius + MissileHeight / 2;
            for (uint8_t i = 0; i < MaxJetObstacles; ++i)
            {
                if (!jetObstacleActive[i])
                {
                    continue;
                }

                const int deltaX = missileCenterX - jetObstacleX[i];
                const int deltaY = missileCenterY - jetObstacleY[i];
                const bool hit =
                    deltaX * deltaX * collisionRadiusY * collisionRadiusY +
                        deltaY * deltaY * collisionRadiusX * collisionRadiusX <=
                    collisionRadiusX * collisionRadiusX * collisionRadiusY * collisionRadiusY;

                if (hit)
                {
                    jetMissileActive = false;
                    jetObstacleActive[i] = false;
                    jetScore += ObstacleDestroyBonusScore;
                    buzzer.playOnceTone(NOTE_C6, 100);
                    redraw = true;
                    break;
                }
            }
        }

        for (uint8_t i = 0; i < MaxJetObstacles && !jetGameOver; ++i)
        {
            if (!jetObstacleActive[i])
            {
                continue;
            }

            const int nearestJetX = jetObstacleX[i] < JetPos        ? JetPos
                                    : jetObstacleX[i] > JetPos + 11 ? JetPos + 11
                                                                    : jetObstacleX[i];
            const int nearestJetY = jetObstacleY[i] < 40   ? 40
                                    : jetObstacleY[i] > 51 ? 51
                                                           : jetObstacleY[i];
            const int deltaX = jetObstacleX[i] - nearestJetX;
            const int deltaY = jetObstacleY[i] - nearestJetY;

            if (deltaX * deltaX + deltaY * deltaY <= ObstacleRadius * ObstacleRadius)
            {
                jetGameOver = true;
                jetMissileActive = false;
                buzzer.playOnceTone(NOTE_AS5, 250);
                recordHighScore(jetScore);
                redraw = true;
            }
        }

        if (prevJetPos != JetPos)
        {
            redraw = true;
        }

        if (redraw)
        {
            oled.DrawJetVectorScene(JetPos, jetMissileActive, jetMissileX, jetMissileY,
                                    jetObstacleActive, jetObstacleX, jetObstacleY, MaxJetObstacles,
                                    ObstacleRadius, jetScore, jetDifficulty, jetGameOver);
            prevJetPos = JetPos;
        }
    }

} // namespace JetVectorGame

#endif