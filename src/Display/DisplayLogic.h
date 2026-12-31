#pragma once

inline int FindCenter(int x, int length = 128)
{
    return (length - x) / 2;
}

class OLEDManager
{
  private:
    U8G2_SH1106_128X64_NONAME_F_HW_I2C _u8g2; // OLED Display
    static constexpr size_t FRAME_BUFFER_SIZE = 128 * 64 / 8;
    uint8_t _lastFrame[FRAME_BUFFER_SIZE] = {};
    bool _frameCacheValid = false;
    bool _isSleeping = false;
    BitmapAnim _irCaptureAnim;
    BitmapAnim _irSendingAnim;
    const BitmapAnim *_lastAnim = nullptr;
    char _lastLine[24] = "";
    char _lastHint[32] = "";
    uint8_t _batteryPercentage = 0;
    uint8_t _brightnessPercentage = 100;

    void applyBrightness()
    {
        uint8_t effectivePercentage = _brightnessPercentage;
        if (_batteryPercentage <= LOW_BATTERY_WARNING_PERCENT && effectivePercentage > 35)
            effectivePercentage = 35;

        const uint8_t contrast =
            static_cast<uint8_t>((static_cast<uint16_t>(effectivePercentage) * 255 + 50) / 100);
        _u8g2.setContrast(contrast);
    }

    void drawlineTitle(const char *title)
    {
        _u8g2.setFont(u8g2_font_6x10_tf);
        _u8g2.drawStr(FindCenter(_u8g2.getStrWidth(title)), 10, title);
        _u8g2.drawHLine(0, 14, 128);
    }

    void drawScrollBar(uint8_t selectedIndex, uint8_t settingCount)
    {
        if (settingCount == 0)
            return;

        _u8g2.setDrawColor(1);
        const uint8_t position =
            settingCount == 1 ? 61 : 64 - 3 - ((64 - 6) * selectedIndex) / (settingCount - 1);
        _u8g2.drawEllipse(125, position, 1, 2);

        _u8g2.setDrawColor(2);
        _u8g2.drawVLine(125, 0, 64);

        _u8g2.setDrawColor(1);
    }

    void invalidateAnimCache()
    {
        _lastAnim = nullptr;
    }

    void cacheCurrentFrame()
    {
        memcpy(_lastFrame, _u8g2.getBufferPtr(), sizeof(_lastFrame));
        _frameCacheValid = true;
    }

    bool bufferDiffersFromLastFrame()
    {
        const uint8_t *frame = _u8g2.getBufferPtr();
        return !_frameCacheValid || memcmp(_lastFrame, frame, sizeof(_lastFrame)) != 0;
    }

    void sendBufferIfChanged()
    {
        if (!bufferDiffersFromLastFrame())
            return;

        _u8g2.sendBuffer();
        cacheCurrentFrame();
    }

    template <typename DrawFunction> void renderFrame(DrawFunction draw)
    {
        if (_isSleeping)
            return;

        _u8g2.clearBuffer();
        _u8g2.setDrawColor(1);
        draw();
        sendBufferIfChanged();
    }

  public:
    OLEDManager()
        : _u8g2(U8G2_R0, /* reset=*/U8X8_PIN_NONE, PIN_I2C_SCL, PIN_I2C_SDA)
    {
    }

    void begin()
    {
        _u8g2.setI2CAddress(OLED_I2C_ADDRESS << 1);
        _u8g2.begin();
        _u8g2.setBusClock(800000);
        _frameCacheValid = false;
        invalidateAnimCache();

        _irCaptureAnim.init((const uint8_t *)IRCapture_frames, 32, 32, IRCapture_frames_COUNT, 21,
                            48, 8, ANIM_LOOP, ANIM_DIR_H, true, ANIM_MSB);
        _irSendingAnim.init((const uint8_t *)IRSending_frames, 32, 32, IRSending_frames_COUNT, 21,
                            48, 8, ANIM_LOOP, ANIM_DIR_H, true, ANIM_MSB);
    }

