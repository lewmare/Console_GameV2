#include "BluetoothJammer.h"

namespace BluetoothJammer
{
    SPIClass *sp = nullptr;
    RF24 radio(27, 26, 19909090);

    uint8_t i = 45, ptr_hop = 0, flag = 0;
}