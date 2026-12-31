#include "NRF24/NRF24Manager.h"

namespace NRF24Manager
{
    SPIClass *sp = nullptr;
    RF24 radio(PIN_NRF_CE, PIN_NRF_CSN, NRF_SPI_SPEED_HZ);
    bool ready = false;

    bool begin()
    {
        if (ready)
            return true;

        deinit();
        sp = new SPIClass(VSPI);
        sp->begin(PIN_NRF_SPI_SCK, PIN_NRF_SPI_MISO, PIN_NRF_SPI_MOSI, PIN_NRF_CSN);

        if (!radio.begin(sp))
        {
            sp->end();
            delete sp;
            sp = nullptr;
            ready = false;
            Serial.println("[NRF24] Failed to initialize RF24 module");
            return false;
        }

        ready = true;
        return true;
    }

    void deinit()
    {
        if (ready)
        {
            radio.stopConstCarrier();
            radio.powerDown();
        }

        if (sp != nullptr)
        {
            sp->end();
            delete sp;
            sp = nullptr;
        }

        ready = false;
    }
}
