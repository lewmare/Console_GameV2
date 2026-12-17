#include "Setting.h"

#include <Preferences.h>

#include "Game/JetVector.h"

namespace Setting
{
namespace
{
constexpr uint8_t DefaultVolume = 100;
constexpr uint8_t DefaultBrightness = 100;
constexpr uint8_t DefaultDifficulty = 1;
constexpr uint8_t SettingStepPercent = 5;

uint8_t volumePercent = DefaultVolume;
uint8_t brightnessPercent = DefaultBrightness;
uint8_t difficultyLevel = DefaultDifficulty;
bool isEditing = false;
bool editorNeedsRedraw = false;
bool settingValueChanged = false;
int editEncoderPosition = 0;

uint8_t loadPercent(Preferences &preferences, const char *key,
                    uint8_t defaultValue)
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
    JetVectorGame::configuredDifficulty = difficultyLevel;
}

void drawEditor()
{
    char value[12];
    switch (Setting_activePage)
    {
    case Setting_Page::Volume:
        snprintf(value, sizeof(value), "%u%%",
                 static_cast<unsigned int>(volumePercent));
        break;
    case Setting_Page::Brightness:
        snprintf(value, sizeof(value), "%u%%",
                 static_cast<unsigned int>(brightnessPercent));
        break;
    case Setting_Page::Difficulty:
        snprintf(value, sizeof(value), "Level %u",
                 static_cast<unsigned int>(difficultyLevel));
        break;
    }

    oled.DrawSettingEditor(listSetting[Setting_Indeksmenu], value);
}

bool persistCurrentSetting()
{
    if (!settingValueChanged)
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
        if (adjustedValue > JetVectorGame::MaxJetDifficulty)
            adjustedValue = JetVectorGame::MaxJetDifficulty;
        if (adjustedValue == difficultyLevel)
            return false;
        difficultyLevel = static_cast<uint8_t>(adjustedValue);
        JetVectorGame::configuredDifficulty = difficultyLevel;
        return true;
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

    Preferences preferences;
    if (!preferences.begin("settings", false))
    {
        Serial.println("[Setting] Could not open NVS; using defaults");
        applySettings();
        return;
    }

    volumePercent = loadPercent(preferences, "volume", DefaultVolume);
    brightnessPercent =
        loadPercent(preferences, "brightness", DefaultBrightness);
    const uint8_t storedDifficulty =
        preferences.getUChar("difficulty", DefaultDifficulty);
    if (storedDifficulty < 1 ||
        storedDifficulty > JetVectorGame::MaxJetDifficulty)
    {
        Serial.println("[Setting] Invalid difficulty; using default");
    }
    else
    {
        difficultyLevel = storedDifficulty;
    }
    preferences.end();

    applySettings();
}

void handleShortPress(int &encoderOrigin)
{
    InputManager::buttonEvents.shortPress = false;

    if (isEditing)
    {
        persistCurrentSetting();
        isEditing = false;
        editorNeedsRedraw = false;
        Setting_PrevIndeksmenu = 255;
        encoderOrigin = getEncoderPos();
        buzzer.playOnceTone(NOTE_G7, 70);
        return;
    }

    Setting_Indeksmenu =
        getNavPos_BasedOnEncoder(getEncoderPos(), encoderOrigin,
                                 numOfListSetting);
    Setting_activePage =
        static_cast<Setting_Page>(Setting_Indeksmenu);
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
        getNavPos_BasedOnEncoder(getEncoderPos(), encoderOrigin,
                                 numOfListSetting);
    if (Setting_PrevIndeksmenu == Setting_Indeksmenu)
        return;

    const uint8_t previousIndex =
        (Setting_Indeksmenu + numOfListSetting - 1) % numOfListSetting;
    const uint8_t nextIndex =
        (Setting_Indeksmenu + 1) % numOfListSetting;
    oled.DrawIconMenu(listSetting[Setting_Indeksmenu],
                      listSetting[previousIndex],
                      listSetting[nextIndex],
                      Setting_Indeksmenu,
                      numOfListSetting,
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
} // namespace Setting