    void setPowerSave(bool enabled)
    {
        if (_isSleeping == enabled)
            return;

        _isSleeping = enabled;
        _u8g2.setPowerSave(enabled);
        if (!enabled)
        {
            _u8g2.sendBuffer();
            cacheCurrentFrame();
        }
    }

    void setBrightness(uint8_t percent)
    {
        _brightnessPercentage = percent > 100 ? 100 : percent;
        applyBrightness();
    }

    void setInverted(bool inverted)
    {
        _u8g2.sendF("c", inverted ? 0xA7 : 0xA6);
    }

    void setBatteryPercentage(uint8_t percentage)
    {
        _batteryPercentage = percentage > 100 ? 100 : percentage;
        applyBrightness();
    }

    uint8_t getBatteryPercentage() const
    {
        return _batteryPercentage;
    }

    void DrawMainMenu(uint8_t selectedMenu)
    {
        invalidateAnimCache();
        renderFrame([this, selectedMenu]() { drawMainMenuContent(selectedMenu); });
    }

    void DrawMessagePage(const char *title, const char *line1, const char *line2 = nullptr,
                         const char *line3 = nullptr)
    {
        invalidateAnimCache();
        renderFrame(
            [this, title, line1, line2, line3]()
            {
                drawlineTitle(title);
                _u8g2.setFont(u8g2_font_t0_16b_tr);
                _u8g2.drawStr(FindCenter(_u8g2.getStrWidth(line1)), 38, line1);

                if (line2 != nullptr)
                {
                    _u8g2.setFont(u8g2_font_4x6_tr);
                    _u8g2.drawStr(1, 55, line2);
                }
                if (line3 != nullptr)
                {
                    _u8g2.setFont(u8g2_font_4x6_tr);
                    _u8g2.drawStr(1, 62, line3);
                }
            });
    }

    void DrawCompactMessagePage(const char *title, const char *line1, const char *line2 = nullptr,
                                const char *line3 = nullptr)
    {
        invalidateAnimCache();
        renderFrame(
            [this, title, line1, line2, line3]()
            {
                drawlineTitle(title);
                _u8g2.setFont(u8g2_font_6x10_tf);
                if (_u8g2.getStrWidth(line1) > 126)
                    _u8g2.setFont(u8g2_font_4x6_tr);
                _u8g2.drawStr(FindCenter(_u8g2.getStrWidth(line1)), 38, line1);

                _u8g2.setFont(u8g2_font_4x6_tr);
                if (line2 != nullptr)
                    _u8g2.drawStr(1, 55, line2);
                if (line3 != nullptr)
                    _u8g2.drawStr(1, 62, line3);
            });
    }

    void DrawOtaProgressPage(const char *title, const char *apName, const char *status,
                             uint8_t percent)
    {
        if (percent > 100)
            percent = 100;

        invalidateAnimCache();
        renderFrame(
            [this, title, apName, status, percent]()
            {
                drawlineTitle(title);
                _u8g2.setFont(u8g2_font_6x10_tf);
                _u8g2.drawStr(FindCenter(_u8g2.getStrWidth(apName)), 30, apName);

                _u8g2.setFont(u8g2_font_4x6_tr);
                _u8g2.drawStr(1, 39, status);

                constexpr uint8_t barX = 4;
                constexpr uint8_t barY = 43;
                constexpr uint8_t barWidth = 120;
                constexpr uint8_t barHeight = 10;
                _u8g2.drawFrame(barX, barY, barWidth, barHeight);
                const uint8_t fillWidth =
                    percent == 0 ? 0 : (percent * (barWidth - 4) + 50) / 100;
                if (fillWidth > 0)
                    _u8g2.drawBox(barX + 2, barY + 2, fillWidth, barHeight - 4);

                char percentText[8];
                snprintf(percentText, sizeof(percentText), "%u%%", percent);
                _u8g2.setFont(u8g2_font_6x10_tf);
                _u8g2.drawStr(FindCenter(_u8g2.getStrWidth(percentText), 128), 62, percentText);
            });
    }

