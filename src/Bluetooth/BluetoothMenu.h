#ifndef BLUETOOTH_MENU_H
#define BLUETOOTH_MENU_H

#include <stdint.h>

namespace BluetoothMenu
{
    enum class State : uint8_t
    {
        Idle,
        Scan,
        Jammer
    };

    extern State state;
    extern bool active;

    bool isActive();
    void enter();
    void exit();
    void handleShortPress(uint8_t encoderOrigin);
    void update(uint8_t encoderOrigin);
}

#endif
