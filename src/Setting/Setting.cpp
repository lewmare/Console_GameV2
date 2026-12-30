#include "Setting.h"

#include <Preferences.h>

#include "Game/GameSettings.h"
#include "Game/JetVector.h"
#include "IR/IR_Clone.h"

namespace Setting
{
    namespace
    {
        constexpr uint8_t DefaultVolume = 100;
        constexpr uint8_t DefaultBrightness = 100;
        constexpr uint8_t DefaultDifficulty = 1;
        constexpr uint8_t DefaultDistanceAlertCm = 10;
        constexpr int8_t DefaultDistanceOffsetCm = 0;
        constexpr uint8_t DefaultTimeoutOption = 2;
        constexpr bool DefaultDisplayInverted = false;
        constexpr uint8_t SettingStepPercent = 5;
        constexpr uint8_t DistanceAlertStepCm = 5;
        constexpr uint8_t MinDistanceAlertCm = 5;
        constexpr uint8_t MaxDistanceAlertCm = 200;
        constexpr int8_t MaxDistanceOffsetCm = 10;
        constexpr uint32_t TimeoutOptionsMs[] = {0, 30000, 60000, 120000};
        constexpr uint8_t TimeoutOptionCount =
            sizeof(TimeoutOptionsMs) / sizeof(TimeoutOptionsMs[0]);

        uint8_t volumePercent = DefaultVolume;
        uint8_t brightnessPercent = DefaultBrightness;
        uint8_t difficultyLevel = DefaultDifficulty;
        uint8_t distanceAlertCm = DefaultDistanceAlertCm;
        int8_t distanceOffsetCm = DefaultDistanceOffsetCm;
        uint8_t timeoutOption = DefaultTimeoutOption;
        bool displayInverted = DefaultDisplayInverted;
        bool isEditing = false;
        bool editorNeedsRedraw = false;
        bool settingValueChanged = false;
        int editEncoderPosition = 0;

        uint8_t loadPercent(Preferences &preferences, const char *key, uint8_t defaultValue)
        {
            const uint8_t storedValue = preferences.getUChar(key, defaultValue);
            if (storedValue > 100 || storedValue % SettingStepPercent != 0)
            {
                Serial.printf("[Setting] Invalid %s value; using default\n", key);
                return defaultValue;
            }
            return storedValue;
        }

        void applySettings()
        {
            buzzer.setVolume(volumePercent);
            oled.setBrightness(brightnessPercent);
            oled.setInverted(displayInverted);
            GameSettings::difficultyLevel = difficultyLevel;
        }

        void drawEditor()
        {
            char value[12];
            switch (Setting_activePage)
            {
            case Setting_Page::Volume:
                snprintf(value, sizeof(value), "%u%%", static_cast<unsigned int>(volumePercent));
                break;
            case Setting_Page::Brightness:
                snprintf(value, sizeof(value), "%u%%",
                         static_cast<unsigned int>(brightnessPercent));
                break;
            case Setting_Page::Difficulty:
                snprintf(value, sizeof(value), "Level %u",
                         static_cast<unsigned int>(difficultyLevel));
                break;
            case Setting_Page::DistanceAlert:
                snprintf(value, sizeof(value), "%u cm", static_cast<unsigned int>(distanceAlertCm));
                break;
            case Setting_Page::DistanceOffset:
                snprintf(value, sizeof(value), "%+d cm", static_cast<int>(distanceOffsetCm));
                break;
            case Setting_Page::ScreenTimeout:
                if (TimeoutOptionsMs[timeoutOption] == 0)
                    strlcpy(value, "Off", sizeof(value));
                else
                    snprintf(value, sizeof(value), "%u sec",
                             static_cast<unsigned int>(TimeoutOptionsMs[timeoutOption] / 1000));
                break;
            case Setting_Page::DisplayTheme:
                strlcpy(value, displayInverted ? "Inverted" : "Normal", sizeof(value));
                break;
            case Setting_Page::ResetDefaults:
                strlcpy(value, "Confirm?", sizeof(value));
                break;
            }

            const char *hint = Setting_activePage == Setting_Page::ResetDefaults
                                   ? "Press again: reset"
                                   : "Rotary: adjust  Press: save";
            oled.DrawSettingEditor(listSetting[Setting_Indeksmenu], value, hint);
        }