    void DrawDistanceHistory(const uint16_t *samples, uint8_t sampleCount,
                             uint16_t alertThresholdCm, uint16_t maxDistanceCm,
                             uint16_t currentDistanceCm)
    {
        if (samples == nullptr || sampleCount == 0 || maxDistanceCm == 0)
            return;

        invalidateAnimCache();
        renderFrame(
            [this, samples, sampleCount, alertThresholdCm, maxDistanceCm, currentDistanceCm]()
            {
                drawlineTitle("Distance History");
                char status[32];
                snprintf(status, sizeof(status), "Now %ucm  Alert %ucm",
                         static_cast<unsigned int>(currentDistanceCm),
                         static_cast<unsigned int>(alertThresholdCm));
                _u8g2.setFont(u8g2_font_4x6_tr);
                _u8g2.drawStr(2, 21, status);

                constexpr int chartLeft = 4;
                constexpr int chartRight = 123;
                constexpr int chartTop = 25;
                constexpr int chartBottom = 59;
                constexpr int chartHeight = chartBottom - chartTop;
                _u8g2.drawFrame(chartLeft, chartTop, chartRight - chartLeft + 1, chartHeight + 1);

                const uint16_t boundedThreshold =
                    alertThresholdCm < maxDistanceCm ? alertThresholdCm : maxDistanceCm;
                const int thresholdY =
                    chartBottom - (boundedThreshold * chartHeight) / maxDistanceCm;
                _u8g2.drawHLine(chartLeft + 1, thresholdY, chartRight - chartLeft - 1);

                int previousX = chartLeft + 1;
                int previousY = chartBottom - 1;
                for (uint8_t i = 0; i < sampleCount; ++i)
                {
                    const int x = sampleCount == 1
                                      ? chartLeft + 1
                                      : chartLeft + 1 +
                                            (i * (chartRight - chartLeft - 2)) / (sampleCount - 1);
                    const uint16_t boundedSample =
                        samples[i] < maxDistanceCm ? samples[i] : maxDistanceCm;
                    const int y =
                        chartBottom - 1 - (boundedSample * (chartHeight - 2)) / maxDistanceCm;
                    if (i > 0)
                        _u8g2.drawLine(previousX, previousY, x, y);
                    else
                        _u8g2.drawPixel(x, y);
                    previousX = x;
                    previousY = y;
                }
            });
    }

    void DrawSpectrum(const uint8_t *values, const uint8_t *peaks, uint8_t count)
    {
        if (values == nullptr || peaks == nullptr || count == 0)
            return;

        invalidateAnimCache();
        renderFrame(
            [this, values, peaks, count]()
            {

                // Draw axes
                _u8g2.drawVLine(2, 20, 40);  // Y-axis
                _u8g2.drawHLine(2, 60, 125); // X-axis

                // Labels
                _u8g2.setFont(u8g2_font_4x6_tr);
                _u8g2.drawStr(0, 18, "Pwr");
                _u8g2.drawStr(80, 18, "2.4-2.5GHz");

                for (uint8_t i = 0; i < count && i < 122; ++i)
                {
                    // Current value bar (max 5 samples -> 38 pixels)
                    if (values[i] > 0)
                    {
                        uint8_t barHeight = (values[i] * 38) / 5;
                        if (barHeight > 38)
                            barHeight = 38;
                        _u8g2.drawVLine(3 + i, 60 - barHeight, barHeight);
                    }

                    // Peak value dot
                    if (peaks[i] > 0)
                    {
                        uint8_t peakY = 60 - (peaks[i] * 38) / 5;
                        if (peakY < 22)
                            peakY = 22;
                        _u8g2.drawPixel(3 + i, peakY);
                    }
                }
            });
    }

