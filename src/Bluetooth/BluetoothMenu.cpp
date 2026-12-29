#include "Bluetooth/BluetoothMenu.h"

namespace BluetoothMenu
{

    BluetoothMenuState state = BluetoothMenuState::Idle;

    uint8_t selectedIndex = 0;
    uint8_t previousIndex = 0;
    bool active = false;
} // namespace BluetoothMenu