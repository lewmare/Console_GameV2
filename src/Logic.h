#ifndef LOGIC_H
#define LOGIC_H

#include "Runtime.h"

#include "Battery.h"
#include "Wifi/WifiScan.h"
#include "IR/IR_Clone.h"
#include "DistanceMeasure/Distance.h"
#include "Game/JetVector.h"
#include "Game/Pong.h"
#include "Game/Snake.h"
#include "Game/Tetris.h"
#include "Setting/Setting.h"
#include "Bluetooth/BluetoothMenu.h"
#include "Wifi/OtaUpdate.h"

namespace ConsoleLogicDetail
{
    enum class Page
    {
        Menu,
        WifiScan,
        IrClone,
        Distance,
        Settings,
        GameMenu,
        JetVector,
        Snake,
        Tetris,
        Pong,
        GameScores,
        BluetoothControl,
        Diagnostics,
        OtaUpdate
    };

    extern Page activePage;
    extern uint8_t selectedMenuIndex;
    extern uint8_t previousMenuIndex;
    extern int encoderOrigin;

    inline uint8_t &lastRenderedGameScoreCategory()
    {
        static uint8_t index = 255;
        return index;
    }

    inline uint8_t &lastRenderedDiagnosticPage()
    {
        static uint8_t page = 255;
        return page;
    }

    inline uint8_t &gameMenuSelectedIndex()
    {
        static uint8_t index = 0;
        return index;
    }

    inline uint8_t &gameMenuPreviousIndex()
    {
        static uint8_t index = 255;
        return index;
    }

    inline void drawGameMenu()
    {
        constexpr const char *items[] = {"JetVector", "Snake", "Tetris", "Ping Pong", "Score"};
        constexpr uint8_t itemCount = sizeof(items) / sizeof(items[0]);
        const uint8_t selectedIndex = gameMenuSelectedIndex() % itemCount;
        const uint8_t previousIndex = (selectedIndex + itemCount - 1) % itemCount;
        const uint8_t nextIndex = (selectedIndex + 1) % itemCount;
        oled.DrawMenu(items[selectedIndex], items[previousIndex], items[nextIndex], selectedIndex,
                      itemCount);
    }

    inline void updateGameMenu()
    {
        getEncoderDirection();
        constexpr uint8_t itemCount = 5;
        const uint8_t selectedIndex =
            getNavPos_BasedOnEncoder(getEncoderPos(), encoderOrigin, itemCount);
        if (selectedIndex == gameMenuPreviousIndex())
            return;

        gameMenuSelectedIndex() = selectedIndex;
        gameMenuPreviousIndex() = selectedIndex;
        drawGameMenu();
    }

    inline void returnToGameMenu()
    {
        activePage = Page::GameMenu;
        encoderOrigin = getEncoderPos() - gameMenuSelectedIndex();
        gameMenuPreviousIndex() = 255;
        buzzer.playOnceTone(NOTE_E6, 100);
        updateGameMenu();
    }

    inline void handleGameMenuShortPress()
    {
        InputManager::consumeShortPress();
        switch (gameMenuSelectedIndex())
        {
        case 0:
        {
            activePage = Page::JetVector;
            JetVectorGame::initialize();
            encoderOrigin = getEncoderPos();
            getEncoderDirection();
            return;
        }
        case 1:
        {
            activePage = Page::Snake;
            SnakeGame::initialize();
            encoderOrigin = getEncoderPos();
            getEncoderDirection();
            return;
        }
        case 2:
        {
            activePage = Page::Tetris;
            TetrisGame::initialize();
            encoderOrigin = getEncoderPos();
            getEncoderDirection();
            return;
        }
        case 3:
        {
            activePage = Page::Pong;
            PongGame::initialize();
            encoderOrigin = getEncoderPos();
            getEncoderDirection();
            return;
        }
        default:
            activePage = Page::GameScores;
            encoderOrigin = getEncoderPos();
            lastRenderedGameScoreCategory() = 255;
            return;
        }
    }

    inline void updateGameScores()
    {
        constexpr uint8_t categoryCount = 2;
        const uint8_t category =
            getNavPos_BasedOnEncoder(getEncoderPos(), encoderOrigin, categoryCount);
        if (lastRenderedGameScoreCategory() == category)
            return;

        uint32_t scores[SnakeGame::MaxHighScores] = {};
        uint8_t scoreCount = 0;
        const char *title = nullptr;
        if (category == 0)
        {
            title = "JetVector Scores";
            scoreCount = JetVectorGame::getHighScoreCount();
            for (uint8_t i = 0; i < scoreCount; ++i)
                scores[i] = JetVectorGame::getHighScore(i);
        }
        else
        {
            title = "Snake Scores";
            scoreCount = SnakeGame::getHighScoreCount();
            for (uint8_t i = 0; i < scoreCount; ++i)
                scores[i] = SnakeGame::getHighScore(i);
        }

        oled.DrawGameScores(title, scores, scoreCount);
        lastRenderedGameScoreCategory() = category;
    }

    inline bool &diagnosticBuzzerTested()
    {
        static bool tested = false;
        return tested;
    }