        bool persistCurrentSetting()
        {
            if (!settingValueChanged)
                return true;
            if (Setting_activePage == Setting_Page::ResetDefaults)
                return true;

            Preferences preferences;
            if (!preferences.begin("settings", false))
            {
                Serial.println("[Setting] Could not open NVS; setting is not saved");
                return false;
            }

            size_t written = 0;
            const char *key = "";
            switch (Setting_activePage)
            {
            case Setting_Page::Volume:
                key = "volume";
                written = preferences.putUChar(key, volumePercent);
                break;
            case Setting_Page::Brightness:
                key = "brightness";
                written = preferences.putUChar(key, brightnessPercent);
                break;
            case Setting_Page::Difficulty:
                key = "difficulty";
                written = preferences.putUChar(key, difficultyLevel);
                break;
            case Setting_Page::DistanceAlert:
                key = "distanceAlert";
                written = preferences.putUChar(key, distanceAlertCm);
                break;
            case Setting_Page::DistanceOffset:
                key = "distanceOffset";
                written = preferences.putChar(key, distanceOffsetCm);
                break;
            case Setting_Page::ScreenTimeout:
                key = "screenTimeout";
                written = preferences.putUChar(key, timeoutOption);
                break;
            case Setting_Page::DisplayTheme:
                key = "displayTheme";
                written = preferences.putUChar(key, displayInverted ? 1 : 0);
                break;
            }

            preferences.end();
            if (written != sizeof(uint8_t))
            {
                Serial.printf("[Setting] Failed to save %s\n", key);
                return false;
            }

            settingValueChanged = false;
            return true;
        }

        bool resetSettingsToDefaults()
        {
            volumePercent = DefaultVolume;
            brightnessPercent = DefaultBrightness;
            difficultyLevel = DefaultDifficulty;
            distanceAlertCm = DefaultDistanceAlertCm;
            distanceOffsetCm = DefaultDistanceOffsetCm;
            timeoutOption = DefaultTimeoutOption;
            displayInverted = DefaultDisplayInverted;
            applySettings();

            bool settingsSaved = false;
            Preferences preferences;
            if (!preferences.begin("settings", false))
            {
                Serial.println("[Setting] Could not open NVS; defaults are not saved");
            }
            else
            {
                settingsSaved = true;
                settingsSaved &= preferences.putUChar("volume", volumePercent) == sizeof(uint8_t);
                settingsSaved &=
                    preferences.putUChar("brightness", brightnessPercent) == sizeof(uint8_t);
                settingsSaved &=
                    preferences.putUChar("difficulty", difficultyLevel) == sizeof(uint8_t);
                settingsSaved &=
                    preferences.putUChar("distanceAlert", distanceAlertCm) == sizeof(uint8_t);
                settingsSaved &=
                    preferences.putChar("distanceOffset", distanceOffsetCm) == sizeof(int8_t);
                settingsSaved &=
                    preferences.putUChar("screenTimeout", timeoutOption) == sizeof(uint8_t);
                settingsSaved &= preferences.putUChar("displayTheme", displayInverted ? 1 : 0) ==
                                 sizeof(uint8_t);
                preferences.end();

                if (!settingsSaved)
                    Serial.println("[Setting] Failed to save all default settings");
            }

            const bool irProfilesCleared = IRClone::manager.clearProfiles();
            return settingsSaved && irProfilesCleared;
        }

