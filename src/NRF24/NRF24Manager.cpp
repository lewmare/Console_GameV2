#include "NRF24/NRF24Manager.h"

namespace NRF24Manager
{
    namespace
    {
        SPIClass *sp = nullptr;
    }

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

    bool configureJammer()
    {
        if (!ready)
            return false;

        radio.stopListening();
        radio.setAutoAck(false);
        radio.setRetries(0, 0);
        radio.setPayloadSize(31);
        radio.setAddressWidth(4);
        radio.setPALevel(RF24_PA_MAX, true);
        radio.setDataRate(RF24_2MBPS);
        radio.setCRCLength(RF24_CRC_DISABLED);
        return true;
    }

    bool configureSpectrum()
    {
        if (!ready)
            return false;

        radio.stopListening();
        radio.setDataRate(RF24_1MBPS);
        radio.setPALevel(RF24_PA_MIN);
        return true;
    }

    bool configureWaterPlant(uint8_t channel, const uint8_t address[5])
    {
        if (!ready)
            return false;

        radio.stopListening();
        radio.setChannel(channel);
        radio.setAddressWidth(5);
        radio.openWritingPipe(address);
        radio.openReadingPipe(1, address);
        radio.enableDynamicPayloads();
        radio.setAutoAck(true);
        radio.setPALevel(RF24_PA_LOW);
        radio.setDataRate(RF24_1MBPS);
        radio.setCRCLength(RF24_CRC_16);
        return true;
    }
}
