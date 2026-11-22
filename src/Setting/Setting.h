#ifndef SETTING_H
#define SETTING_H

#include "Runtime.h"

namespace Setting
{
    constexpr const char *listSetting[] = {
        "Volume",
        "Brightness",
        "Difficulty"};

    const uint8_t numOfListSetting = sizeof(listSetting) / sizeof(listSetting[0]);

    enum class Setting_Page
    {
        Volume,
        Brightness,
        Difficulty
    };

    extern uint8_t Setting_PrevIndeksmenu;
    extern uint8_t Setting_Indeksmenu;
    extern Setting_Page Setting_activePage;

    void begin();
    void handleShortPress(int &encoderOrigin);
    void LaunchSetting(int encoderOrigin);
    void exit();
}

#endif