        bool adjustSetting(int encoderDelta)
        {
            int adjustedValue = 0;
            switch (Setting_activePage)
            {
            case Setting_Page::Volume:
                adjustedValue = volumePercent + encoderDelta * SettingStepPercent;
                if (adjustedValue < 0)
                    adjustedValue = 0;
                if (adjustedValue > 100)
                    adjustedValue = 100;
                if (adjustedValue == volumePercent)
                    return false;
                volumePercent = static_cast<uint8_t>(adjustedValue);
                buzzer.setVolume(volumePercent);
                return true;

            case Setting_Page::Brightness:
                adjustedValue = brightnessPercent + encoderDelta * SettingStepPercent;
                if (adjustedValue < 0)
                    adjustedValue = 0;
                if (adjustedValue > 100)
                    adjustedValue = 100;
                if (adjustedValue == brightnessPercent)
                    return false;
                brightnessPercent = static_cast<uint8_t>(adjustedValue);
                oled.setBrightness(brightnessPercent);
                return true;

            case Setting_Page::Difficulty:
                adjustedValue = difficultyLevel + encoderDelta;
                if (adjustedValue < 1)
                    adjustedValue = 1;
                if (adjustedValue > GameSettings::MaxDifficultyLevel)
                    adjustedValue = GameSettings::MaxDifficultyLevel;
                if (adjustedValue == difficultyLevel)
                    return false;
                difficultyLevel = static_cast<uint8_t>(adjustedValue);
                GameSettings::difficultyLevel = difficultyLevel;
                return true;

            case Setting_Page::DistanceAlert:
                adjustedValue = distanceAlertCm + encoderDelta * DistanceAlertStepCm;
                if (adjustedValue < MinDistanceAlertCm)
                    adjustedValue = MinDistanceAlertCm;
                if (adjustedValue > MaxDistanceAlertCm)
                    adjustedValue = MaxDistanceAlertCm;
                if (adjustedValue == distanceAlertCm)
                    return false;
                distanceAlertCm = static_cast<uint8_t>(adjustedValue);
                return true;

            case Setting_Page::DistanceOffset:
                adjustedValue = distanceOffsetCm + encoderDelta;
                if (adjustedValue < -MaxDistanceOffsetCm)
                    adjustedValue = -MaxDistanceOffsetCm;
                if (adjustedValue > MaxDistanceOffsetCm)
                    adjustedValue = MaxDistanceOffsetCm;
                if (adjustedValue == distanceOffsetCm)
                    return false;
                distanceOffsetCm = static_cast<int8_t>(adjustedValue);
                return true;

            case Setting_Page::ScreenTimeout:
                adjustedValue = timeoutOption + encoderDelta;
                if (adjustedValue < 0)
                    adjustedValue = 0;
                if (adjustedValue >= TimeoutOptionCount)
                    adjustedValue = TimeoutOptionCount - 1;
                if (adjustedValue == timeoutOption)
                    return false;
                timeoutOption = static_cast<uint8_t>(adjustedValue);
                return true;

            case Setting_Page::DisplayTheme:
                if ((encoderDelta & 1) == 0)
                    return false;
                displayInverted = !displayInverted;
                oled.setInverted(displayInverted);
                return true;

            case Setting_Page::ResetDefaults:
                return false;
            }

            return false;
        }
    } // namespace

    uint8_t Setting_PrevIndeksmenu = 255;
    uint8_t Setting_Indeksmenu = 255;
    Setting_Page Setting_activePage = Setting_Page::Volume;

    void begin()
    {
        volumePercent = DefaultVolume;
        brightnessPercent = DefaultBrightness;
        difficultyLevel = DefaultDifficulty;
        distanceAlertCm = DefaultDistanceAlertCm;
        distanceOffsetCm = DefaultDistanceOffsetCm;
        timeoutOption = DefaultTimeoutOption;
        displayInverted = DefaultDisplayInverted;

        Preferences preferences;
        if (!preferences.begin("settings", false))
        {
            Serial.println("[Setting] Could not open NVS; using defaults");
            applySettings();
            return;
        }

        volumePercent = loadPercent(preferences, "volume", DefaultVolume);
        brightnessPercent = loadPercent(preferences, "brightness", DefaultBrightness);
        const uint8_t storedDifficulty = preferences.getUChar("difficulty", DefaultDifficulty);
        if (storedDifficulty < 1 || storedDifficulty > GameSettings::MaxDifficultyLevel)
        {
            Serial.println("[Setting] Invalid difficulty; using default");
        }
        else
        {
            difficultyLevel = storedDifficulty;
        }
        const uint8_t storedDistanceAlert =
            preferences.getUChar("distanceAlert", DefaultDistanceAlertCm);
        if (storedDistanceAlert < MinDistanceAlertCm || storedDistanceAlert > MaxDistanceAlertCm ||
            storedDistanceAlert % DistanceAlertStepCm != 0)
        {
            Serial.println("[Setting] Invalid distance alert; using default");
        }
        else
        {
            distanceAlertCm = storedDistanceAlert;
        }

        const int8_t storedDistanceOffset =
            preferences.getChar("distanceOffset", DefaultDistanceOffsetCm);
        if (storedDistanceOffset < -MaxDistanceOffsetCm ||
            storedDistanceOffset > MaxDistanceOffsetCm)
        {
            Serial.println("[Setting] Invalid distance offset; using default");
        }
        else
        {
            distanceOffsetCm = storedDistanceOffset;
        }

        const uint8_t storedTimeoutOption =
            preferences.getUChar("screenTimeout", DefaultTimeoutOption);
        if (storedTimeoutOption >= TimeoutOptionCount)
        {
            Serial.println("[Setting] Invalid screen timeout; using default");
        }
        else
        {
            timeoutOption = storedTimeoutOption;
        }
        const uint8_t storedDisplayTheme =
            preferences.getUChar("displayTheme", DefaultDisplayInverted ? 1 : 0);
        if (storedDisplayTheme > 1)
        {
            Serial.println("[Setting] Invalid display theme; using default");
        }
        else
        {
            displayInverted = storedDisplayTheme != 0;
        }
        preferences.end();

        applySettings();
    }

