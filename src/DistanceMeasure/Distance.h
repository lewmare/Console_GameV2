#ifndef DISTANCE_H
#define DISTANCE_H

#include "Runtime.h"

namespace DistanceMeasure
{
    constexpr unsigned long ECHO_TIMEOUT_US = 30000UL;
    constexpr unsigned long MEASUREMENT_INTERVAL_MS = 100UL;
    constexpr unsigned long DISPLAY_INTERVAL_MS = 250UL;
    constexpr float NEAR_DISTANCE_CM = 10.0f;
    constexpr float FAR_DISTANCE_CM = 30.0f;
    constexpr unsigned long FAST_BEEP_INTERVAL_MS = 250UL;
    constexpr unsigned long SLOW_BEEP_INTERVAL_MS = 2500UL;

    inline void begin()
    {
        pinMode(Trig, OUTPUT);
        pinMode(Echo, INPUT);
        digitalWrite(Trig, LOW);
    }

    inline bool readDistanceCm(float &distanceCm)
    {
        digitalWrite(Trig, LOW);
        delayMicroseconds(2);
        digitalWrite(Trig, HIGH);
        delayMicroseconds(10);
        digitalWrite(Trig, LOW);

        const unsigned long echoDuration = pulseIn(Echo, HIGH, ECHO_TIMEOUT_US);
        if (echoDuration == 0)
        {
            return false;
        }

        distanceCm = echoDuration * 0.0343f / 2.0f;
        return true;
    }

    inline unsigned long beepIntervalForDistance(float distanceCm)
    {
        if (distanceCm <= NEAR_DISTANCE_CM)
        {
            return FAST_BEEP_INTERVAL_MS;
        }
        if (distanceCm >= FAR_DISTANCE_CM)
        {
            return SLOW_BEEP_INTERVAL_MS;
        }

        const float distanceRatio =
            (distanceCm - NEAR_DISTANCE_CM) /
            (FAR_DISTANCE_CM - NEAR_DISTANCE_CM);
        return FAST_BEEP_INTERVAL_MS +
               static_cast<unsigned long>(
                   distanceRatio *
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

        const unsigned long now = millis();
        if (!hasMeasured || now - lastMeasurementAt >= MEASUREMENT_INTERVAL_MS)
        {
            lastMeasurementAt = now;
            hasMeasured = true;

            hasValidDistance = readDistanceCm(latestDistanceCm);
        }

        if (hasValidDistance)
        {
            const unsigned long beepInterval =
                beepIntervalForDistance(latestDistanceCm);
            if ((!hasBeeped || now - lastBeepAt >= beepInterval) &&
                !buzzer.isPlaying())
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

        if (!hasDisplayed || now - lastDisplayAt >= DISPLAY_INTERVAL_MS)
        {
            lastDisplayAt = now;
            hasDisplayed = true;

            if (hasValidDistance)
            {
                char distanceText[16];
                snprintf(distanceText, sizeof(distanceText), " %.1f cm",
                         latestDistanceCm);
                oled.DrawMessagePage("Distance", distanceText,
                                     "Press to return");
            }
            else
            {
                oled.DrawMessagePage("Distance", "Out Of Range",
                                     "press to return");
            }
        }
    }
}

#endif