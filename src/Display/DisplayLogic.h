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
    BitmapAnim _irCaptureAnim;
    BitmapAnim _irSendingAnim;
    const BitmapAnim *_lastAnim = nullptr;
    char _lastLine[24] = "";
    char _lastHint[32] = "";
    uint8_t _batteryPercentage = 0;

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
        const uint8_t position = settingCount == 1
                                     ? 61
                                     : 64 - 3 - ((64 - 6) * selectedIndex) / (settingCount - 1);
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
        return !_frameCacheValid ||
               memcmp(_lastFrame, frame, sizeof(_lastFrame)) != 0;
    }

    void sendBufferIfChanged()
    {
        if (!bufferDiffersFromLastFrame())
            return;

        _u8g2.sendBuffer();
        cacheCurrentFrame();
    }

    template <typename DrawFunction>
    void renderFrame(DrawFunction draw)
    {
        _u8g2.clearBuffer();
        _u8g2.setDrawColor(1);
        draw();
        sendBufferIfChanged();
    }

public:
    OLEDManager() : _u8g2(U8G2_R0, /* reset=*/U8X8_PIN_NONE) {}

    void begin()
    {
        _u8g2.begin();
        _u8g2.setBusClock(800000);
        _frameCacheValid = false;
        invalidateAnimCache();

        _irCaptureAnim.init((const uint8_t *)IRCapture_frames, 32, 32, IRCapture_frames_COUNT, 21, 48, 8, ANIM_LOOP, ANIM_DIR_H, true, ANIM_MSB);
        _irSendingAnim.init((const uint8_t *)IRSending_frames, 32, 32, IRSending_frames_COUNT, 21, 48, 8, ANIM_LOOP, ANIM_DIR_H, true, ANIM_MSB);
    }

    void setBrightness(uint8_t percent)
    {
        const uint8_t contrast = static_cast<uint8_t>(
            (static_cast<uint16_t>(percent) * 255 + 50) / 100);
        _u8g2.setContrast(contrast);
    }

    void setBatteryPercentage(uint8_t percentage)
    {
        _batteryPercentage = percentage;
    }

    void DrawMainMenu(uint8_t selectedMenu)
    {
        invalidateAnimCache();
        renderFrame([this, selectedMenu]()
        {
            drawMainMenuContent(selectedMenu);
        });
    }

    void DrawMessagePage(const char *title, const char *line1,
                         const char *line2 = nullptr, const char *line3 = nullptr)
    {
        invalidateAnimCache();
        renderFrame([this, title, line1, line2, line3]()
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

    void DrawCompactMessagePage(const char *title, const char *line1,
                                const char *line2 = nullptr,
                                const char *line3 = nullptr)
    {
        invalidateAnimCache();
        renderFrame([this, title, line1, line2, line3]()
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

    void DrawMassagePageWithAnim(const char *line1, const char *hint, BitmapAnim &anime)
    {
        const bool frameChanged = anime.update();
        const bool fullRedraw = (&anime != _lastAnim) ||
                                strcmp(line1, _lastLine) != 0 ||
                                strcmp(hint, _lastHint) != 0;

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
        renderFrame([this, selectedIndex]()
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

    void DrawIRPage(const char *slotLabel, const char *slotDescription, const char *hint, const bool SendORCapture = true)
    {

        char line1[24];
        snprintf(line1, sizeof(line1), "Slot %s: %s",
                 slotLabel,
                 slotDescription);

        DrawMassagePageWithAnim(line1, hint,
                                SendORCapture ? _irCaptureAnim : _irSendingAnim);
    }

    void DrawJetVectorScene(uint8_t jetX, bool missileActive,
                            uint8_t missileX, uint8_t missileY,
                            const bool *obstacleActive,
                            const uint8_t *obstacleX,
                            const uint8_t *obstacleY, uint8_t obstacleCount,
                            uint8_t obstacleRadius, uint32_t score,
                            uint8_t difficulty, bool gameOver)
    {
        invalidateAnimCache();
        renderFrame([this, jetX, missileActive, missileX, missileY,
                     obstacleActive, obstacleX, obstacleY, obstacleCount,
                     obstacleRadius, score, difficulty, gameOver]()
        {
            _u8g2.drawXBMP(jetX, 40, 12, 12, Game_JetVector_JetPixel);

            if (missileActive)
                _u8g2.drawBox(missileX + 5, missileY, 2, 4);

            for (uint8_t i = 0; i < obstacleCount; ++i)
            {
                if (obstacleActive[i])
                {
                    _u8g2.drawFilledEllipse(obstacleX[i], obstacleY[i],
                                            obstacleRadius, obstacleRadius);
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
                _u8g2.drawStr(FindCenter(_u8g2.getStrWidth(scoreText)), 36,
                              scoreText);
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

    void DrawProcessPage(const uint8_t *bitmap, const char *teks)
    {
        invalidateAnimCache();
        renderFrame([this, bitmap, teks]()
        {
            _u8g2.setFontMode(1);
            _u8g2.setBitmapMode(1);

            _u8g2.drawXBMP(10, 10, 107, 47, bitmap);

            _u8g2.setFont(u8g2_font_haxrcorp4089_tr);
            _u8g2.drawStr(50, 55, teks);
        });
    }

    void DrawIconMenu(const char *selectedLabel,
                      const char *previousLabel,
                      const char *nextLabel,
                      uint8_t selectedIndex,
                      uint8_t itemCount,
                      const uint8_t *const *icons)
    {
        if (itemCount == 0)
            return;

        selectedIndex %= itemCount;
        const uint8_t previousIndex = (selectedIndex + itemCount - 1) % itemCount;
        const uint8_t nextIndex = (selectedIndex + 1) % itemCount;

        invalidateAnimCache();
        renderFrame([this, selectedLabel, previousLabel, nextLabel,
                     selectedIndex, itemCount, icons, previousIndex, nextIndex]()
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
            _u8g2.drawXBMP(6, 3, 16, 16, icons[previousIndex]);
            // Icon 3
            _u8g2.drawXBMP(6, 46, 16, 16, icons[nextIndex]);
            drawScrollBar(selectedIndex, itemCount);
        });
    }

    void DrawMenu(const char *selectedLabel,
                  const char *previousLabel,
                  const char *nextLabel,
                  uint8_t selectedIndex,
                  uint8_t itemCount)
    {
        if (itemCount == 0)
            return;

        selectedIndex %= itemCount;
        invalidateAnimCache();

        renderFrame([this, selectedLabel, previousLabel, nextLabel,
                     selectedIndex, itemCount]()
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

    void DrawSettingEditor(const char *title, const char *value)
    {
        invalidateAnimCache();
        renderFrame([this, title, value]()
        {
            _u8g2.setDrawColor(1);
            _u8g2.setFontMode(1);
            _u8g2.setFont(u8g2_font_helvB08_tr);
            _u8g2.drawStr(FindCenter(_u8g2.getStrWidth(title)), 16, title);
            _u8g2.drawHLine(8, 21, 112);

            _u8g2.drawStr(FindCenter(_u8g2.getStrWidth(value)), 43, value);

            const char *hint = "Rotary: adjust  Press: save";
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
    }

private:
    void drawMainMenuContent(uint8_t n)
    {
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
        _u8g2.drawXBMP(4, 22, 20, 20, MenuAllArray[n]);
        DrawBattery(_batteryPercentage);
    }
};
