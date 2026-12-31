#ifndef NRF24_SPECTRUM_H
#define NRF24_SPECTRUM_H

#include <stdint.h>

namespace NRF24Spectrum
{
    constexpr uint8_t SCAN_CHANNELS = 126;

    void enter();
    void reset();
    void update();
    void drawPage();
}

#endif
