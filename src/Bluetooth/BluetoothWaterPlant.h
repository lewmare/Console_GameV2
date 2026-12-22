#ifndef BLUETOOTH_WATER_PLANT_H
#define BLUETOOTH_WATER_PLANT_H

#include <RF24.h>

#include "Bluetooth/BluetoothJammer.h"

namespace BluetoothWaterPlant
{
    constexpr uint8_t XOR_KEY = 0x5A;
    constexpr const char *PAYLOAD = "WATER_PLANT";
    constexpr uint8_t PAYLOAD_LENGTH =
        sizeof("WATER_PLANT") - 1;
    constexpr uint8_t CHANNEL = 76;
    constexpr uint8_t PIPE_ADDRESS[4] = {
        0xE7, 0xE7, 0xE7, 0xE7};

    inline bool begin()
    {
        static bool initialized = false;
        if (initialized)
            return true;

        BluetoothJammer::nrfSPIDeinit();
        BluetoothJammer::sp = new SPIClass(VSPI);
        BluetoothJammer::sp->begin();

        if (!BluetoothJammer::radio.begin(BluetoothJammer::sp))
        {
            Serial.println("[Bluetooth] Failed to initialize RF24");
            return false;
        }

        BluetoothJammer::radio.stopListening();
        BluetoothJammer::radio.setChannel(CHANNEL);
        BluetoothJammer::radio.setAddressWidth(4);
        BluetoothJammer::radio.openWritingPipe(PIPE_ADDRESS);
        BluetoothJammer::radio.setAutoAck(false);
        BluetoothJammer::radio.setRetries(0, 0);
        BluetoothJammer::radio.setPayloadSize(PAYLOAD_LENGTH);
        BluetoothJammer::radio.setPALevel(RF24_PA_MAX);
        BluetoothJammer::radio.setDataRate(RF24_2MBPS);
        BluetoothJammer::radio.setCRCLength(RF24_CRC_DISABLED);

        initialized = true;
        Serial.printf("[Bluetooth] RF24 ready, channel %u\n", CHANNEL);
        return true;
    }

    inline uint8_t xorEncrypt(uint8_t value)
    {
        return value ^ XOR_KEY;
    }

    inline size_t sendSignal()
    {
        if (!begin())
            return 0;

        uint8_t encryptedPayload[PAYLOAD_LENGTH];
        for (uint8_t i = 0; i < PAYLOAD_LENGTH; ++i)
        {
            encryptedPayload[i] = xorEncrypt(PAYLOAD[i]);
        }

        const bool sent =
            BluetoothJammer::radio.write(
                encryptedPayload, PAYLOAD_LENGTH);

        if (sent)
        {
            Serial.println("[Bluetooth] Water Plant: RF24 XOR signal sent");
            return PAYLOAD_LENGTH;
        }

        Serial.println("[Bluetooth] Water Plant: RF24 signal send failed");
        return 0;
    }
}

#endif
