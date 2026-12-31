#ifndef NRF24_MENU_H
#define NRF24_MENU_H

#include <stdint.h>

namespace NRF24Menu
{
    enum class State : uint8_t
    {
        Idle,
        WaterPlant,
        Spectrum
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