    void DrawMassagePageWithAnim(const char *line1, const char *hint, BitmapAnim &anime)
    {
        if (_isSleeping)
            return;

        const bool frameChanged = anime.update();
        const bool fullRedraw =
            (&anime != _lastAnim) || strcmp(line1, _lastLine) != 0 || strcmp(hint, _lastHint) != 0;

        if (fullRedraw)
        {
            _lastAnim = &anime;
            strlcpy(_lastLine, line1, sizeof(_lastLine));
            strlcpy(_lastHint, hint, sizeof(_lastHint));

            _u8g2.clearBuffer();
            anime.draw(_u8g2);
            _u8g2.setFont(u8g2_font_haxrcorp4089_tr);
            _u8g2.drawStr(FindCenter(_u8g2.getStrWidth(line1)), 54, line1);
            _u8g2.setFont(u8g2_font_4x6_tr);
            _u8g2.drawStr(FindCenter(_u8g2.getStrWidth(hint)), 63, hint);
            sendBufferIfChanged();
        }
        else if (frameChanged)
        {
            _u8g2.setDrawColor(0);
            _u8g2.drawBox(48, 8, 32, 32); // hapus area animasi (x=48, y=8, 32x32)
            _u8g2.setDrawColor(1);
            anime.draw(_u8g2);
            if (bufferDiffersFromLastFrame())
            {
                _u8g2.updateDisplayArea(6, 1, 4, 4); // hanya 16 tile: ±5 ms, bukan 30 ms
                cacheCurrentFrame();
            }
        }
    }

    void DrawIRMenuPage(uint8_t selectedIndex)
    {
        invalidateAnimCache();
        renderFrame(
            [this, selectedIndex]()
            {
                _u8g2.setFontMode(1);
                _u8g2.setBitmapMode(1);

                _u8g2.setDrawColor(1);

                _u8g2.drawBox(selectedIndex == 0 ? 0 : 64, 0, 64, 63);

                if (selectedIndex == 0)
                    _u8g2.drawXBM(64, 0, 18, 63, Ir_image_SelectedOutline_L_bits);
                else
                    _u8g2.drawXBM(46, 0, 18, 63, Ir_image_SelectedOutline_R_bits);

                _u8g2.setDrawColor(2);

                _u8g2.drawXBM(20, 12, 26, 32, Ir_image_Capture_Icon_bits);
                _u8g2.drawXBM(81, 12, 32, 32, Ir_image_Send_Icon_bits);

                _u8g2.setFont(u8g2_font_6x12_tr);
                _u8g2.drawStr(13, 56, "Capture");

                _u8g2.drawStr(85, 57, "Send");

                _u8g2.setDrawColor(1);
            });
    }

    void DrawIRPage(const char *slotLabel, const char *slotDescription, const char *hint,
                    const bool SendORCapture = true)
    {

        char line1[40];
        snprintf(line1, sizeof(line1), "Slot %s: %s", slotLabel, slotDescription);

        DrawMassagePageWithAnim(line1, hint, SendORCapture ? _irCaptureAnim : _irSendingAnim);
    }

