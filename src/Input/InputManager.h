#pragma once

#include <Arduino.h>

namespace InputManagerDetail
{

  struct RotaryEncoderState
  {
    uint8_t clkPin;
    uint8_t dtPin;
    uint8_t switchPin;
    unsigned long lastChangeTime = 0;
    byte lastAB = 0;
  };

  static RotaryEncoderState rotaryEncoder;
  static volatile int encoderPosition = 0;
  constexpr unsigned long debounceIntervalMs = 2;

  bool Button_1_Pressed = false;
  static unsigned long lastButtonPressTime = 0;
  static const unsigned long buttonDebounceIntervalMs = 300;

} // namespace InputManagerDetail

static inline void ISR_ReadEncoder()
{
  using namespace InputManagerDetail;

  const unsigned long now = millis();
  if (now - rotaryEncoder.lastChangeTime < debounceIntervalMs)
  {
    return;
  }

  rotaryEncoder.lastChangeTime = now;
  const byte currentAB =
      (digitalRead(rotaryEncoder.clkPin) << 1) | digitalRead(rotaryEncoder.dtPin);

  if (currentAB != rotaryEncoder.lastAB)
  {
    if (rotaryEncoder.lastAB == 0b00 && currentAB == 0b10)
    {
      ++encoderPosition;
    }
    else if (rotaryEncoder.lastAB == 0b00 && currentAB == 0b01)
    {
      --encoderPosition;
    }

    rotaryEncoder.lastAB = currentAB;
  }
}

static inline void initInputRotary(uint8_t pinCLK, uint8_t pinDT, uint8_t pinSW)
{
  using namespace InputManagerDetail;

  rotaryEncoder.clkPin = pinCLK;
  rotaryEncoder.dtPin = pinDT;
  rotaryEncoder.switchPin = pinSW;

  pinMode(pinCLK, INPUT);
  pinMode(pinDT, INPUT);

  rotaryEncoder.lastAB = (digitalRead(pinCLK) << 1) | digitalRead(pinDT);

  attachInterrupt(digitalPinToInterrupt(pinCLK), ISR_ReadEncoder, CHANGE);
  attachInterrupt(digitalPinToInterrupt(pinDT), ISR_ReadEncoder, CHANGE);
}

static inline int getEncoderPos()
{
  return InputManagerDetail::encoderPosition;
}

static inline void initInputButton(uint8_t pinButton)
{
  pinMode(pinButton, INPUT);
}

static inline void ButtonUpdate(uint8_t pinButton, void (*callback)())
{

  using namespace InputManagerDetail;

  unsigned long now = millis();
  if (now - lastButtonPressTime < buttonDebounceIntervalMs)
  {
    return;
  }

  bool currentState = digitalRead(pinButton) == LOW;

  if (currentState == LOW && !Button_1_Pressed)
  {
    Button_1_Pressed = true;
  }

  if (currentState == HIGH && Button_1_Pressed)
  {
    Button_1_Pressed = false;
    callback();
  }
}
