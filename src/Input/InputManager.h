#pragma once

#include <Arduino.h>
#include <stdint.h>

namespace InputManager
{

    struct ButtonEvents
    {
        bool pressed = false;
        bool released = false;
        bool shortPress = false;
        bool longPress = false;
    };

    extern ButtonEvents buttonEvents;

    inline bool consumeShortPress()
    {
        if (!buttonEvents.shortPress)
            return false;

        buttonEvents.shortPress = false;
        return true;
    }

    inline bool consumeLongPress()
    {
        if (!buttonEvents.longPress)
            return false;

        buttonEvents.longPress = false;
        return true;
    }

    class Button
    {
      public:
        void begin(uint8_t pin, bool activeLow = true, uint32_t debounceMs = 25,
                   uint32_t longPressMs = 1000, bool useInternalPullup = false)
        {
            pin_ = pin;
            activeLow_ = activeLow;
            debounceMs_ = debounceMs;
            longPressMs_ = longPressMs;
            initialized_ = true;

            pinMode(pin_, useInternalPullup ? INPUT_PULLUP : INPUT);

            const uint32_t now = millis();
            rawPressed_ = readPressed();
            stablePressed_ = rawPressed_;
            rawChangedAt_ = now;
            pressedAt_ = stablePressed_ ? now : 0;
            longPressSent_ = false;
            suppressEventsUntilRelease_ = false;
        }

        ButtonEvents update()
        {
            ButtonEvents events;
            if (!initialized_)
            {
                return events;
            }

            const uint32_t now = millis();
            const bool currentRawState = readPressed();
            if (currentRawState != rawPressed_)
            {
                rawPressed_ = currentRawState;
                rawChangedAt_ = now;
            }

            if (rawPressed_ != stablePressed_ && now - rawChangedAt_ >= debounceMs_)
            {
                stablePressed_ = rawPressed_;
                if (stablePressed_)
                {
                    pressedAt_ = now;
                    longPressSent_ = false;
                    events.pressed = true;
                }
                else
                {
                    events.released = true;
                    events.shortPress = !longPressSent_ && !suppressEventsUntilRelease_;
                    suppressEventsUntilRelease_ = false;
                }
            }

            if (stablePressed_ && !longPressSent_ && !suppressEventsUntilRelease_ &&
                now - pressedAt_ >= longPressMs_)
            {
                longPressSent_ = true;
                events.longPress = true;
            }

            return events;
        }

        bool isPressed() const
        {
            return stablePressed_;
        }

        bool isInitialized() const
        {
            return initialized_;
        }

        void suppressEventsUntilRelease()
        {
            if (stablePressed_)
                suppressEventsUntilRelease_ = true;
        }

        uint8_t pin() const
        {
            return pin_;
        }

      private:
        bool readPressed() const
        {
            const int level = digitalRead(pin_);
            return activeLow_ ? level == LOW : level == HIGH;
        }

        uint8_t pin_ = 0;
        bool activeLow_ = true;
        bool initialized_ = false;
        bool rawPressed_ = false;
        bool stablePressed_ = false;
        bool longPressSent_ = false;
        bool suppressEventsUntilRelease_ = false;
        uint32_t debounceMs_ = 25;
        uint32_t longPressMs_ = 1000;
        uint32_t rawChangedAt_ = 0;
        uint32_t pressedAt_ = 0;
    };

} // namespace InputManager

namespace InputManagerDetail
{

    struct RotaryEncoderState
    {
        uint8_t clkPin = 0;
        uint8_t dtPin = 0;
        uint8_t switchPin = 0;
        uint8_t lastAB = 0;
        int8_t transitionSum = 0;
        bool initialized = false;
    };

    extern RotaryEncoderState rotaryEncoder;
    extern volatile int32_t encoderPosition;
    extern int32_t lastEncoderPosition;
    extern portMUX_TYPE encoderMux;
    extern const int8_t encoderTransitionTable[16];
    extern InputManager::Button primaryButton;

} // namespace InputManagerDetail

