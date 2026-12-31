#include "BluetoothJammer.h"

#include <BLEDevice.h>

#include "Runtime.h"

namespace BluetoothJammer
{
    namespace
    {
        bool nrfReady = false;
    }

    bool isJammering = false;
    bool previousJammerState = false;
    uint8_t i = 45;
    uint8_t ptr_hop = 0;
    uint8_t flag = 0;
    uint8_t IndexChannelType = 0;
    uint8_t lastIndexChannelType = 0;

    void deinitBLE()
    {
        if (BLEDevice::getInitialized())
            BLEDevice::deinit(false);
    }

    void nrfSPIDeinit()
    {
        NRF24Manager::deinit();
        nrfReady = false;
    }

    bool nrfSPIInit()
    {
        nrfSPIDeinit();
        if (!NRF24Manager::begin())
            return false;

        if (!NRF24Manager::configureJammer())
            return false;

        nrfReady = true;
        return true;
    }

    void reset()
    {
        i = 45;
        ptr_hop = 0;
        flag = 0;
        isJammering = false;
        nrfSPIDeinit();
    }

    void initialize()
    {
        Serial.println("[Bluetooth] Initializing Bluetooth Jammer...");
        nrfSPIDeinit();
        deinitBLE();
        nrfSPIInit();

        isJammering = nrfReady;
        if (nrfReady)
        {
            NRF24Manager::radio.startConstCarrier(RF24_PA_MAX, i);
            oled.DrawMessagePage("Bluetooth Jammer", "BLE", "Press: stop jamming", "Hold: exit");
        }
        else
        {
            oled.DrawMessagePage("Bluetooth Jammer", "RF24 not ready", "Check wiring", "Hold: exit");
        }
    }

    void adjustAndSweepChannels()
    {
        flag = (i > 79) ? 1 : (i < 2 ? 0 : flag);
        i += flag ? -2 : 2;
        for (int j = 0; j <= 79; ++j)
            NRF24Manager::radio.setChannel(j);
    }

    void update(uint8_t encoderOrigin)
    {
        if (isJammering && nrfReady)
        {
            adjustAndSweepChannels();
            ptr_hop = (ptr_hop + 1) % listChannelsTypeDict[IndexChannelType].size;
            NRF24Manager::radio.setChannel(listChannelsTypeDict[IndexChannelType].value[ptr_hop]);
        }
        else
        {
            IndexChannelType = getNavPos_BasedOnEncoder(
                getEncoderPos(), encoderOrigin,
                sizeof(listChannelsTypeDict) / sizeof(listChannelsTypeDict[0]));
        }

        if (InputManager::consumeShortPress())
        {
            if (!nrfReady)
                nrfReady = nrfSPIInit();

            if (nrfReady)
            {
                isJammering = !isJammering;
                if (isJammering)
                    NRF24Manager::radio.startConstCarrier(RF24_PA_MAX, i);
                else
                    NRF24Manager::radio.stopConstCarrier();
            }

            Serial.println(isJammering ? "[Bluetooth] Jammer started" : "[Bluetooth] Jammer stopped");
            Serial.println(listChannelsTypeDict[IndexChannelType].key);
            Serial.println(listChannelsTypeDict[IndexChannelType].size);
            Serial.println(listChannelsTypeDict[IndexChannelType].value[ptr_hop]);
            buzzer.playOnceTone(NOTE_G7, 70);
        }
    }

    void drawJammerPage()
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
