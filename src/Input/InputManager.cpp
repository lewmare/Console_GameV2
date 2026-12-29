#include "Input/InputManager.h"

namespace InputManager
{
    ButtonEvents buttonEvents;
}

namespace InputManagerDetail
{
    RotaryEncoderState rotaryEncoder;
    volatile int32_t encoderPosition = 0;
    int32_t lastEncoderPosition = 0;
    portMUX_TYPE encoderMux = portMUX_INITIALIZER_UNLOCKED;
    const int8_t encoderTransitionTable[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};
    InputManager::Button primaryButton;
} // namespace InputManagerDetail
