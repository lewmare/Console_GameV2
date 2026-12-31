#ifndef BATTERY_H
#define BATTERY_H

#include "Config/Config.h"

static inline uint8_t readBattery()
{
    constexpr uint8_t sampleCount = 16;
    uint32_t adcTotal = 0;

    for (uint8_t sample = 0; sample < sampleCount; ++sample)
    {
        adcTotal += analogRead(PIN_BATTERY_ADC);
        delay(2);
    }

    const uint32_t adcValue = (adcTotal + sampleCount / 2) / sampleCount;
    const uint32_t batteryMilliVolts =
        (static_cast<uint64_t>(adcValue) * 3300 * (R1 + R2)) / (4095ULL * R2);
    const int32_t measuredPercent = ((static_cast<int32_t>(batteryMilliVolts) - 3000) * 100) / 1200;
    const uint8_t batteryPercent = constrain(measuredPercent, 0, 100);

    static bool isFilterInitialized = false;
    static uint8_t filteredPercent = 0;
    if (!isFilterInitialized)
    {
        filteredPercent = batteryPercent;
        isFilterInitialized = true;
    }
    else
    {
        filteredPercent = (3 * filteredPercent + batteryPercent + 2) / 4;
    }

    return filteredPercent;
}

#endif