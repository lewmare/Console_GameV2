#ifndef LOGIC_H
#define LOGIC_H

#include "Runtime.h"
#include "Wifi/WifiScan.h"
#include "IR/IR_Clone.h"
#include "DistanceMeasure/Distance.h"
#include "Game/JetVector.h"

namespace ConsoleLogicDetail
{
    enum class Page
    {
        Menu,
        WifiScan,
        IrClone,
        Distance,
        Settings,
        JetVector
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

        buzzer.playOnceTone(NOTE_E6, 100);
        activePage = Page::Menu;
        encoderOrigin = getEncoderPos() - selectedMenuIndex;
        previousMenuIndex = selectedMenuIndex;
        oled.ChangeState(Menu);
        oled.UpdateDisplay(selectedMenuIndex);
    }

    inline void handleButtonShortPress()
    {
        if (activePage == Page::IrClone)
        {
            IRClone::handleShortPress();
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
            oled.DrawMessagePage("Settings",
                                 buzzer.buzzerEnabled ? "Sound: ON" : "Sound: OFF",
                                 "Rotate to toggle");
            break;
        case 4:
            activePage = Page::JetVector;
            JetVectorGame::initialize();
            getEncoderDirection();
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
            const int currentEncoderPosition = getEncoderPos();
            if (currentEncoderPosition != encoderOrigin)
            {
                buzzer.buzzerEnabled = !buzzer.buzzerEnabled;
                encoderOrigin = currentEncoderPosition;
                oled.DrawMessagePage(
                    "Settings",
                    buzzer.buzzerEnabled ? "Sound: ON" : "Sound: OFF",
                    "Rotate to toggle");
            }
            break;
        }
        case Page::JetVector:
            JetVectorGame::update();
            break;
        }
    }
}

inline void ConsoleLogic()
{
    ConsoleLogicDetail::ConsoleLogic();
}

#endif