inline void ISR_ReadEncoder()
{
    using namespace InputManagerDetail;

    const uint8_t currentAB = static_cast<uint8_t>((digitalRead(rotaryEncoder.clkPin) << 1) |
                                                   digitalRead(rotaryEncoder.dtPin));

    portENTER_CRITICAL_ISR(&encoderMux);
    const uint8_t previousAB = rotaryEncoder.lastAB;
    rotaryEncoder.lastAB = currentAB;

    const uint8_t transitionIndex = static_cast<uint8_t>((previousAB << 2) | currentAB);
    rotaryEncoder.transitionSum += encoderTransitionTable[transitionIndex];

    if (rotaryEncoder.transitionSum >= 4)
    {
        ++encoderPosition;
        rotaryEncoder.transitionSum = 0;
    }
    else if (rotaryEncoder.transitionSum <= -4)
    {
        --encoderPosition;
        rotaryEncoder.transitionSum = 0;
    }
    portEXIT_CRITICAL_ISR(&encoderMux);
}

static inline void initInputRotary(uint8_t pinCLK, uint8_t pinDT, uint8_t pinSW)
{
    using namespace InputManagerDetail;

    rotaryEncoder.clkPin = pinCLK;
    rotaryEncoder.dtPin = pinDT;
    rotaryEncoder.switchPin = pinSW;

    pinMode(pinCLK, INPUT_PULLUP);
    pinMode(pinDT, INPUT_PULLUP);
    rotaryEncoder.lastAB = static_cast<uint8_t>((digitalRead(pinCLK) << 1) | digitalRead(pinDT));
    rotaryEncoder.transitionSum = 0;
    rotaryEncoder.initialized = true;

    attachInterrupt(digitalPinToInterrupt(pinCLK), ISR_ReadEncoder, CHANGE);
    attachInterrupt(digitalPinToInterrupt(pinDT), ISR_ReadEncoder, CHANGE);
}

static inline int getEncoderPos()
{
    using namespace InputManagerDetail;

    portENTER_CRITICAL(&encoderMux);
    const int32_t position = encoderPosition;
    portEXIT_CRITICAL(&encoderMux);
    return static_cast<int>(position);
}

static inline int getEncoderDirection()
{
    using namespace InputManagerDetail;

    const int32_t currentPosition = getEncoderPos();
    int direction = 0;
    if (currentPosition > lastEncoderPosition)
    {
        direction = 1;
    }
    else if (currentPosition < lastEncoderPosition)
    {
        direction = -1;
    }

    lastEncoderPosition = currentPosition;
    return direction;
}

static inline void resetEncoderPos()
{
    using namespace InputManagerDetail;

    portENTER_CRITICAL(&encoderMux);
    encoderPosition = 0;
    rotaryEncoder.transitionSum = 0;
    if (rotaryEncoder.initialized)
    {
        rotaryEncoder.lastAB = static_cast<uint8_t>((digitalRead(rotaryEncoder.clkPin) << 1) |
                                                    digitalRead(rotaryEncoder.dtPin));
    }
    else
    {
        rotaryEncoder.lastAB = 0;
    }
    portEXIT_CRITICAL(&encoderMux);
    lastEncoderPosition = 0;
}

static inline void initInputButton(uint8_t pinButton, bool activeLow = true,
                                   uint32_t debounceMs = 25, uint32_t longPressMs = 1000,
                                   bool useInternalPullup = false)
{
    InputManagerDetail::primaryButton.begin(pinButton, activeLow, debounceMs, longPressMs,
                                            useInternalPullup);
}

static inline InputManager::ButtonEvents updateInputButton(InputManager::Button &button)
{
    return button.update();
}

static inline void ButtonUpdate(uint8_t pinButton, void (*callback)() = nullptr,
                                void (*longPressCallback)() = nullptr)
{
    using namespace InputManagerDetail;

    if (!primaryButton.isInitialized() || primaryButton.pin() != pinButton)
    {
        primaryButton.begin(pinButton);
    }

    InputManager::buttonEvents = primaryButton.update();
    if (callback != nullptr && InputManager::consumeShortPress())
    {
        callback();
    }
    if (longPressCallback != nullptr && InputManager::consumeLongPress())
    {
        longPressCallback();
    }
}
