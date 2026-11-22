#include "Game/JetVector.h"

namespace JetVectorGame
{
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
}
