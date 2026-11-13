#pragma once

#include <stdio.h>

#include "Display/Bitmap/AnimeEngine.h"
#include "Display/Bitmap/BitmapData.h"
#include "Display/Bitmap/BitmapFrame.h"


BitmapAnim WifiScanAnim;

int FindCenter(int x, int length = 128)
{
    return (length - x) / 2;
}

enum DisplayState
{
    Menu,
    Game,
    Settings
};

class OLEDManager
{
private:

    U8G2_SH1106_128X64_NONAME_2_HW_I2C _u8g2; // OLED Display

    DisplayState _state;

public:
    OLEDManager() : _u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE) {
        _state = Menu;
    }

    void begin(DisplayState state) {
        _state = state;
        _u8g2.begin();

        WifiScanAnim.init((const uint8_t *)WifiScanning_frames, 32, 32, WifiScanning_frames_COUNT, 21, 48, 8, ANIM_LOOP, ANIM_DIR_H, true, ANIM_MSB);
    }

    void RestartWifiAnimation()
    {
        WifiScanAnim.restart();
    }

    bool UpdateWifiAnimation()
    {
        const int previousFrame = WifiScanAnim.currentFrame();
        WifiScanAnim.update();
        return WifiScanAnim.currentFrame() != previousFrame;
    }

    void UpdateDisplay(){
        _u8g2.firstPage();
        do {
            switch (_state) {
                case Menu:
                    DrawMenu(indeksMenu);
                    break;
                case Game:
                    break;
                case Settings:
                    break;
            }
        } while (_u8g2.nextPage());
    }

    void DrawMessagePage(const char *title, const char *line1,
                         const char *line2, const char *line3)
    {
        _u8g2.firstPage();
        do {
            _u8g2.setFont(u8g2_font_6x10_tf);
            _u8g2.drawStr(0, 10, title);
            _u8g2.drawHLine(0, 14, 128);
            _u8g2.drawStr(0, 28, line1);
            _u8g2.drawStr(0, 40, line2);
            _u8g2.drawStr(0, 52, line3);
        } while (_u8g2.nextPage());
    }

    void DrawWifiPage(bool scanning, bool failed, int count, int selected,
                      const char *ssid, int rssi)
    {
        _u8g2.firstPage();
        do {

            if (scanning) {

                WifiScanAnim.draw(_u8g2);

            } else if (failed) {

                _u8g2.setFont(u8g2_font_6x10_tf);
                _u8g2.drawStr(0, 10, "WiFi Scan");
                _u8g2.drawHLine(0, 14, 128);

                _u8g2.drawStr(0, 31, "Scan failed");
            } else if (count == 0) {

                _u8g2.setFont(u8g2_font_6x10_tf);
                _u8g2.drawStr(0, 10, "WiFi Scan");
                _u8g2.drawHLine(0, 14, 128);

                _u8g2.drawStr(0, 31, "No networks found");
            } else {

                _u8g2.setFont(u8g2_font_6x10_tf);
                _u8g2.drawStr(0, 10, "WiFi Scan");
                _u8g2.drawHLine(0, 14, 128);

                char networkNumber[16];
                snprintf(networkNumber, sizeof(networkNumber), "%d/%d",
                         selected + 1, count);
                _u8g2.drawStr(0, 26, networkNumber);
                _u8g2.drawUTF8(0, 39, ssid);

                char signalStrength[20];
                snprintf(signalStrength, sizeof(signalStrength), "Signal: %d dBm", rssi);
                _u8g2.drawStr(0, 52, signalStrength);
            }

            _u8g2.drawStr(0, 63, "Press to return");
        } while (_u8g2.nextPage());
    }

    void DrawMenu(int n)
    {
        uint8_t indeksMax = n < numOfMenu - 1 ? n + 1 : 0;
        uint8_t indeksMin = n > 0 ? n - 1 : numOfMenu - 1;

        _u8g2.setFontMode(1);
        _u8g2.setBitmapMode(1);
        // string 1
        _u8g2.setFont(u8g2_font_t0_14b_tr);
        _u8g2.drawStr(27, 36, listMenu[n]);
        // rect 2
        _u8g2.setDrawColor(2);
        _u8g2.drawBox(26, 22, 94, 20);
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
        // ellipse 16
        _u8g2.drawEllipse(125, 3 + ((64 - 6) / (numOfMenu - 1) * n), 1, 2);
        // line 16
        _u8g2.setDrawColor(2);
        _u8g2.drawLine(125, 0, 125, 63);
        // rect 9
        _u8g2.drawFrame(4, 22, 20, 20);
        _u8g2.drawXBMP(4, 22,20, 20, MenuAllArray[n]);
    }
};
