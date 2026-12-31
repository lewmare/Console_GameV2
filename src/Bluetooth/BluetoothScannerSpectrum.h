#ifndef BLUETOOTH_SCANNER_SPECTRUM_H
#define BLUETOOTH_SCANNER_SPECTRUM_H

#include "Bluetooth/BluetoothJammer.h"
#include "Runtime.h"

namespace BluetoothScannerSpectrum
{
    constexpr uint8_t SCAN_CHANNELS = 126;
    constexpr uint8_t SAMPLES_PER_CHANNEL = 5;
    
    inline uint8_t *currentValues()
    {
        static uint8_t values[SCAN_CHANNELS] = {};
        return values;
    }

    inline uint8_t *peakValues()
    {
        static uint8_t peaks[SCAN_CHANNELS] = {};
        return peaks;
    }

    inline bool &activeState()
    {
        static bool active = false;
        return active;
    }


    inline void enter()
    {
        BluetoothJammer::nrfSPIDeinit();
        if (BluetoothJammer::nrfSPIInit())
        {
            BluetoothJammer::radio.stopListening();
            BluetoothJammer::radio.setDataRate(RF24_1MBPS);
            BluetoothJammer::radio.setPALevel(RF24_PA_MIN);
            activeState() = true;
            memset(currentValues(), 0, SCAN_CHANNELS);
            memset(peakValues(), 0, SCAN_CHANNELS);
        }
    }

    inline void reset()
    {
        activeState() = false;
        BluetoothJammer::nrfSPIDeinit();
    }

    inline void update()
    {
        if (!activeState() || !BluetoothJammer::nrfReady) return;

        for (uint8_t i = 0; i < SCAN_CHANNELS; ++i)
        {
            BluetoothJammer::radio.setChannel(i);
            BluetoothJammer::radio.startListening();
            
            uint8_t count = 0;
            for (uint8_t s = 0; s < SAMPLES_PER_CHANNEL; ++s)
            {
                if (BluetoothJammer::radio.testRPD())
                    count++;
                delayMicroseconds(100);
            }
            
            BluetoothJammer::radio.stopListening();
            
            currentValues()[i] = count;
            if (count > peakValues()[i]) peakValues()[i] = count;
            else if (peakValues()[i] > 0 && (millis() % 10 == 0)) peakValues()[i]--;
        }
    }

    inline void drawPage()
    {
        if (!activeState()) return;
        oled.DrawSpectrum(currentValues(), peakValues(), SCAN_CHANNELS);
    }
}

#endif