    void DrawJetVectorScene(uint8_t jetX, bool missileActive, uint8_t missileX, uint8_t missileY,
                            const bool *obstacleActive, const uint8_t *obstacleX,
                            const uint8_t *obstacleY, uint8_t obstacleCount, uint8_t obstacleRadius,
                            uint32_t score, uint8_t difficulty, bool gameOver)
    {
        invalidateAnimCache();
        renderFrame(
            [this, jetX, missileActive, missileX, missileY, obstacleActive, obstacleX, obstacleY,
             obstacleCount, obstacleRadius, score, difficulty, gameOver]()
            {
                _u8g2.drawXBMP(jetX, 40, 12, 12, Game_JetVector_JetPixel);

                if (missileActive)
                    _u8g2.drawBox(missileX + 5, missileY, 2, 4);

                for (uint8_t i = 0; i < obstacleCount; ++i)
                {
                    if (obstacleActive[i])
                    {
                        _u8g2.drawFilledEllipse(obstacleX[i], obstacleY[i], obstacleRadius,
                                                obstacleRadius);
                    }
                }

                if (gameOver)
                {
                    _u8g2.clearBuffer();
                    char scoreText[24];
                    snprintf(scoreText, sizeof(scoreText), "Score:%lu D:%u",
                             static_cast<unsigned long>(score),
                             static_cast<unsigned int>(difficulty));
                    _u8g2.drawBox(10, 16, 108, 36);
                    _u8g2.setDrawColor(0);
                    _u8g2.setFont(u8g2_font_4x6_tr);
                    const char *title = "GAME OVER";
                    _u8g2.drawStr(FindCenter(_u8g2.getStrWidth(title)), 26, title);
                    _u8g2.drawStr(FindCenter(_u8g2.getStrWidth(scoreText)), 36, scoreText);
                    const char *hint = "Press: retry  Hold: exit";
                    _u8g2.drawStr(FindCenter(_u8g2.getStrWidth(hint)), 46, hint);
                    _u8g2.setDrawColor(1);
                }
                else
                {
                    char scoreText[24];
                    snprintf(scoreText, sizeof(scoreText), "Score:%lu D:%u",
                             static_cast<unsigned long>(score),
                             static_cast<unsigned int>(difficulty));
                    _u8g2.setFont(u8g2_font_4x6_tr);
                    _u8g2.drawStr(0, 63, scoreText);
                }
            });
    }

    void DrawSnakeScene(const uint16_t *segments, uint16_t length, uint16_t food, uint32_t score,
                        bool paused, bool gameOver)
    {
        if (segments == nullptr || length == 0)
            return;

        renderFrame(
            [this, segments, length, food, score, paused, gameOver]()
            {
                for (uint16_t i = 0; i < length; ++i)
                {
                    const uint16_t cell = segments[i];
                    const int x = (cell % 32) * 4;
                    const int y = 1 + (cell / 32) * 4;
                    if (i == 0)
                        _u8g2.drawBox(x, y, 4, 4);
                    else
                        _u8g2.drawBox(x + 1, y + 1, 2, 2);
                }

                _u8g2.drawDisc((food % 32) * 4 + 2, 1 + (food / 32) * 4 + 2, 1);
                _u8g2.setFont(u8g2_font_4x6_tr);
                char status[36];
                snprintf(status, sizeof(status), "Score:%lu Rot:turn Btn:pause",
                         static_cast<unsigned long>(score));
                _u8g2.drawStr(1, 63, status);

                if (paused || gameOver)
                {
                    _u8g2.drawBox(16, 23, 96, 22);
                    _u8g2.setDrawColor(0);
                    const char *title = gameOver ? "GAME OVER" : "PAUSED";
                    _u8g2.drawStr(FindCenter(_u8g2.getStrWidth(title)), 32, title);
                    const char *hint = gameOver ? "Press: retry Hold: back" : "Press: continue";
                    _u8g2.drawStr(FindCenter(_u8g2.getStrWidth(hint)), 40, hint);
                    _u8g2.setDrawColor(1);
                }
            });
    }

