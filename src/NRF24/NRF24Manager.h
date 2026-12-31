#ifndef NRF24_MANAGER_H
#define NRF24_MANAGER_H

#include <RF24.h>
#include <SPI.h>

#include "Config/Config.h"

namespace NRF24Manager
{
    extern SPIClass *sp;
    extern RF24 radio;
    extern bool ready;

    bool begin();
    void deinit();
}

#endif
