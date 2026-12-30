#include "Game/Tetris.h"

#include "Game/GameSettings.h"

namespace TetrisGame
{
    namespace
    {
        constexpr int8_t BoardWidth = 10;
        constexpr int8_t BoardHeight = 18;
        constexpr uint16_t FullRow = (1u << BoardWidth) - 1;
        constexpr uint32_t InitialDropIntervalMs = 600;
        constexpr uint32_t MinimumDropIntervalMs = 120;
        constexpr uint32_t DropIntervalReductionPerDifficultyMs = 130;
        constexpr uint32_t DropIntervalReductionMs = 20;

        constexpr uint8_t PieceShapes[7][4] = {
            {0b0000, 0b1111, 0b0000, 0b0000}, // I
            {0b0110, 0b0110, 0b0000, 0b0000}, // O
            {0b0010, 0b0111, 0b0000, 0b0000}, // T
            {0b0110, 0b1100, 0b0000, 0b0000}, // S
            {0b1100, 0b0110, 0b0000, 0b0000}, // Z
            {0b0001, 0b0111, 0b0000, 0b0000}, // J
            {0b0100, 0b0111, 0b0000, 0b0000}, // L
        };

        uint16_t board[BoardHeight] = {};
        uint8_t pieceRows[4] = {};
        uint8_t pieceBag[7] = {};
        uint8_t bagIndex = 7;
        int8_t pieceX = 3;
        int8_t pieceY = 0;
        uint32_t score = 0;
        uint16_t totalLines = 0;
        uint8_t activeDifficulty = 1;
        uint32_t nextDropAt = 0;
        bool gameOver = false;
        bool needsRedraw = true;

        void refillPieceBag()
        {
            for (uint8_t i = 0; i < 7; ++i)
                pieceBag[i] = i;

            for (int i = 6; i > 0; --i)
            {
                const int swapIndex = random(i + 1);
                const uint8_t value = pieceBag[i];
                pieceBag[i] = pieceBag[swapIndex];
                pieceBag[swapIndex] = value;
            }
            bagIndex = 0;
        }

        bool collides(const uint8_t *rows, int8_t x, int8_t y)
        {
            for (int8_t row = 0; row < 4; ++row)
            {
                for (int8_t column = 0; column < 4; ++column)
                {
                    if ((rows[row] & (1u << column)) == 0)
                        continue;

                    const int8_t boardX = x + column;
                    const int8_t boardY = y + row;
                    if (boardX < 0 || boardX >= BoardWidth || boardY >= BoardHeight)
                        return true;
                    if (boardY >= 0 && (board[boardY] & (1u << boardX)) != 0)
                        return true;
                }
            }
            return false;
        }

        bool spawnPiece()
        {
            if (bagIndex >= 7)
                refillPieceBag();

            const uint8_t pieceIndex = pieceBag[bagIndex++];
            for (uint8_t row = 0; row < 4; ++row)
                pieceRows[row] = PieceShapes[pieceIndex][row];

            pieceX = 3;
            pieceY = 0;
            if (collides(pieceRows, pieceX, pieceY))
            {
                gameOver = true;
                buzzer.playOnceTone(NOTE_AS5, 250);
                return false;
            }
            return true;
        }

        void clearFullRows()
        {
            int8_t writeRow = BoardHeight - 1;
            uint8_t clearedRows = 0;
            for (int8_t readRow = BoardHeight - 1; readRow >= 0; --readRow)
            {
                if (board[readRow] == FullRow)
                {
                    ++clearedRows;
                    continue;
                }

                board[writeRow--] = board[readRow];
            }

            while (writeRow >= 0)
                board[writeRow--] = 0;

            if (clearedRows == 0)
                return;

            constexpr uint16_t linePoints[] = {0, 100, 300, 500, 800};
            const uint8_t pointsIndex = clearedRows > 4 ? 4 : clearedRows;
            const uint16_t level = 1 + totalLines / 10;
            score += static_cast<uint32_t>(linePoints[pointsIndex]) * level;
            totalLines += clearedRows;
            buzzer.playOnceTone(NOTE_C6, 90);
        }

        void lockPiece()
        {
            for (int8_t row = 0; row < 4; ++row)
            {
                for (int8_t column = 0; column < 4; ++column)
                {
                    if ((pieceRows[row] & (1u << column)) == 0)
                        continue;

                    const int8_t boardY = pieceY + row;
                    if (boardY >= 0 && boardY < BoardHeight)
                        board[boardY] |= 1u << (pieceX + column);
                }
            }

            clearFullRows();
            spawnPiece();
            needsRedraw = true;
        }

        void moveHorizontal(int direction)
        {
            if (direction == 0 || gameOver)
                return;

            const int8_t nextX = pieceX + (direction > 0 ? 1 : -1);
            if (!collides(pieceRows, nextX, pieceY))
            {
                pieceX = nextX;
                needsRedraw = true;
            }
        }

        void rotatePiece()
        {
            if (gameOver)
                return;

            uint8_t rotatedRows[4] = {};
            for (int8_t row = 0; row < 4; ++row)
            {
                for (int8_t column = 0; column < 4; ++column)
                {
                    if ((pieceRows[row] & (1u << column)) != 0)
                        rotatedRows[column] |= 1u << (3 - row);
                }
            }

            constexpr int8_t wallKicks[] = {0, -1, 1, -2, 2};
            for (int8_t kick : wallKicks)
            {
                if (!collides(rotatedRows, pieceX + kick, pieceY))
                {
                    for (uint8_t row = 0; row < 4; ++row)
                        pieceRows[row] = rotatedRows[row];
                    pieceX += kick;
                    needsRedraw = true;
                    return;
                }
            }
        }

        uint32_t dropInterval()
        {
            const uint32_t initialInterval =
                InitialDropIntervalMs -
                (activeDifficulty - 1) * DropIntervalReductionPerDifficultyMs;
            const uint32_t minimumInterval =
                MinimumDropIntervalMs - (activeDifficulty - 1) * 15;
            const uint32_t reduction =
                static_cast<uint32_t>(totalLines / 10) * DropIntervalReductionMs;
            return reduction >= initialInterval - minimumInterval
                       ? minimumInterval
                       : initialInterval - reduction;
        }
    } // namespace

    void initialize()
    {
        for (uint8_t row = 0; row < BoardHeight; ++row)
            board[row] = 0;

        score = 0;
        totalLines = 0;
        activeDifficulty = GameSettings::difficultyLevel;
        gameOver = false;
        bagIndex = 7;
        randomSeed(micros());
        nextDropAt = millis() + dropInterval();
        needsRedraw = true;
        spawnPiece();
    }

    void handleShortPress()
    {
        if (!InputManager::consumeShortPress())
            return;

        if (gameOver)
            initialize();
        else
            rotatePiece();
    }

    void update()
    {
        moveHorizontal(getEncoderDirection());

        const uint32_t now = millis();
        if (!gameOver && static_cast<int32_t>(now - nextDropAt) >= 0)
        {
            nextDropAt = now + dropInterval();
            if (collides(pieceRows, pieceX, pieceY + 1))
                lockPiece();
            else
            {
                ++pieceY;
                needsRedraw = true;
            }
        }

        if (!needsRedraw)
            return;

        oled.DrawTetrisScene(board, pieceRows, pieceX, pieceY, score, totalLines, gameOver);
        needsRedraw = false;
    }
} // namespace TetrisGame
