#include "Bluetooth/BluetoothMenu.h"

#include "Runtime.h"
#include "Bluetooth/BluetoothScan.h"
#include "Bluetooth/BluetoothJammer.h"

namespace BluetoothMenu
{
    namespace
    {
        constexpr const char *ITEMS[] = {"Bluetooth Scan", "Bluetooth Jammer"};
        constexpr uint8_t ITEM_COUNT = sizeof(ITEMS) / sizeof(ITEMS[0]);

        uint8_t selectedIndex = 0;
        uint8_t previousIndex = 0;
    }

    State state = State::Idle;
    bool active = false;

    bool isActive()
    {
        return active;
    }

    void enter()
    {
        active = true;
        selectedIndex = 0;
        previousIndex = 0;
        state = State::Idle;
        getEncoderDirection();
        oled.DrawMenu(ITEMS[0], ITEMS[ITEM_COUNT - 1], ITEMS[1], 0, ITEM_COUNT);
    }

    void exit()
    {
        active = false;
        BluetoothScanner::reset();
        BluetoothJammer::reset();
        state = State::Idle;
    }

    void handleShortPress(uint8_t encoderOrigin)
    {
        (void)encoderOrigin;

        if (active)
        {
            if (!InputManager::consumeShortPress())
                return;

            active = false;
            if (selectedIndex == 0)
            {
                BluetoothScanner::enter();
                BluetoothScanner::startScan();
                state = State::Scan;
            }
            else
            {
                BluetoothJammer::initialize();
                state = State::Jammer;
            }
            buzzer.playOnceTone(NOTE_G7, 70);
            return;
        }

        if (!InputManager::consumeShortPress())
            return;

        if (state == State::Scan &&
            (BluetoothScanner::state == BluetoothScanner::State::Done ||
             BluetoothScanner::state == BluetoothScanner::State::Error))
        {
            BluetoothScanner::startScan();
            buzzer.playOnceTone(NOTE_G7, 70);
        }
    }

    void update(uint8_t encoderOrigin)
    {
        if (active)
        {
            getEncoderDirection();
            selectedIndex = getNavPos_BasedOnEncoder(getEncoderPos(), encoderOrigin, ITEM_COUNT);
            if (previousIndex == selectedIndex)
                return;

            previousIndex = selectedIndex;
            const uint8_t previous = (selectedIndex + ITEM_COUNT - 1) % ITEM_COUNT;
            const uint8_t next = (selectedIndex + 1) % ITEM_COUNT;
            oled.DrawMenu(ITEMS[selectedIndex], ITEMS[previous], ITEMS[next], selectedIndex,
                          ITEM_COUNT);
            buzzer.playOnceTone(NOTE_A6, 15);
            return;
        }

        switch (state)
        {
        case State::Scan:
            BluetoothScanner::update();
            BluetoothScanner::drawPage(encoderOrigin);
            break;
        case State::Jammer:
            BluetoothJammer::update(encoderOrigin);
            BluetoothJammer::drawJammerPage();
            break;
        default:
            break;
        }
    }
} // namespace BluetoothMenu
