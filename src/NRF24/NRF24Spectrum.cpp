#include "NRF24/NRF24Spectrum.h"

#include "NRF24/NRF24Manager.h"
#include "Runtime.h"

namespace NRF24Spectrum
{
    namespace
    {
        constexpr uint8_t SAMPLES_PER_CHANNEL = 5;
        uint8_t currentValues[SCAN_CHANNELS] = {};
        uint8_t peakValues[SCAN_CHANNELS] = {};
        bool active = false;
    }

    void enter()
    {
        NRF24Manager::deinit();
        if (!NRF24Manager::begin())
        {
            active = false;
            return;
        }

        if (!NRF24Manager::configureSpectrum())
        {
            active = false;
            return;
        }
        active = true;
        memset(currentValues, 0, sizeof(currentValues));
        memset(peakValues, 0, sizeof(peakValues));
    }

    void reset()
    {
        active = false;
        memset(currentValues, 0, sizeof(currentValues));
        memset(peakValues, 0, sizeof(peakValues));
        NRF24Manager::deinit();
    }

    void update()
    {
        if (!active || !NRF24Manager::ready)
            return;

        for (uint8_t channel = 0; channel < SCAN_CHANNELS; ++channel)
        {
            NRF24Manager::radio.setChannel(channel);
            NRF24Manager::radio.startListening();

            uint8_t count = 0;
            for (uint8_t sample = 0; sample < SAMPLES_PER_CHANNEL; ++sample)
            {
                if (NRF24Manager::radio.testRPD())
                    ++count;
                delayMicroseconds(100);
            }

            NRF24Manager::radio.stopListening();
            currentValues[channel] = count;

            if (count > peakValues[channel])
                peakValues[channel] = count;
            else if (peakValues[channel] > 0 && millis() % 10 == 0)
                --peakValues[channel];
        }
    }

    void drawPage()
    {
        if (!active)
            return;
        oled.DrawSpectrum(currentValues, peakValues, SCAN_CHANNELS);
    }
} // namespace NRF24Spectrum