    void DrawTetrisScene(const uint16_t *board, const uint8_t *pieceRows, int8_t pieceX,
                         int8_t pieceY, uint32_t score, uint16_t lines, bool gameOver)
    {
        if (board == nullptr || pieceRows == nullptr)
            return;

        renderFrame(
            [this, board, pieceRows, pieceX, pieceY, score, lines, gameOver]()
            {
                constexpr uint8_t boardWidth = 10;
                constexpr uint8_t boardHeight = 18;
                constexpr uint8_t cellWidth = 8;
                constexpr uint8_t cellHeight = 3;
                constexpr uint8_t boardX = 1;
                constexpr uint8_t boardY = 1;

                for (uint8_t row = 0; row < boardHeight; ++row)
                {
                    for (uint8_t column = 0; column < boardWidth; ++column)
                    {
                        if ((board[row] & (1u << column)) != 0)
                            _u8g2.drawBox(boardX + column * cellWidth, boardY + row * cellHeight,
                                          cellWidth - 1, cellHeight - 1);
                    }
                }

                for (int8_t row = 0; row < 4; ++row)
                {
                    for (int8_t column = 0; column < 4; ++column)
                    {
                        const int8_t x = pieceX + column;
                        const int8_t y = pieceY + row;
                        if ((pieceRows[row] & (1u << column)) != 0 && x >= 0 &&
                            x < boardWidth && y >= 0 && y < boardHeight)
                        {
                            _u8g2.drawBox(boardX + x * cellWidth, boardY + y * cellHeight,
                                          cellWidth - 1, cellHeight - 1);
                        }
                    }
                }

                _u8g2.setFont(u8g2_font_4x6_tr);
                char scoreText[20];
                char linesText[20];
                snprintf(scoreText, sizeof(scoreText), "Score:%lu",
                         static_cast<unsigned long>(score));
                snprintf(linesText, sizeof(linesText), "Lines:%u",
                         static_cast<unsigned int>(lines));
                _u8g2.drawStr(86, 14, scoreText);
                _u8g2.drawStr(86, 25, linesText);
                _u8g2.drawStr(86, 41, "Rot: button");
                _u8g2.drawStr(86, 51, "Hold: back");

                if (gameOver)
                {
                    _u8g2.drawBox(16, 22, 88, 20);
                    _u8g2.setDrawColor(0);
                    _u8g2.setFont(u8g2_font_4x6_tr);
                    _u8g2.drawStr(45, 30, "GAME OVER");
                    _u8g2.drawStr(36, 38, "Press: retry");
                    _u8g2.setDrawColor(1);
                }
            });
    }

    void DrawPongScene(uint8_t playerPaddleY, uint8_t opponentPaddleY, uint8_t ballX,
                       uint8_t ballY, uint8_t playerScore, uint8_t opponentScore, bool servePending,
                       bool gameOver)
    {
        renderFrame(
            [this, playerPaddleY, opponentPaddleY, ballX, ballY, playerScore, opponentScore,
             servePending, gameOver]()
            {
                for (uint8_t y = 14; y < 61; y += 6)
                    _u8g2.drawVLine(63, y, 3);

                _u8g2.drawBox(5, playerPaddleY, 2, 12);
                _u8g2.drawBox(121, opponentPaddleY, 2, 12);
                _u8g2.drawDisc(ballX, ballY, 2);

                _u8g2.setFont(u8g2_font_4x6_tr);
                char scoreText[12];
                snprintf(scoreText, sizeof(scoreText), "%u - %u",
                         static_cast<unsigned int>(playerScore),
                         static_cast<unsigned int>(opponentScore));
                _u8g2.drawStr(57, 10, scoreText);
                _u8g2.drawStr(3, 63, "Rot: move  Press: serve  Hold: back");

                if (servePending || gameOver)
                {
                    _u8g2.drawBox(22, 29, 84, 16);
                    _u8g2.setDrawColor(0);
                    _u8g2.setFont(u8g2_font_4x6_tr);
                    const char *title = gameOver ? "GAME OVER" : "READY TO SERVE";
                    _u8g2.drawStr(FindCenter(_u8g2.getStrWidth(title)), 37, title);
                    if (gameOver)
                        _u8g2.drawStr(35, 43, "Press: retry");
                    _u8g2.setDrawColor(1);
                }
            });
    }

