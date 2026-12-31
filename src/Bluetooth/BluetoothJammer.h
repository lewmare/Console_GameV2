#ifndef BLUETOOTHJAMMER_H
#define BLUETOOTHJAMMER_H

#include <stdint.h>

#include "Runtime.h"
#include "NRF24/NRF24Manager.h"

namespace BluetoothJammer
{
    extern bool isJammering;
    extern bool previousJammerState;
    extern uint8_t i;
    extern uint8_t ptr_hop;
    extern uint8_t flag;
    extern uint8_t lastIndexChannelType;
    extern uint8_t IndexChannelType;

    constexpr uint8_t hopping_channelBLE[] = {
        32, 34, 46, 48, 50, 52, 0, 1, 2, 4, 6, 8,
        22, 24, 26, 28, 30, 74, 76, 78, 80, 82, 84, 86};

    constexpr uint8_t hopping_channelClassic[] = {
        1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12,
        13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24};

    constexpr uint8_t hopping_channelWIFI[] = {
        12, 17, 22, 27, 32, 37, 42, 47, 52, 57, 62, 67, 72};

    constexpr DictItem listChannelsTypeDict[] = {
        {"BLE", hopping_channelBLE, sizeof(hopping_channelBLE) / sizeof(hopping_channelBLE[0])},
        {"Classic", hopping_channelClassic,
         sizeof(hopping_channelClassic) / sizeof(hopping_channelClassic[0])},
        {"WIFI", hopping_channelWIFI,
         sizeof(hopping_channelWIFI) / sizeof(hopping_channelWIFI[0])}};

    void deinitBLE();
    void nrfSPIDeinit();
    bool nrfSPIInit();
    void reset();
    void initialize();
    void adjustAndSweepChannels();
    void update(uint8_t encoderOrigin);
    void drawJammerPage();
} // namespace BluetoothJammer

#endif
