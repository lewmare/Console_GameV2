#ifndef BLUETOOTH_MENU_H
#define BLUETOOTH_MENU_H

#include "Bluetooth/BluetoothScan.h"
#include "Bluetooth/BluetoothJammer.h"
#include "Bluetooth/BluetoothWaterPlant.h"
#include "Bluetooth/BluetoothScannerSpectrum.h"

namespace BluetoothMenu
{
    constexpr const char *listMenu[] = {"Bluetooth Scan", "Bluetooth Jammer", "Water Plant",
                                        "Spectrum Scan"};

    constexpr uint8_t numOfMenu = sizeof(listMenu) / sizeof(listMenu[0]);

    enum class BluetoothMenuState
    {
        Idle,
        Scan,
        Jammer,
        Spectrum
    };

    extern BluetoothMenuState state;

    extern uint8_t selectedIndex;
    extern uint8_t previousIndex;
    extern bool active;

    inline bool isActive()
    {
        return active;
    }

    inline void enter()
    {
        active = true;
        selectedIndex = 0;
        previousIndex = 0;
        getEncoderDirection();
        oled.DrawMenu(listMenu[selectedIndex], listMenu[numOfMenu - 1], listMenu[1], selectedIndex,
                      numOfMenu);
    }

    inline void exit()
    {
        active = false;
        BluetoothWaterPlant::reset();
        BluetoothScanner::reset();
        BluetoothJammer::reset();
        BluetoothScannerSpectrum::reset();
        state = BluetoothMenuState::Idle;
    }

    inline void handleShortPress(uint8_t encoderOrigin)
    {
        if (!active)
        {
            if (state == BluetoothMenuState::Jammer)
                return;

            if (!InputManager::consumeShortPress())
                return;

            if (state == BluetoothMenuState::Scan &&
                (BluetoothScanner::state == BluetoothScanner::State::Done ||
                 BluetoothScanner::state == BluetoothScanner::State::Error))
            {
                BluetoothScanner::startScan();
                buzzer.playOnceTone(NOTE_G7, 70);
            }
            return;
        }

        if (!InputManager::consumeShortPress())
            return;

        switch (selectedIndex)
        {
        case 0:
            active = false;
            BluetoothScanner::enter();
            BluetoothScanner::startScan();
            buzzer.playOnceTone(NOTE_G7, 70);

            state = BluetoothMenuState::Scan;

            return;
        case 1:
            active = false;
            BluetoothJammer::initialize();
            buzzer.playOnceTone(NOTE_G7, 70);

            state = BluetoothMenuState::Jammer;
            return;
        case 2:
        {
            if (BluetoothWaterPlant::isWaitingForActiveStatus())
                return;

            if (BluetoothWaterPlant::sendSignal() == BluetoothWaterPlant::PAYLOAD_LENGTH)
            {
                BluetoothWaterPlant::drawMessage(BluetoothWaterPlant::DisplayMessage::SignalSent);
                buzzer.playOnceTone(NOTE_G7, 70);
            }
            else
            {
                BluetoothWaterPlant::drawMessage(BluetoothWaterPlant::DisplayMessage::SendFailed);
                buzzer.playOnceTone(NOTE_C5, 100);
            }
            return;
        }
        case 3:
            active = false;
            BluetoothScannerSpectrum::enter();
            buzzer.playOnceTone(NOTE_G7, 70);
            state = BluetoothMenuState::Spectrum;
            return;
        default:
            buzzer.playOnceTone(NOTE_C5, 100);
            return;
        }
        (void)encoderOrigin;
    }

    inline void updateMenu(uint8_t encoderOrigin)
    {
        getEncoderDirection();
        selectedIndex = getNavPos_BasedOnEncoder(getEncoderPos(), encoderOrigin, numOfMenu);

        if (previousIndex == selectedIndex)
            return;

        previousIndex = selectedIndex;
        const uint8_t previousMenu = (selectedIndex + numOfMenu - 1) % numOfMenu;
        const uint8_t nextMenu = (selectedIndex + 1) % numOfMenu;

        oled.DrawMenu(listMenu[selectedIndex], listMenu[previousMenu], listMenu[nextMenu],
                      selectedIndex, numOfMenu);
        buzzer.playOnceTone(NOTE_A6, 15);
    }

    inline void update(uint8_t encoderOrigin)
    {
        switch (BluetoothWaterPlant::pollActiveStatus())
        {
        case BluetoothWaterPlant::StatusPollResult::Active:
            BluetoothWaterPlant::drawMessage(BluetoothWaterPlant::DisplayMessage::Active);
            buzzer.playOnceTone(NOTE_G7, 70);
            return;
        case BluetoothWaterPlant::StatusPollResult::Timeout:
            BluetoothWaterPlant::drawMessage(BluetoothWaterPlant::DisplayMessage::Timeout);
            buzzer.playOnceTone(NOTE_C5, 100);
            return;
        default:
            break;
        }

        if (active)
        {
            updateMenu(encoderOrigin);
        }
        else
        {

            switch (state)
            {
            case BluetoothMenuState::Scan:
                BluetoothScanner::update();
                BluetoothScanner::drawPage(encoderOrigin);
                break;
            case BluetoothMenuState::Jammer:
                BluetoothJammer::update(encoderOrigin);
                BluetoothJammer::drawJammerPage();
                break;
            case BluetoothMenuState::Spectrum:
                BluetoothScannerSpectrum::update();
                BluetoothScannerSpectrum::drawPage();
                break;
            default:
                break;
            }
        }
    }
} // namespace BluetoothMenu

#endif