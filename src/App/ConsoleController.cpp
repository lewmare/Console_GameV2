#include "App/ConsoleController.h"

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
#include "NRF24/NRF24Menu.h"
#include "Diagnostics/Diagnostics.h"
#include "Wifi/OtaUpdate.h"

namespace ConsoleController
{
    namespace
    {
        Page activePage = Page::Menu;
        uint8_t selectedMenuIndex = 0;
        uint8_t previousMenuIndex = 0;
        int encoderOrigin = 0;

        uint8_t gameMenuSelectedIndex = 0;
        uint8_t gameMenuPreviousIndex = 255;
        uint8_t lastRenderedGameScoreCategory = 255;

        void drawGameMenu()
        {
            constexpr const char *items[] = {"JetVector", "Snake", "Tetris", "Ping Pong", "Score"};
            constexpr uint8_t itemCount = sizeof(items) / sizeof(items[0]);
            const uint8_t selected = gameMenuSelectedIndex % itemCount;
            const uint8_t previous = (selected + itemCount - 1) % itemCount;
            const uint8_t next = (selected + 1) % itemCount;
            oled.DrawMenu(items[selected], items[previous], items[next], selected, itemCount);
        }

        void updateGameMenu()
        {
            getEncoderDirection();
            constexpr uint8_t itemCount = 5;
            const uint8_t selected =
                getNavPos_BasedOnEncoder(getEncoderPos(), encoderOrigin, itemCount);
            if (selected == gameMenuPreviousIndex)
                return;

            gameMenuSelectedIndex = selected;
            gameMenuPreviousIndex = selected;
            drawGameMenu();
        }

        void enterGameMenu()
        {
            activePage = Page::GameMenu;
            gameMenuSelectedIndex = 0;
            gameMenuPreviousIndex = 255;
            encoderOrigin = getEncoderPos();
            drawGameMenu();
        }

        void returnToGameMenu()
        {
            activePage = Page::GameMenu;
            encoderOrigin = getEncoderPos() - gameMenuSelectedIndex;
            gameMenuPreviousIndex = 255;
            buzzer.playOnceTone(NOTE_E6, 100);
            updateGameMenu();
        }

        void handleGameMenuShortPress()
        {
            InputManager::consumeShortPress();
            switch (gameMenuSelectedIndex)
            {
            case 0:
                activePage = Page::JetVector;
                JetVectorGame::initialize();
                encoderOrigin = getEncoderPos();
                getEncoderDirection();
                break;
            case 1:
                activePage = Page::Snake;
                SnakeGame::initialize();
                encoderOrigin = getEncoderPos();
                getEncoderDirection();
                break;
            case 2:
                activePage = Page::Tetris;
                TetrisGame::initialize();
                encoderOrigin = getEncoderPos();
                getEncoderDirection();
                break;
            case 3:
                activePage = Page::Pong;
                PongGame::initialize();
                encoderOrigin = getEncoderPos();
                getEncoderDirection();
                break;
            default:
                activePage = Page::GameScores;
                encoderOrigin = getEncoderPos();
                lastRenderedGameScoreCategory = 255;
                break;
            }
        }

        void updateGameScores()
        {
            constexpr uint8_t categoryCount = 2;
            const uint8_t category =
                getNavPos_BasedOnEncoder(getEncoderPos(), encoderOrigin, categoryCount);
            if (lastRenderedGameScoreCategory == category)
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
            lastRenderedGameScoreCategory = category;
        }

        void returnToMenu()
        {
            if (activePage == Page::WifiScan)
                WifiScanner::reset();
            else if (activePage == Page::IrClone)
                IRClone::exit();
            else if (activePage == Page::Settings)
                Setting::exit();
            else if (activePage == Page::BluetoothControl)
                BluetoothMenu::exit();
            else if (activePage == Page::NRF24Control)
                NRF24Menu::exit();
            else if (activePage == Page::Diagnostics)
                DeviceDiagnostics::exit();
            else if (activePage == Page::OtaUpdate)
                OtaUpdate::exit();

            buzzer.playOnceTone(NOTE_E6, 100);
            activePage = Page::Menu;
            encoderOrigin = getEncoderPos() - selectedMenuIndex;
            previousMenuIndex = selectedMenuIndex;
            oled.DrawMainMenu(selectedMenuIndex);
        }

        void handleButtonShortPress()
        {
            if (activePage == Page::Diagnostics)
            {
                DeviceDiagnostics::handleShortPress(encoderOrigin);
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

            if (activePage == Page::NRF24Control)
            {
                NRF24Menu::handleShortPress(encoderOrigin);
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
                enterGameMenu();
                break;
            case 5:
                activePage = Page::BluetoothControl;
                BluetoothMenu::enter();
                break;
            case 6:
                activePage = Page::NRF24Control;
                NRF24Menu::enter();
                break;
            case 7:
                activePage = Page::Diagnostics;
                DeviceDiagnostics::enter();
                break;
            case 8:
                activePage = Page::OtaUpdate;
                OtaUpdate::begin();
                break;
            default:
                break;
            }
        }

        void handleButtonLongPress()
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

        void updateMenu()
        {
            getEncoderDirection();
            selectedMenuIndex = getNavPos_BasedOnEncoder(getEncoderPos(), encoderOrigin, numOfMenu);
            if (selectedMenuIndex == previousMenuIndex)
                return;

            previousMenuIndex = selectedMenuIndex;
            buzzer.playOnceTone(NOTE_A6, 15);
            oled.DrawMainMenu(selectedMenuIndex);
        }

        void refreshBatteryState()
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
    }

    void run()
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
            Setting::LaunchSetting(encoderOrigin);
            break;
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
        case Page::NRF24Control:
            NRF24Menu::update(encoderOrigin);
            break;
        case Page::GameScores:
            updateGameScores();
            break;
        case Page::Diagnostics:
            DeviceDiagnostics::update(encoderOrigin);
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
}
