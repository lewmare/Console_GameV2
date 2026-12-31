#include "NRF24/NRF24WaterPlant.h"

#include <cstring>

#include "NRF24/NRF24Manager.h"
#include "Runtime.h"

namespace NRF24WaterPlant
{
    namespace
    {
        constexpr uint8_t XOR_KEY = 0x5A;
        constexpr const char *PAYLOAD = "WATER_PLANT";
        constexpr char ACTIVE_STATUS[] = "WATERPLANT_ACTIVE";
        constexpr uint8_t CHANNEL = 108;
        constexpr uint8_t PIPE_ADDRESS[6] = "NODE1";
        constexpr uint32_t STATUS_TIMEOUT_MS = 1500;

        struct State
        {
            bool initialized = false;
            bool pending = false;
            uint32_t startTime = 0;
        };

        State state;

        uint8_t xorEncrypt(uint8_t value)
        {
            return value ^ XOR_KEY;
        }

        bool begin()
        {
            if (state.initialized)
                return true;

            NRF24Manager::deinit();
            if (!NRF24Manager::begin())
                return false;

            if (!NRF24Manager::configureWaterPlant(CHANNEL, PIPE_ADDRESS))
                return false;

            state.initialized = true;
            Serial.printf("[NRF24] Water Plant ready, channel %u\n", CHANNEL);
            return true;
        }
    }

    void drawMessage(DisplayMessage message)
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

    bool isWaitingForActiveStatus()
    {
        return state.pending;
    }

    void reset()
    {
        state.initialized = false;
        state.pending = false;
        state.startTime = 0;
    }

    size_t sendSignal()
    {
        if (!begin())
            return 0;

        RF24 &radio = NRF24Manager::radio;
        radio.stopListening();

        uint8_t encryptedPayload[PAYLOAD_LENGTH];
        for (uint8_t i = 0; i < PAYLOAD_LENGTH; ++i)
            encryptedPayload[i] = xorEncrypt(static_cast<uint8_t>(PAYLOAD[i]));

        const bool sent = radio.write(encryptedPayload, PAYLOAD_LENGTH);
        radio.startListening();

        if (sent)
        {
            state.pending = true;
            state.startTime = millis();
            Serial.println("[NRF24] Water Plant signal sent");
            return PAYLOAD_LENGTH;
        }

        state.pending = false;
        Serial.println("[NRF24] Water Plant signal send failed");
        return 0;
    }

    StatusPollResult pollActiveStatus()
    {
        if (!state.pending)
            return StatusPollResult::Idle;

        if (millis() - state.startTime >= STATUS_TIMEOUT_MS)
        {
            state.pending = false;
            Serial.println("[NRF24] Water Plant status response timed out");
            return StatusPollResult::Timeout;
        }

        RF24 &radio = NRF24Manager::radio;
        while (radio.available())
        {
            const uint8_t length = radio.getDynamicPayloadSize();
            if (length == 0 || length > 32)
            {
                radio.flush_rx();
                continue;
            }

            uint8_t response[33] = {};
            radio.read(response, length);
            for (uint8_t i = 0; i < length; ++i)
                response[i] ^= XOR_KEY;

            if (length == sizeof(ACTIVE_STATUS) &&
                std::strcmp(reinterpret_cast<char *>(response), ACTIVE_STATUS) == 0)
            {
                state.pending = false;
                Serial.println("[NRF24] Water Plant is active");
                return StatusPollResult::Active;
            }
        }

        return StatusPollResult::Waiting;
    }
} // namespace NRF24WaterPlant
