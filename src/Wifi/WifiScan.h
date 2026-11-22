#ifndef WIFI_SCAN_H
#define WIFI_SCAN_H

#include "Runtime.h"

namespace WifiScanner
{
    enum class State
    {
        Idle,
        Scanning,
        Done
    };

    constexpr int MAX_NETWORKS = 20;
    constexpr int SSID_MAX_LENGTH = 33;
    constexpr unsigned long SCAN_INTERVAL_MS = 16000;
    constexpr unsigned long SCAN_TIMEOUT_MS = 16000;

    extern State state;
    extern int networkCount;
    extern int totalNetworkCount;
    extern char ssids[MAX_NETWORKS][SSID_MAX_LENGTH];
    extern int signalStrengths[MAX_NETWORKS];
    extern unsigned long lastScanAt;
    extern unsigned long scanStartedAt;
    extern unsigned long lastDisplayAt;
    extern bool displayHasDrawn;

    inline void reset()
    {
        if (state == State::Scanning)
            WiFi.scanDelete();

        state = State::Idle;
        networkCount = 0;
        totalNetworkCount = 0;
        lastScanAt = 0;
        scanStartedAt = 0;
        displayHasDrawn = false;
    }

    inline void finishScan(int result, unsigned long now)
    {
        if (result >= 0)
        {
            totalNetworkCount = result;
            networkCount = result < MAX_NETWORKS ? result : MAX_NETWORKS;

            for (int i = 0; i < networkCount; ++i)
            {
                const String ssid = WiFi.SSID(i);
                if (ssid.length() == 0)
                    snprintf(ssids[i], sizeof(ssids[i]), "<hidden>");
                else
                    ssid.toCharArray(ssids[i], sizeof(ssids[i]));

                signalStrengths[i] = WiFi.RSSI(i);
            }

            if (networkCount > 0)
                buzzer.playOnceTone(1000, 50);

            Serial.printf("[WiFi] Scan complete: %d found, storing %d\n",
                          totalNetworkCount, networkCount);
        }
        else
        {
            networkCount = -1;
            totalNetworkCount = 0;
            Serial.printf("[WiFi] Scan failed: %d\n", result);
        }

        WiFi.scanDelete();
        lastScanAt = now;
        state = State::Done;
        displayHasDrawn = false;
    }

    inline void update()
    {
        const unsigned long now = millis();

        switch (state)
        {
        case State::Idle:
            if (now - lastScanAt >= SCAN_INTERVAL_MS || lastScanAt == 0)
            {
                WiFi.mode(WIFI_STA);
                scanStartedAt = now;
                displayHasDrawn = false;

                const int result = WiFi.scanNetworks(true, true, false, 300, 0);
                if (result == WIFI_SCAN_RUNNING)
                {
                    state = State::Scanning;
                    Serial.println("[WiFi] Scan started (all channels)");
                }
                else
                {
                    finishScan(result, now);
                }
            }
            break;

        case State::Scanning:
        {
            const int result = WiFi.scanComplete();
            if (result == WIFI_SCAN_RUNNING)
            {
                if (now - scanStartedAt > SCAN_TIMEOUT_MS)
                {
                    WiFi.scanDelete();
                    networkCount = -1;
                    totalNetworkCount = 0;
                    lastScanAt = now;
                    state = State::Done;
                    displayHasDrawn = false;
                    Serial.println("[WiFi] Scan timeout - will retry");
                }
                break;
            }

            finishScan(result, now);
            break;
        }

        case State::Done:
            if (now - lastScanAt >= SCAN_INTERVAL_MS)
                state = State::Idle;
            break;
        }
    }

    inline void drawPage(int encoderOrigin)
    {
        const unsigned long now = millis();
        if (displayHasDrawn && now - lastDisplayAt < 250)
            return;

        displayHasDrawn = true;
        lastDisplayAt = now;

        switch (state)
        {
        case State::Idle:
        case State::Scanning:
        {
            const unsigned long elapsed = now - scanStartedAt;
            const int dotCount = (elapsed / 400) % 4;
            char scanMessage[20];
            snprintf(scanMessage, sizeof(scanMessage), "Scanning%s",
                     dotCount == 0 ? "." : dotCount == 1 ? ".."
                                       : dotCount == 2   ? "..."
                                                         : "....");
            oled.DrawWifiPage(scanMessage);
            break;
        }

        case State::Done:
            if (networkCount < 0)
            {
                oled.DrawMessagePage("Wifi Scan", "Scan Error");
            }
            else if (networkCount == 0)
            {
                oled.DrawMessagePage("Wifi Scan", "No Network Found");
            }
            else
            {
                const int selectedNetwork =
                    getNavPos_BasedOnEncoder(getEncoderPos(), encoderOrigin,
                                             networkCount);

                char signalText[24];
                snprintf(signalText, sizeof(signalText), "Signal: %d dBm",
                         signalStrengths[selectedNetwork]);

                char accessPointText[20];
                snprintf(accessPointText, sizeof(accessPointText), "AP %d/%d",
                         selectedNetwork + 1, totalNetworkCount);

                oled.DrawMessagePage("Wifi Scan", ssids[selectedNetwork],
                                     accessPointText, signalText);
            }
            break;
        }
    }
}

#endif
