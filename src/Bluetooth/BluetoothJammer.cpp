#include "BluetoothJammer.h"

namespace BluetoothJammer
{
    SPIClass *sp = nullptr;
    RF24 radio(PIN_NRF_CE, PIN_NRF_CSN, NRF_SPI_SPEED_HZ);

    bool isJammering = false;
    bool previousJammerState = false;
    bool nrfReady = false;

    uint8_t i = 45, ptr_hop = 0, flag = 0;
    uint8_t IndexChannelType = 0;
    uint8_t lastIndexChannelType = 0;
} // namespace BluetoothJammer