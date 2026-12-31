#include "NRF24/NRF24Menu.h"

#include "Runtime.h"
#include "NRF24/NRF24WaterPlant.h"
#include "NRF24/NRF24Spectrum.h"

namespace NRF24Menu
{
    namespace
    {
        constexpr const char *ITEMS[] = {"Water Plant", "Spectrum Scan"};
        constexpr uint8_t ITEM_COUNT = sizeof(ITEMS) / sizeof(ITEMS[0]);

        uint8_t selectedIndex = 0;
        uint8_t previousIndex = 0;
    }

    State state = State::Idle;
    bool active = false;

    bool isActive()
    {
        return active;
    }

    void enter()
    {
        active = true;
        selectedIndex = 0;
        previousIndex = 0;
        state = State::Idle;
        getEncoderDirection();
        oled.DrawMenu(ITEMS[0], ITEMS[ITEM_COUNT - 1], ITEMS[1], 0, ITEM_COUNT);
    }

    void exit()
    {
        active = false;
        NRF24WaterPlant::reset();
        NRF24Spectrum::reset();
        state = State::Idle;
    }

    void handleShortPress(uint8_t encoderOrigin)
    {
        (void)encoderOrigin;

        if (active)
        {
            if (!InputManager::consumeShortPress())
                return;

            active = false;
            if (selectedIndex == 0)
            {
                state = State::WaterPlant;
                if (NRF24WaterPlant::sendSignal() == NRF24WaterPlant::PAYLOAD_LENGTH)
                {
                    NRF24WaterPlant::drawMessage(NRF24WaterPlant::DisplayMessage::SignalSent);
                    buzzer.playOnceTone(NOTE_G7, 70);
                }
                else
                {
                    NRF24WaterPlant::drawMessage(NRF24WaterPlant::DisplayMessage::SendFailed);
                    buzzer.playOnceTone(NOTE_C5, 100);
                }
            }
            else
            {
                state = State::Spectrum;
                NRF24Spectrum::enter();
                buzzer.playOnceTone(NOTE_G7, 70);
            }
            return;
        }

        if (!InputManager::consumeShortPress())
            return;

        if (state == State::WaterPlant)
        {
            if (NRF24WaterPlant::sendSignal() == NRF24WaterPlant::PAYLOAD_LENGTH)
            {
                NRF24WaterPlant::drawMessage(NRF24WaterPlant::DisplayMessage::SignalSent);
                buzzer.playOnceTone(NOTE_G7, 70);
            }
            else
            {
                NRF24WaterPlant::drawMessage(NRF24WaterPlant::DisplayMessage::SendFailed);
                buzzer.playOnceTone(NOTE_C5, 100);
            }
        }
    }

    void update(uint8_t encoderOrigin)
    {
        switch (NRF24WaterPlant::pollActiveStatus())
        {
        case NRF24WaterPlant::StatusPollResult::Active:
            NRF24WaterPlant::drawMessage(NRF24WaterPlant::DisplayMessage::Active);
            buzzer.playOnceTone(NOTE_G7, 70);
            return;
        case NRF24WaterPlant::StatusPollResult::Timeout:
            NRF24WaterPlant::drawMessage(NRF24WaterPlant::DisplayMessage::Timeout);
            buzzer.playOnceTone(NOTE_C5, 100);
            return;
        default:
            break;
        }

        if (active)
        {
            getEncoderDirection();
            selectedIndex = getNavPos_BasedOnEncoder(getEncoderPos(), encoderOrigin, ITEM_COUNT);
            if (previousIndex == selectedIndex)
                return;

            previousIndex = selectedIndex;
            const uint8_t previous = (selectedIndex + ITEM_COUNT - 1) % ITEM_COUNT;
            const uint8_t next = (selectedIndex + 1) % ITEM_COUNT;
            oled.DrawMenu(ITEMS[selectedIndex], ITEMS[previous], ITEMS[next], selectedIndex,
                          ITEM_COUNT);
            buzzer.playOnceTone(NOTE_A6, 15);
            return;
        }

        if (state == State::Spectrum)
        {
            NRF24Spectrum::update();
            NRF24Spectrum::drawPage();
        }
    }
} // namespace NRF24Menu
