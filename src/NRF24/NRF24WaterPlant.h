#ifndef NRF24_WATER_PLANT_H
#define NRF24_WATER_PLANT_H

#include <stddef.h>
#include <stdint.h>

namespace NRF24WaterPlant
{
    constexpr uint8_t PAYLOAD_LENGTH = 11;

    enum class StatusPollResult : uint8_t
    {
        Idle,
        Waiting,
        Active,
        Timeout
    };

    enum class DisplayMessage : uint8_t
    {
        SignalSent,
        SendFailed,
        Active,
        Timeout
    };

    void drawMessage(DisplayMessage message);
    bool isWaitingForActiveStatus();
    void reset();
    size_t sendSignal();
    StatusPollResult pollActiveStatus();
}

#endif
