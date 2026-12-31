#ifndef BLUETOOTHJAMMER_H
#define BLUETOOTHJAMMER_H

#include <RF24.h>
#include <BLEDevice.h>

#include "Runtime.h"

namespace BluetoothJammer
{

    extern SPIClass *sp;
    extern RF24 radio;

    extern bool isJammering;
    extern bool previousJammerState;
    extern bool nrfReady;

    extern uint8_t i;
    extern uint8_t ptr_hop;
    extern uint8_t flag;
    constexpr uint8_t hopping_channelBLE[] = {32, 34, 46, 48, 50, 52, 0,  1,  2,  4,  6,  8,
                                              22, 24, 26, 28, 30, 74, 76, 78, 80, 82, 84, 86};
    constexpr uint8_t hopping_channelClassic[] = {1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12,
                                                  13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24};
    constexpr uint8_t hopping_channelWIFI[] = {12, 17, 22, 27, 32, 37, 42, 47, 52, 57, 62, 67, 72};

    constexpr DictItem listChannelsTypeDict[] = {
        {"BLE", hopping_channelBLE, sizeof(hopping_channelBLE) / sizeof(hopping_channelBLE[0])},
        {"Classic", hopping_channelClassic,
         sizeof(hopping_channelClassic) / sizeof(hopping_channelClassic[0])},
        {"WIFI", hopping_channelWIFI,
         sizeof(hopping_channelWIFI) / sizeof(hopping_channelWIFI[0])}};

    extern uint8_t lastIndexChannelType;
    extern uint8_t IndexChannelType;

    inline void deinitBLE()
    {
        if (BLEDevice::getInitialized())
        {
            BLEDevice::deinit(false);
        }
    }

    inline bool nrfSPIInit()
    {
        nrfReady = false;
        if (sp == nullptr)
            sp = new SPIClass(VSPI);

        sp->begin(PIN_NRF_SPI_SCK, PIN_NRF_SPI_MISO, PIN_NRF_SPI_MOSI, PIN_NRF_CSN);
        if (!radio.begin(sp))
        {
            Serial.println("[Bluetooth] Failed to initialize RF24 module");
            return false;
        }

        radio.setAutoAck(false);
        radio.stopListening();
        radio.setRetries(0, 0);
        radio.setPayloadSize(31);
        radio.setAddressWidth(4);
        radio.setPALevel(RF24_PA_MAX, true);
        radio.setDataRate(RF24_2MBPS);
        radio.setCRCLength(RF24_CRC_DISABLED);
        nrfReady = true;
        return true;
    }

    inline void nrfSPIDeinit()
    {
        if (nrfReady)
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
        nrfReady = false;
    }

    inline void reset()
    {
        i = 45;
        ptr_hop = 0;
        flag = 0;

        isJammering = false;

        nrfSPIDeinit();
    }

    inline void initialize()
    {

        Serial.println("[Bluetooth] Initializing Bluetooth Jammer...");
        nrfSPIDeinit();
        deinitBLE();
        nrfSPIInit();

        isJammering = nrfReady;

        if (nrfReady)
        {
            radio.startConstCarrier(RF24_PA_MAX, i);
            oled.DrawMessagePage("Bluetooth Jammer", "BLE", "Press: stop jamming", "Hold: exit");
        }
        else
            oled.DrawMessagePage("Bluetooth Jammer", "RF24 not ready", "Check wiring",
                                 "Hold: exit");
    }

    inline void adjustAndSweepChannels()
    {
        flag = (i > 79) ? 1 : (i < 2 ? 0 : flag);
        i += flag ? -2 : 2;
        for (int j = 0; j <= 79; j++)
            radio.setChannel(j);
    }

    inline void update(uint8_t encoderOrigin)
    {

        if (isJammering && nrfReady)
        {
            adjustAndSweepChannels();
            ptr_hop = (ptr_hop + 1) % listChannelsTypeDict[IndexChannelType].size;
            radio.setChannel(listChannelsTypeDict[IndexChannelType].value[ptr_hop]);
        }
        else
        {
            IndexChannelType = getNavPos_BasedOnEncoder(getEncoderPos(), encoderOrigin,
                                                        sizeof(listChannelsTypeDict) /
                                                            sizeof(listChannelsTypeDict[0]));
        }

        if (InputManager::consumeShortPress())
        {

            if (!nrfReady)
            {
                nrfSPIDeinit();
                nrfReady = nrfSPIInit();
            }

            if (nrfReady)
            {
                isJammering = !isJammering;
                if (isJammering)
                    radio.startConstCarrier(RF24_PA_MAX, i);
                else
                    radio.stopConstCarrier();
            }

            Serial.println(isJammering ? "[Bluetooth] Jammer started"
                                       : "[Bluetooth] Jammer stopped");
            Serial.println(listChannelsTypeDict[IndexChannelType].key);
            Serial.println(listChannelsTypeDict[IndexChannelType].size);
            Serial.println(listChannelsTypeDict[IndexChannelType].value[ptr_hop]);

            buzzer.playOnceTone(NOTE_G7, 70);
        }
    }

    inline void drawJammerPage()
    {

        if (isJammering == previousJammerState && lastIndexChannelType == IndexChannelType)
            return;

        oled.DrawMessagePage("Bluetooth Jammer", listChannelsTypeDict[IndexChannelType].key,
                             isJammering ? "Press: stop jamming" : "Press: start jamming",
                             "Hold: exit");

        previousJammerState = isJammering;
        lastIndexChannelType = IndexChannelType;
    }
} // namespace BluetoothJammer

#endif