    void DrawGameScores(const char *title, const uint32_t *scores, uint8_t scoreCount)
    {
        invalidateAnimCache();
        renderFrame(
            [this, title, scores, scoreCount]()
            {
                drawlineTitle(title);
                if (scoreCount == 0)
                {
                    const char *emptyMessage = "No scores yet";
                    _u8g2.setFont(u8g2_font_6x10_tf);
                    _u8g2.drawStr(FindCenter(_u8g2.getStrWidth(emptyMessage)), 39, emptyMessage);
                }
                else
                {
                    _u8g2.setFont(u8g2_font_4x6_tr);
                    const uint8_t displayedCount = scoreCount < 5 ? scoreCount : 5;
                    for (uint8_t i = 0; i < displayedCount; ++i)
                    {
                        char scoreText[24];
                        snprintf(scoreText, sizeof(scoreText), "%u. %lu",
                                 static_cast<unsigned int>(i + 1),
                                 static_cast<unsigned long>(scores[i]));
                        _u8g2.drawStr(4, 23 + i * 7, scoreText);
                    }
                }
                _u8g2.setFont(u8g2_font_4x6_tr);
                _u8g2.drawStr(1, 63, "Rotary: switch  Hold: back");
            });
    }

    void DrawProcessPage(const uint8_t *bitmap, const char *teks)
    {
        invalidateAnimCache();
        renderFrame(
            [this, bitmap, teks]()
            {
                _u8g2.setFontMode(1);
                _u8g2.setBitmapMode(1);

                _u8g2.drawXBMP(10, 10, 107, 47, bitmap);

                _u8g2.setFont(u8g2_font_haxrcorp4089_tr);
                _u8g2.drawStr(50, 55, teks);
            });
    }

    void DrawIconMenu(const char *selectedLabel, const char *previousLabel, const char *nextLabel,
                      uint8_t selectedIndex, uint8_t itemCount, const uint8_t *const *icons)
    {
        if (itemCount == 0)
            return;

        selectedIndex %= itemCount;
        const uint8_t previousIndex = (selectedIndex + itemCount - 1) % itemCount;
        const uint8_t nextIndex = (selectedIndex + 1) % itemCount;

        invalidateAnimCache();
        renderFrame(
            [this, selectedLabel, previousLabel, nextLabel, selectedIndex, itemCount, icons,
             previousIndex, nextIndex]()
            {
                _u8g2.setFontMode(1);
                _u8g2.setBitmapMode(1);
                _u8g2.setDrawColor(1);
                // SelectedOutline
                _u8g2.drawXBMP(3, 22, 120, 21, image_Setting_Selected_Outline_bits);
                // string 1
                _u8g2.setFont(u8g2_font_haxrcorp4089_tr);
                _u8g2.drawStr(26, 56, previousLabel);
                // string 2
                _u8g2.drawStr(25, 14, nextLabel);
                // string 3
                _u8g2.drawStr(26, 35, selectedLabel);
                // Icon 1
                _u8g2.drawXBMP(6, 24, 16, 16, icons[selectedIndex]);
                // Icon 2
                _u8g2.drawXBMP(6, 3, 16, 16, icons[nextIndex]);
                // Icon 3
                _u8g2.drawXBMP(6, 46, 16, 16, icons[previousIndex]);
                drawScrollBar(selectedIndex, itemCount);
            });
    }

    void DrawMenu(const char *selectedLabel, const char *previousLabel, const char *nextLabel,
                  uint8_t selectedIndex, uint8_t itemCount)
    {
        if (itemCount == 0)
            return;

        selectedIndex %= itemCount;
        invalidateAnimCache();

        renderFrame(
            [this, selectedLabel, previousLabel, nextLabel, selectedIndex, itemCount]()
            {
                _u8g2.setFontMode(1);
                _u8g2.setBitmapMode(1);
                _u8g2.setDrawColor(1);
                _u8g2.drawXBMP(3, 22, 120, 21, image_Setting_Selected_Outline_bits);

                _u8g2.setFont(u8g2_font_haxrcorp4089_tr);
                _u8g2.drawStr(6, 56, previousLabel);
                _u8g2.drawStr(6, 14, nextLabel);
                _u8g2.drawStr(6, 35, selectedLabel);

                drawScrollBar(selectedIndex, itemCount);
            });
    }

