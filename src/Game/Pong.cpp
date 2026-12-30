#include "Game/Pong.h"

#include "Game/GameSettings.h"

namespace PongGame
{
    namespace
    {
        constexpr float CourtTop = 14.0f;
        constexpr float CourtBottom = 60.0f;
        constexpr float PaddleHeight = 12.0f;
        constexpr float PaddleMinY = CourtTop;
        constexpr float PaddleMaxY = CourtBottom - PaddleHeight;
        constexpr float PlayerPaddleX = 5.0f;
        constexpr float OpponentPaddleX = 121.0f;
        constexpr float PaddleWidth = 2.0f;
        constexpr float BallRadius = 2.0f;
        constexpr uint32_t FrameIntervalMs = 18;
        constexpr uint8_t PointsToWin = 5;

        float ballX = 64.0f;
        float ballY = 38.0f;
        float velocityX = 0.0f;
        float velocityY = 0.0f;
        float playerPaddleY = 32.0f;
        float opponentPaddleY = 32.0f;
        uint8_t playerScore = 0;
        uint8_t opponentScore = 0;
        uint8_t activeDifficulty = 1;
        uint32_t lastFrameAt = 0;
        bool servePending = true;
        bool gameOver = false;
        bool needsRedraw = true;

        float ballSpeedX()
        {
            return 85.0f + (activeDifficulty - 1) * 16.0f;
        }

        float ballSpeedY()
        {
            return 25.0f + (activeDifficulty - 1) * 8.0f;
        }

        float opponentSpeed()
        {
            return 45.0f + (activeDifficulty - 1) * 23.0f;
        }

        float clamp(float value, float minimum, float maximum)
        {
            if (value < minimum)
                return minimum;
            if (value > maximum)
                return maximum;
            return value;
        }

        void resetBall()
        {
            ballX = 64.0f;
            ballY = 38.0f;
            velocityX = 0.0f;
            velocityY = 0.0f;
            servePending = true;
            lastFrameAt = millis();
            needsRedraw = true;
        }

        void finishPoint(bool playerScored)
        {
            if (playerScored)
                ++playerScore;
            else
                ++opponentScore;

            buzzer.playOnceTone(playerScored ? NOTE_C6 : NOTE_AS5, 100);
            if (playerScore >= PointsToWin || opponentScore >= PointsToWin)
            {
                gameOver = true;
                ballX = 64.0f;
                ballY = 38.0f;
                velocityX = 0.0f;
                velocityY = 0.0f;
                servePending = false;
            }
            else
                resetBall();

            needsRedraw = true;
        }

        void serveBall()
        {
            const float direction = random(0, 2) == 0 ? -1.0f : 1.0f;
            const float verticalDirection = random(0, 2) == 0 ? -1.0f : 1.0f;
            velocityX = direction * ballSpeedX();
            velocityY = verticalDirection * ballSpeedY();
            servePending = false;
            lastFrameAt = millis();
            needsRedraw = true;
        }

        void movePlayerPaddle(int direction)
        {
            if (direction == 0)
                return;

            playerPaddleY = clamp(playerPaddleY + direction * 4.0f, PaddleMinY, PaddleMaxY);
            needsRedraw = true;
        }

        void updateBall(float deltaSeconds)
        {
            const float previousX = ballX;
            ballX += velocityX * deltaSeconds;
            ballY += velocityY * deltaSeconds;

            if (ballY - BallRadius <= CourtTop)
            {
                ballY = CourtTop + BallRadius;
                velocityY = fabsf(velocityY);
            }
            else if (ballY + BallRadius >= CourtBottom)
            {
                ballY = CourtBottom - BallRadius;
                velocityY = -fabsf(velocityY);
            }

            const float playerCenterY = playerPaddleY + PaddleHeight / 2.0f;
            if (velocityX < 0.0f && previousX - BallRadius >= PlayerPaddleX + PaddleWidth &&
                ballX - BallRadius <= PlayerPaddleX + PaddleWidth &&
                fabsf(ballY - playerCenterY) <= PaddleHeight / 2.0f + BallRadius)
            {
                ballX = PlayerPaddleX + PaddleWidth + BallRadius;
                velocityX = fabsf(velocityX);
                velocityY = clamp(velocityY + (ballY - playerCenterY) * 8.0f, -140.0f, 140.0f);
                needsRedraw = true;
            }

            const float opponentCenterY = opponentPaddleY + PaddleHeight / 2.0f;
            if (velocityX > 0.0f && previousX + BallRadius <= OpponentPaddleX &&
                ballX + BallRadius >= OpponentPaddleX &&
                fabsf(ballY - opponentCenterY) <= PaddleHeight / 2.0f + BallRadius)
            {
                ballX = OpponentPaddleX - BallRadius;
                velocityX = -fabsf(velocityX);
                velocityY =
                    clamp(velocityY + (ballY - opponentCenterY) * 7.0f, -140.0f, 140.0f);
                needsRedraw = true;
            }

            if (ballX + BallRadius < 0.0f)
            {
                finishPoint(false);
                return;
            }
            if (ballX - BallRadius > 127.0f)
            {
                finishPoint(true);
                return;
            }

            const float opponentTarget = velocityX > 0.0f
                                             ? ballY - PaddleHeight / 2.0f
                                             : (CourtTop + CourtBottom - PaddleHeight) / 2.0f;
            const float maxOpponentDelta = opponentSpeed() * deltaSeconds;
            const float opponentDelta = clamp(opponentTarget - opponentPaddleY,
                                              -maxOpponentDelta, maxOpponentDelta);
            opponentPaddleY =
                clamp(opponentPaddleY + opponentDelta, PaddleMinY, PaddleMaxY);
            needsRedraw = true;
        }
    } // namespace

    void initialize()
    {
        playerScore = 0;
        opponentScore = 0;
        playerPaddleY = 32.0f;
        opponentPaddleY = 32.0f;
        activeDifficulty = GameSettings::difficultyLevel;
        gameOver = false;
        randomSeed(micros());
        resetBall();
    }

    void handleShortPress()
    {
        if (!InputManager::consumeShortPress())
            return;

        if (gameOver)
            initialize();
        else if (servePending)
            serveBall();
    }

    void update()
    {
        movePlayerPaddle(getEncoderDirection());

        const uint32_t now = millis();
        const uint32_t elapsedMs = now - lastFrameAt;
        if (!gameOver && !servePending && elapsedMs >= FrameIntervalMs)
        {
            lastFrameAt = now;
            const float deltaSeconds = (elapsedMs > 50 ? 50 : elapsedMs) / 1000.0f;
            updateBall(deltaSeconds);
        }

        if (!needsRedraw)
            return;

        oled.DrawPongScene(static_cast<uint8_t>(playerPaddleY),
                           static_cast<uint8_t>(opponentPaddleY), static_cast<uint8_t>(ballX),
                           static_cast<uint8_t>(ballY), playerScore, opponentScore, servePending,
                           gameOver);
        needsRedraw = false;
    }
} // namespace PongGame
