#ifndef DISTANCE_H
#define DISTANCE_H

#include "Runtime.h"
#include "Setting/Setting.h"

namespace DistanceMeasure
{
    constexpr unsigned long ECHO_TIMEOUT_US = 30000UL;
    constexpr unsigned long MEASUREMENT_INTERVAL_MS = 100UL;
    constexpr unsigned long DISPLAY_INTERVAL_MS = 250UL;
    constexpr unsigned long FAST_BEEP_INTERVAL_MS = 250UL;
    constexpr unsigned long SLOW_BEEP_INTERVAL_MS = 2500UL;
    constexpr uint8_t HISTORY_SAMPLE_COUNT = 32;
    constexpr uint16_t GRAPH_MAX_DISTANCE_CM = 200;

    inline void begin()
    {
        pinMode(PIN_ULTRASONIC_TRIG, OUTPUT);
        pinMode(PIN_ULTRASONIC_ECHO, INPUT);
        digitalWrite(PIN_ULTRASONIC_TRIG, LOW);
    }

    inline bool readDistanceCm(float &distanceCm)
    {
        digitalWrite(PIN_ULTRASONIC_TRIG, LOW);
        delayMicroseconds(2);
        digitalWrite(PIN_ULTRASONIC_TRIG, HIGH);
        delayMicroseconds(10);
        digitalWrite(PIN_ULTRASONIC_TRIG, LOW);

        const unsigned long echoDuration = pulseIn(PIN_ULTRASONIC_ECHO, HIGH, ECHO_TIMEOUT_US);
        if (echoDuration == 0)
        {
            return false;
        }

        distanceCm = echoDuration * 0.0343f / 2.0f + Setting::distanceCalibrationOffsetCm();
        if (distanceCm <= 0.0f)
            distanceCm = 0.1f;
        return true;
    }

    inline unsigned long beepIntervalForDistance(float distanceCm)
    {
        const float alertDistance = Setting::distanceAlertThresholdCm();
        const float clearDistance = alertDistance + 20.0f;
        if (distanceCm <= alertDistance)
        {
            return FAST_BEEP_INTERVAL_MS;
        }
        if (distanceCm >= clearDistance)
        {
            return SLOW_BEEP_INTERVAL_MS;
        }

        const float distanceRatio = (distanceCm - alertDistance) / 20.0f;
        return FAST_BEEP_INTERVAL_MS +
               static_cast<unsigned long>(distanceRatio *
                                          (SLOW_BEEP_INTERVAL_MS - FAST_BEEP_INTERVAL_MS));
    }

    inline void updateDisplay()
    {
        static unsigned long lastMeasurementAt = 0;
        static unsigned long lastDisplayAt = 0;
        static unsigned long lastBeepAt = 0;
        static bool hasMeasured = false;
        static bool hasDisplayed = false;
        static bool hasBeeped = false;
        static bool hasValidDistance = false;
        static float latestDistanceCm = 0.0f;
        static float minimumDistanceCm = 0.0f;
        static float maximumDistanceCm = 0.0f;
        static uint16_t history[HISTORY_SAMPLE_COUNT] = {};
        static uint8_t historyCount = 0;
        static uint8_t nextHistoryIndex = 0;
        static uint8_t viewIndex = 0;
        static uint8_t lastRenderedView = 255;

        const unsigned long now = millis();
        const int encoderDirection = getEncoderDirection();
        if (encoderDirection != 0)
        {
            viewIndex = static_cast<uint8_t>((viewIndex + 3 + encoderDirection) % 3);
            lastRenderedView = 255;
        }

        if (!hasMeasured || now - lastMeasurementAt >= MEASUREMENT_INTERVAL_MS)
        {
            lastMeasurementAt = now;
            hasMeasured = true;

            hasValidDistance = readDistanceCm(latestDistanceCm);
            if (hasValidDistance)
            {
                if (historyCount == 0)
                {
                    minimumDistanceCm = latestDistanceCm;
                    maximumDistanceCm = latestDistanceCm;
                }
                else
                {
                    if (latestDistanceCm < minimumDistanceCm)
                        minimumDistanceCm = latestDistanceCm;
                    if (latestDistanceCm > maximumDistanceCm)
                        maximumDistanceCm = latestDistanceCm;
                }

                history[nextHistoryIndex] = static_cast<uint16_t>(
                    latestDistanceCm > 65535.0f ? 65535.0f : latestDistanceCm);
                nextHistoryIndex = (nextHistoryIndex + 1) % HISTORY_SAMPLE_COUNT;
                if (historyCount < HISTORY_SAMPLE_COUNT)
                    ++historyCount;
            }
        }

        if (hasValidDistance)
        {
            const unsigned long beepInterval = beepIntervalForDistance(latestDistanceCm);
            if ((!hasBeeped || now - lastBeepAt >= beepInterval) && !buzzer.isPlaying())
            {
                buzzer.playOnceTone(NOTE_C6, 50);
                lastBeepAt = now;
                hasBeeped = true;
            }
        }
        else
        {
            hasBeeped = false;
        }

        if (InputManager::consumeShortPress() && hasValidDistance)
        {
            minimumDistanceCm = latestDistanceCm;
            maximumDistanceCm = latestDistanceCm;
            historyCount = 0;
            nextHistoryIndex = 0;
            lastRenderedView = 255;
        }

        if (lastRenderedView != viewIndex || !hasDisplayed ||
            now - lastDisplayAt >= DISPLAY_INTERVAL_MS)
        {
            lastDisplayAt = now;
            hasDisplayed = true;
            lastRenderedView = viewIndex;

            if (viewIndex == 2)
            {
                if (!hasValidDistance || historyCount == 0)
                {
                    oled.DrawMessagePage("Distance History", "No measurement", "Check sensor",
                                         "Rotary: view");
                    return;
                }

                uint16_t orderedHistory[HISTORY_SAMPLE_COUNT];
                const uint8_t firstIndex =
                    (nextHistoryIndex + HISTORY_SAMPLE_COUNT - historyCount) % HISTORY_SAMPLE_COUNT;
                for (uint8_t i = 0; i < historyCount; ++i)
                    orderedHistory[i] = history[(firstIndex + i) % HISTORY_SAMPLE_COUNT];
                oled.DrawDistanceHistory(orderedHistory, historyCount,
                                         Setting::distanceAlertThresholdCm(), GRAPH_MAX_DISTANCE_CM,
                                         static_cast<uint16_t>(latestDistanceCm));
                return;
            }

            if (!hasValidDistance)
            {
                oled.DrawMessagePage("Distance", "Out Of Range", "Rotary: view", "Hold: exit");
                return;
            }

            if (viewIndex == 0)
            {
                char distanceText[16];
                snprintf(distanceText, sizeof(distanceText), "%.1f cm", latestDistanceCm);
                char thresholdText[24];
                snprintf(thresholdText, sizeof(thresholdText), "Alert at %u cm",
                         static_cast<unsigned int>(Setting::distanceAlertThresholdCm()));
                oled.DrawMessagePage("Distance", distanceText, thresholdText, "Rotary: view");
            }
            else
            {
                char rangeText[24];
                snprintf(rangeText, sizeof(rangeText), "%.1f - %.1f cm", minimumDistanceCm,
                         maximumDistanceCm);
                oled.DrawMessagePage("Min / Max", rangeText, "Press: reset range", "Rotary: graph");
            }
        }
    }
} // namespace DistanceMeasure

#endif