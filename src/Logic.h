#ifndef LOGIC_H
#define LOGIC_H

#include "Runtime.h"
#include "Battery.h"
#include "Wifi/WifiScan.h"
#include "IR/IR_Clone.h"
#include "DistanceMeasure/Distance.h"
#include "Game/JetVector.h"
#include "Setting/Setting.h"
#include "Bluetooth/BluetoothScan.h"

namespace ConsoleLogicDetail
{
    enum class Page
    {
        Menu,
        WifiScan,
        IrClone,
        Distance,
        Settings,
        JetVector,
        BluetoothScan
    };

    extern Page activePage;
    extern uint8_t selectedMenuIndex;
    extern uint8_t previousMenuIndex;
    extern int encoderOrigin;

    inline void returnToMenu()
    {
        if (activePage == Page::WifiScan)
            WifiScanner::reset();
        else if (activePage == Page::IrClone)
            IRClone::exit();
        else if (activePage == Page::Settings)
            Setting::exit();
        else if (activePage == Page::BluetoothScan)
            BluetoothScanner::reset();
        buzzer.playOnceTone(NOTE_E6, 100);
        activePage = Page::Menu;
        encoderOrigin = getEncoderPos() - selectedMenuIndex;
        previousMenuIndex = selectedMenuIndex;
        oled.ChangeState(Menu);
        oled.UpdateDisplay(selectedMenuIndex);
    }

    inline void handleButtonShortPress()
    {
        if (activePage == Page::BluetoothScan)
        {
            if (!BluetoothScanner::isScanning())
                BluetoothScanner::startScan();
            return;
        }

        if (activePage == Page::IrClone)
        {
            IRClone::handleShortPress();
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
            activePage = Page::JetVector;
            JetVectorGame::initialize();
            getEncoderDirection();
            break;
        case 5:
            activePage = Page::BluetoothScan;
            BluetoothScanner::enter();
            break;
        default:
            break;
        }
    }

    inline void handleButtonLongPress()
    {
        if (activePage == Page::Menu)
            return;

        resetEncoderPos();
        returnToMenu();
    }

    inline void updateMenu()
    {
        getEncoderDirection();
        selectedMenuIndex =
            getNavPos_BasedOnEncoder(getEncoderPos(), encoderOrigin, numOfMenu);
        if (selectedMenuIndex == previousMenuIndex)
            return;

        previousMenuIndex = selectedMenuIndex;
        buzzer.playOnceTone(NOTE_A6, 15);
        oled.UpdateDisplay(selectedMenuIndex);
    }

    inline void refreshMenuBattery()
    {
        static uint32_t lastBatteryRefresh = millis();
        const uint32_t now = millis();
        constexpr uint32_t batteryRefreshInterval = 2000;

        if (activePage != Page::Menu ||
            now - lastBatteryRefresh < batteryRefreshInterval)
            return;

        lastBatteryRefresh = now;
        oled.setBatteryPercentage(readBattery());
        oled.UpdateDisplay(selectedMenuIndex);
    }

    inline void ConsoleLogic()
    {
        if (activePage == Page::Menu)
            updateMenu();

        ButtonUpdate(PIN_BUTTON_1);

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
        case Page::JetVector:
            JetVectorGame::update();
            break;
        case Page::BluetoothScan:
            BluetoothScanner::update();
            BluetoothScanner::drawPage(encoderOrigin);
            break;
        }

        refreshMenuBattery();
    }
}

inline void ConsoleLogic()
{
    ConsoleLogicDetail::ConsoleLogic();
}

#endif
