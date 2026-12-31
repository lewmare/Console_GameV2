#ifndef BLUETOOTH_WATER_PLANT_H
#define BLUETOOTH_WATER_PLANT_H

#include <RF24.h>
#include <cstring>

#include "NRF24/NRF24Manager.h"

namespace BluetoothWaterPlant
{
    constexpr uint8_t XOR_KEY = 0x5A;
    constexpr const char *PAYLOAD = "WATER_PLANT";
    constexpr uint8_t PAYLOAD_LENGTH = sizeof("WATER_PLANT") - 1;
    constexpr char ACTIVE_STATUS[] = "WATERPLANT_ACTIVE";
    constexpr uint8_t CHANNEL = 108;
    constexpr uint8_t PIPE_ADDRESS[6] = "NODE1";
    constexpr uint32_t STATUS_TIMEOUT_MS = 1500;

    enum class StatusPollResult
    {
        Idle,
        Waiting,
        Active,
        Timeout
    };

    enum class DisplayMessage
    {
        SignalSent,
        SendFailed,
        Active,
        Timeout
    };

    inline void drawMessage(DisplayMessage message)
    {
        switch (message)
        {
        case DisplayMessage::SignalSent:
            oled.DrawCompactMessagePage("Water Plant", "Signal sent", "Waiting for status",
                                        "Press: Send Again   Hold: exit");
            break;
        case DisplayMessage::SendFailed:
            oled.DrawCompactMessagePage("Water Plant", "RF24 send failed", "Check module wiring",
                                        "Press: Send Again   Hold: exit");
            break;
        case DisplayMessage::Active:
            oled.DrawCompactMessagePage("Water Plant", "Plant is active", "Status received",
                                        "Press: Send Again   Hold: exit");
            break;
        case DisplayMessage::Timeout:
            oled.DrawCompactMessagePage("Water Plant", "No status response", "Check receiver/radio",
                                        "Press: Send Again   Hold: exit");
            break;
        }
    }

    inline bool &initializedState()
    {
        static bool initialized = false;
        return initialized;
    }

    inline bool &statusPendingState()
    {
        static bool pending = false;
        return pending;
    }

    inline uint32_t &statusStartTime()
    {
        static uint32_t startTime = 0;
        return startTime;
    }

    inline bool begin()
    {
        if (initializedState())
            return true;

        NRF24Manager::deinit();
        if (!NRF24Manager::begin())
        {
            Serial.println("[Bluetooth] Failed to initialize RF24");
            return false;
        }

        NRF24Manager::radio.stopListening();
        NRF24Manager::radio.setChannel(CHANNEL);
        NRF24Manager::radio.setAddressWidth(5);
        NRF24Manager::radio.openWritingPipe(PIPE_ADDRESS);
        NRF24Manager::radio.openReadingPipe(1, PIPE_ADDRESS);
        NRF24Manager::radio.enableDynamicPayloads();
        NRF24Manager::radio.setAutoAck(true);
        NRF24Manager::radio.setPALevel(RF24_PA_LOW);
        NRF24Manager::radio.setDataRate(RF24_1MBPS);
        NRF24Manager::radio.setCRCLength(RF24_CRC_16);

        initializedState() = true;
        Serial.printf("[Bluetooth] RF24 ready, channel %u\n", CHANNEL);
        return true;
    }

    inline bool isWaitingForActiveStatus()
    {
        return statusPendingState();
    }

    inline void reset()
    {
        initializedState() = false;
        statusPendingState() = false;
    }

    inline uint8_t xorEncrypt(uint8_t value)
    {
        return value ^ XOR_KEY;
    }

    inline size_t sendSignal()
    {
        if (!begin())
            return 0;

        NRF24Manager::radio.stopListening();
        uint8_t encryptedPayload[PAYLOAD_LENGTH];
        for (uint8_t i = 0; i < PAYLOAD_LENGTH; ++i)
        {
            encryptedPayload[i] = xorEncrypt(PAYLOAD[i]);
        }

        const bool sent = NRF24Manager::radio.write(encryptedPayload, PAYLOAD_LENGTH);
        NRF24Manager::radio.startListening();

        if (sent)
        {
            statusPendingState() = true;
            statusStartTime() = millis();
            Serial.println("[Bluetooth] Water Plant: RF24 XOR signal sent");
            return PAYLOAD_LENGTH;
        }

        statusPendingState() = false;
        Serial.println("[Bluetooth] Water Plant: RF24 signal send failed");
        return 0;
    }

    inline StatusPollResult pollActiveStatus()
    {
        if (!statusPendingState())
            return StatusPollResult::Idle;

        if (millis() - statusStartTime() >= STATUS_TIMEOUT_MS)
        {
            statusPendingState() = false;
            Serial.println("[Bluetooth] Water Plant status response timed out");
            return StatusPollResult::Timeout;
        }

        while (NRF24Manager::radio.available())
        {
            const uint8_t length = NRF24Manager::radio.getDynamicPayloadSize();
            if (length == 0 || length > 32)
            {
                NRF24Manager::radio.flush_rx();
                continue;
            }

            uint8_t response[33] = {};
            NRF24Manager::radio.read(response, length);
            for (uint8_t i = 0; i < length; ++i)
            {
                response[i] ^= XOR_KEY;
            }

            if (length == sizeof(ACTIVE_STATUS) &&
                std::strcmp(reinterpret_cast<char *>(response), ACTIVE_STATUS) == 0)
            {
                statusPendingState() = false;
                Serial.println("[Bluetooth] Water Plant is active");
                return StatusPollResult::Active;
            }
        }

        return StatusPollResult::Waiting;
    }
} // namespace BluetoothWaterPlant

#endif
