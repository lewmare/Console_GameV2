#include "Bluetooth/BluetoothScan.h"

namespace BluetoothScanner
{
    volatile State state = State::Idle;
    BLEScan *bleScan = nullptr;
    DeviceInfo devices[MAX_DEVICES] = {};
    uint8_t deviceCount = 0;
    uint32_t scanStartedAt = 0;
    volatile bool displayHasDrawn = false;
    bool initialized = false;
    portMUX_TYPE resultsMux = portMUX_INITIALIZER_UNLOCKED;
    DeviceCallback deviceCallback;
} // namespace BluetoothScanner