    inline void updateDiagnostics()
    {
        constexpr uint8_t diagnosticPageCount = 3;
        const uint8_t selectedPage =
            getNavPos_BasedOnEncoder(getEncoderPos(), encoderOrigin, diagnosticPageCount);
        if (lastRenderedDiagnosticPage() == selectedPage)
            return;

        char line1[24];
        char line2[24];
        char line3[24];
        switch (selectedPage)
        {
        case 0:
        {
            snprintf(line1, sizeof(line1), "Battery: %u%%",
                     static_cast<unsigned int>(readBattery()));
            snprintf(line2, sizeof(line2), "Free heap: %lu KB",
                     static_cast<unsigned long>(ESP.getFreeHeap() / 1024));
            strlcpy(line3, WiFi.status() == WL_CONNECTED ? "WiFi: connected" : "WiFi: offline",
                    sizeof(line3));
            oled.DrawMessagePage("Device Status", line1, line2, line3);
            break;
        }
        case 1:
        {
            float distanceCm = 0.0f;
            if (DistanceMeasure::readDistanceCm(distanceCm))
                snprintf(line1, sizeof(line1), "Sensor: %.1f cm", distanceCm);
            else
                strlcpy(line1, "Sensor: no echo", sizeof(line1));
            strlcpy(line2, "Ultrasonic check", sizeof(line2));
            strlcpy(line3, "Rotary: next test", sizeof(line3));
            oled.DrawMessagePage("Sensor Test", line1, line2, line3);
            break;
        }
        default:
        {
            strlcpy(line1,
                    InputManagerDetail::rotaryEncoder.initialized ? "Rotary: ready"
                                                                  : "Rotary: not ready",
                    sizeof(line1));
            strlcpy(line2,
                    InputManagerDetail::primaryButton.isInitialized() ? "Button: ready"
                                                                      : "Button: not ready",
                    sizeof(line2));
            strlcpy(line3, diagnosticBuzzerTested() ? "Buzzer: tested" : "Press: test buzzer",
                    sizeof(line3));
            oled.DrawMessagePage("Input Test", line1, line2, line3);
            break;
        }
        }
        lastRenderedDiagnosticPage() = selectedPage;
    }

    inline void returnToMenu()
    {
        if (activePage == Page::WifiScan)
            WifiScanner::reset();
        else if (activePage == Page::IrClone)
            IRClone::exit();
        else if (activePage == Page::Settings)
            Setting::exit();
        else if (activePage == Page::BluetoothControl)
            BluetoothMenu::exit();
        else if (activePage == Page::OtaUpdate)
            OtaUpdate::exit();
        buzzer.playOnceTone(NOTE_E6, 100);
        activePage = Page::Menu;
        encoderOrigin = getEncoderPos() - selectedMenuIndex;
        previousMenuIndex = selectedMenuIndex;
        oled.DrawMainMenu(selectedMenuIndex);
    }

    inline void handleButtonShortPress()
    {
        if (activePage == Page::Diagnostics)
        {
            InputManager::consumeShortPress();
            diagnosticBuzzerTested() = true;
            lastRenderedDiagnosticPage() = 255;
            buzzer.playOnceTone(NOTE_G7, 100);
            return;
        }

        if (activePage == Page::GameMenu)
        {
            handleGameMenuShortPress();
            return;
        }

        if (activePage == Page::Snake)
        {
            SnakeGame::handleShortPress();
            return;
        }

        if (activePage == Page::Tetris)
        {
            TetrisGame::handleShortPress();
            return;
        }

        if (activePage == Page::Pong)
        {
            PongGame::handleShortPress();
            return;
        }

        if (activePage == Page::BluetoothControl)
        {
            BluetoothMenu::handleShortPress(encoderOrigin);
            return;
        }

        if (activePage == Page::IrClone)
        {
            IRClone::handleShortPress(encoderOrigin);
            return;
        }

        if (activePage == Page::Settings)
        {
            Setting::handleShortPress(encoderOrigin);
            return;
        }

        if (activePage != Page::Menu)
            return;

        buzzer.playOnceTone(NOTE_G7, 70);
        encoderOrigin = getEncoderPos();

        switch (selectedMenuIndex)
        {
        case 0:
            activePage = Page::WifiScan;
            break;
        case 1:
            activePage = Page::IrClone;
            IRClone::enter();
            break;
        case 2:
            activePage = Page::Distance;
            break;
        case 3:
            activePage = Page::Settings;
            break;
        case 4:
            activePage = Page::GameMenu;
            gameMenuSelectedIndex() = 0;
            gameMenuPreviousIndex() = 255;
            break;
        case 5:
            activePage = Page::BluetoothControl;
            BluetoothMenu::enter();
            break;
        case 6:
            activePage = Page::Diagnostics;
            lastRenderedDiagnosticPage() = 255;
            diagnosticBuzzerTested() = false;
            break;
        case 7:
            activePage = Page::OtaUpdate;
            OtaUpdate::begin();
            break;
        default:
            break;
        }
    }

