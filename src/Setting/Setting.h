#ifndef SETTING_H
#define SETTING_H

#include "Runtime.h"

namespace Setting
{
    constexpr const char *listSetting[] = {"Volume",         "Brightness",      "Difficulty",
                                           "Distance alert", "Distance offset", "Screen timeout",
                                           "Display theme",  "Reset defaults"};

    const uint8_t numOfListSetting = sizeof(listSetting) / sizeof(listSetting[0]);

    enum class Setting_Page
    {
        Volume,
        Brightness,
        Difficulty,
        DistanceAlert,
        DistanceOffset,
        ScreenTimeout,
        DisplayTheme,
        ResetDefaults
    };

    extern uint8_t Setting_PrevIndeksmenu;
    extern uint8_t Setting_Indeksmenu;
    extern Setting_Page Setting_activePage;

    void begin();
    void handleShortPress(int &encoderOrigin);
    void LaunchSetting(int encoderOrigin);
    void exit();
    uint8_t distanceAlertThresholdCm();
    int8_t distanceCalibrationOffsetCm();
    uint32_t displayTimeoutMs();
} // namespace Setting

#endif