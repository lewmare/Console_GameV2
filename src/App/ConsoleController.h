#ifndef CONSOLE_CONTROLLER_H
#define CONSOLE_CONTROLLER_H

#include <stdint.h>

namespace ConsoleController
{
    enum class Page : uint8_t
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
        NRF24Control,
        Diagnostics,
        OtaUpdate
    };

    void run();
}

#endif