    inline void handleButtonLongPress()
    {
        if (!InputManager::consumeLongPress())
            return;

        if (activePage == Page::Menu)
            return;

        if (activePage == Page::IrClone && IRClone::handleProfileLongPress(encoderOrigin))
            return;

        if (activePage == Page::JetVector || activePage == Page::Snake ||
            activePage == Page::Tetris || activePage == Page::Pong)
        {
            resetEncoderPos();
            returnToGameMenu();
            return;
        }

        if (activePage == Page::GameScores)
        {
            returnToGameMenu();
            return;
        }

        resetEncoderPos();
        returnToMenu();
    }

    inline void updateMenu()
    {
        getEncoderDirection();
        selectedMenuIndex = getNavPos_BasedOnEncoder(getEncoderPos(), encoderOrigin, numOfMenu);
        if (selectedMenuIndex == previousMenuIndex)
            return;

        previousMenuIndex = selectedMenuIndex;
        buzzer.playOnceTone(NOTE_A6, 15);
        oled.DrawMainMenu(selectedMenuIndex);
    }

    inline void refreshBatteryState()
    {
        static uint32_t lastBatteryRefresh = millis();
        static uint32_t lastLowBatteryWarningAt = 0;
        const uint32_t now = millis();
        constexpr uint32_t batteryRefreshInterval = 5000;

        if (now - lastBatteryRefresh >= batteryRefreshInterval)
        {
            lastBatteryRefresh = now;
            oled.setBatteryPercentage(readBattery());
            if (activePage == Page::Menu)
                oled.DrawMainMenu(selectedMenuIndex);
        }

        if (oled.getBatteryPercentage() <= LOW_BATTERY_WARNING_PERCENT &&
            (lastLowBatteryWarningAt == 0 || now - lastLowBatteryWarningAt >= 60000) &&
            !buzzer.isPlaying())
        {
            buzzer.playOnceTone(NOTE_C5, 120);
            lastLowBatteryWarningAt = now;
        }
    }

    inline void ConsoleLogic()
    {
        static bool activityTrackingInitialized = false;
        static bool screenSleeping = false;
        static uint32_t lastUserActivityAt = 0;
        static int lastActivityEncoderPosition = 0;

        if (!activityTrackingInitialized)
        {
            lastUserActivityAt = millis();
            lastActivityEncoderPosition = getEncoderPos();
            activityTrackingInitialized = true;
        }

        if (activePage == Page::Menu)
            updateMenu();
        else if (activePage == Page::GameMenu)
            updateGameMenu();

        ButtonUpdate(PIN_BUTTON_1);

        const uint32_t now = millis();
        const int encoderPosition = getEncoderPos();
        const bool inputActivity =
            encoderPosition != lastActivityEncoderPosition || InputManager::buttonEvents.pressed ||
            InputManager::buttonEvents.shortPress || InputManager::buttonEvents.longPress;
        lastActivityEncoderPosition = encoderPosition;

        if (screenSleeping)
        {
            if (inputActivity)
            {
                if (InputManager::buttonEvents.pressed)
                    InputManagerDetail::primaryButton.suppressEventsUntilRelease();
                oled.setPowerSave(false);
                screenSleeping = false;
                lastUserActivityAt = now;
                InputManager::buttonEvents = {};
                getEncoderDirection();
            }
            refreshBatteryState();
            return;
        }

        if (inputActivity)
            lastUserActivityAt = now;

        if (InputManager::buttonEvents.shortPress)
            handleButtonShortPress();

        if (InputManager::buttonEvents.longPress)
            handleButtonLongPress();

        switch (activePage)
        {
        case Page::Menu:
            break;
        case Page::WifiScan:
            WifiScanner::update();
            WifiScanner::drawPage(encoderOrigin);
            break;
        case Page::IrClone:
            IRClone::update(encoderOrigin);
            break;
        case Page::Distance:
            DistanceMeasure::updateDisplay();
            break;
        case Page::Settings:
        {
            Setting::LaunchSetting(encoderOrigin);
            break;
        }
        case Page::GameMenu:
            updateGameMenu();
            break;
        case Page::JetVector:
            JetVectorGame::update();
            break;
        case Page::Snake:
            SnakeGame::update();
            break;
        case Page::Tetris:
            TetrisGame::update();
            break;
        case Page::Pong:
            PongGame::update();
            break;
        case Page::BluetoothControl:
            BluetoothMenu::update(encoderOrigin);
            break;
        case Page::GameScores:
            updateGameScores();
            break;
        case Page::Diagnostics:
            updateDiagnostics();
            break;
        case Page::OtaUpdate:
            OtaUpdate::update();
            break;
        }

        refreshBatteryState();

        const uint32_t displayTimeout = Setting::displayTimeoutMs();
        if (activePage != Page::OtaUpdate && displayTimeout != 0 &&
            now - lastUserActivityAt >= displayTimeout)
        {
            oled.setPowerSave(true);
            screenSleeping = true;
        }
    }
} // namespace ConsoleLogicDetail

inline void ConsoleLogic()
{
    ConsoleLogicDetail::ConsoleLogic();
}

#endif