    void DrawSettingEditor(const char *title, const char *value,
                           const char *hint = "Rotary: adjust  Press: save")
    {
        invalidateAnimCache();
        renderFrame(
            [this, title, value, hint]()
            {
                _u8g2.setDrawColor(1);
                _u8g2.setFontMode(1);
                _u8g2.setFont(u8g2_font_helvB08_tr);
                _u8g2.drawStr(FindCenter(_u8g2.getStrWidth(title)), 16, title);
                _u8g2.drawHLine(8, 21, 112);

                _u8g2.drawStr(FindCenter(_u8g2.getStrWidth(value)), 43, value);

                _u8g2.setFont(u8g2_font_4x6_tr);
                _u8g2.drawStr(FindCenter(_u8g2.getStrWidth(hint)), 61, hint);
            });
    }

    void DrawBattery(uint8_t Persentage)
    {
        // rect 10
        _u8g2.setDrawColor(1);
        _u8g2.drawFrame(3, 55, 13, 6);
        // rect 11
        _u8g2.drawFrame(16, 57, 1, 3);
        // string 13
        // rect 13
        _u8g2.drawBox(5, 57, (Persentage * 9) / 100, 2);

        char Buf[5];
        snprintf(Buf, sizeof(Buf), "%d%%", Persentage);

        _u8g2.setFont(u8g2_font_5x7_tr);
        _u8g2.drawStr(19, 61, Buf);
        if (Persentage <= LOW_BATTERY_WARNING_PERCENT)
        {
            _u8g2.setFont(u8g2_font_4x6_tr);
            _u8g2.drawStr(40, 61, "LOW");
        }
    }

  private:
    void drawMainMenuContent(uint8_t n)
    {
        constexpr uint8_t menuIconCount = sizeof(MenuAllArray) / sizeof(MenuAllArray[0]);
        const uint8_t *menuIcon = n < menuIconCount ? MenuAllArray[n] : Menu_Setting_Icon;
        uint8_t indeksMax = n < numOfMenu - 1 ? n + 1 : 0;
        uint8_t indeksMin = n > 0 ? n - 1 : numOfMenu - 1;

        _u8g2.setFontMode(1);
        _u8g2.setBitmapMode(1);
        // rect 2
        _u8g2.setDrawColor(1);
        _u8g2.drawXBMP(26, 22, 94, 20, image_Menu_Selected_Outline_bits);
        // Main String
        _u8g2.setDrawColor(2);
        _u8g2.setFont(u8g2_font_helvB08_tr);
        _u8g2.drawStr(29, 35, listMenu[n]);
        // string 10
        _u8g2.setDrawColor(1);
        _u8g2.setFont(u8g2_font_haxrcorp4089_tr);
        _u8g2.drawStr(FindCenter(_u8g2.getStrWidth(listMenu[indeksMax])), 16, listMenu[indeksMax]);
        // string 10
        _u8g2.drawStr(FindCenter(_u8g2.getStrWidth(listMenu[indeksMin])), 54, listMenu[indeksMin]);
        // SmallArrowUp
        _u8g2.drawXBMP(60, 2, 8, 5, image_SmallArrowUp_bits);
        // ButtonDown
        _u8g2.drawXBMP(60, 58, 8, 5, image_ButtonDown_bits);

        drawScrollBar(n, numOfMenu);

        // rect 9
        _u8g2.drawFrame(4, 22, 20, 20);
        _u8g2.drawXBMP(4, 22, 20, 20, menuIcon);
        DrawBattery(_batteryPercentage);
    }
};