    void handleShortPress(int &encoderOrigin)
    {
        InputManager::consumeShortPress();

        if (isEditing)
        {
            if (Setting_activePage == Setting_Page::ResetDefaults)
            {
                const bool saved = resetSettingsToDefaults();
                isEditing = false;
                editorNeedsRedraw = false;
                settingValueChanged = false;
                Setting_PrevIndeksmenu = 255;
                encoderOrigin = getEncoderPos();
                buzzer.playOnceTone(saved ? NOTE_G7 : NOTE_C5, 100);
                return;
            }

            const bool saved = persistCurrentSetting();
            isEditing = false;
            editorNeedsRedraw = false;
            Setting_PrevIndeksmenu = 255;
            encoderOrigin = getEncoderPos();
            buzzer.playOnceTone(saved ? NOTE_G7 : NOTE_C5, 100);
            return;
        }

        Setting_Indeksmenu =
            getNavPos_BasedOnEncoder(getEncoderPos(), encoderOrigin, numOfListSetting);
        Setting_activePage = static_cast<Setting_Page>(Setting_Indeksmenu);
        isEditing = true;
        editorNeedsRedraw = true;
        settingValueChanged = false;
        editEncoderPosition = getEncoderPos();
        encoderOrigin = editEncoderPosition;
        buzzer.playOnceTone(NOTE_G7, 70);
    }

    void LaunchSetting(int encoderOrigin)
    {
        if (isEditing)
        {
            const int currentPosition = getEncoderPos();
            const int encoderDelta = currentPosition - editEncoderPosition;
            if (encoderDelta != 0)
            {
                editEncoderPosition = currentPosition;
                if (adjustSetting(encoderDelta))
                {
                    settingValueChanged = true;
                    editorNeedsRedraw = true;
                }
            }

            if (editorNeedsRedraw)
            {
                drawEditor();
                editorNeedsRedraw = false;
            }
            return;
        }

        Setting_Indeksmenu =
            getNavPos_BasedOnEncoder(getEncoderPos(), encoderOrigin, numOfListSetting);
        if (Setting_PrevIndeksmenu == Setting_Indeksmenu)
            return;

        const uint8_t previousIndex =
            (Setting_Indeksmenu + numOfListSetting - 1) % numOfListSetting;
        const uint8_t nextIndex = (Setting_Indeksmenu + 1) % numOfListSetting;
        oled.DrawIconMenu(listSetting[Setting_Indeksmenu], listSetting[previousIndex],
                          listSetting[nextIndex], Setting_Indeksmenu, numOfListSetting,
                          SettingIconArray);
        Setting_PrevIndeksmenu = Setting_Indeksmenu;
        buzzer.playOnceTone(NOTE_A6, 15);
    }

    void exit()
    {
        if (isEditing)
            persistCurrentSetting();

        isEditing = false;
        editorNeedsRedraw = false;
        settingValueChanged = false;
        Setting_PrevIndeksmenu = 255;
        Setting_Indeksmenu = 255;
        Setting_activePage = Setting_Page::Volume;
    }

    uint8_t distanceAlertThresholdCm()
    {
        return distanceAlertCm;
    }

    int8_t distanceCalibrationOffsetCm()
    {
        return distanceOffsetCm;
    }

    uint32_t displayTimeoutMs()
    {
        return TimeoutOptionsMs[timeoutOption];
    }
} // namespace Setting
