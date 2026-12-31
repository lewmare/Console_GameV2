#include "BluetoothJammer.h"

namespace BluetoothJammer
{
    SPIClass *&sp = NRF24Manager::sp;
    RF24 &radio = NRF24Manager::radio;
    bool &nrfReady = NRF24Manager::ready;

    bool isJammering = false;
    bool previousJammerState = false;

    uint8_t i = 45, ptr_hop = 0, flag = 0;
    uint8_t IndexChannelType = 0;
    uint8_t lastIndexChannelType = 0;
} // namespace BluetoothJammer