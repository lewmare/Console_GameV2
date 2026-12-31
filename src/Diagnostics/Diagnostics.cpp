#include "Diagnostics/Diagnostics.h"

#include "Runtime.h"
#include "Battery.h"
#include "DistanceMeasure/Distance.h"
#include "IR/IR_Clone.h"
#include "NRF24/NRF24Manager.h"

namespace DeviceDiagnostics
{
    namespace
    {
        constexpr uint8_t PAGE_COUNT = 6;

        enum class TestState : uint8_t
        {
            Untested,
            Testing,
            Passed,
            Failed
        };

        struct DiagnosticsState
        {
            uint8_t selectedPage = 0;
            uint8_t lastRenderedPage = 255;
            bool oledTested = false;
            bool oledPassed = false;
            TestState rotary = TestState::Untested;
            TestState mainButton = TestState::Untested;
            TestState buzzer = TestState::Untested;
            TestState distance = TestState::Untested;
            TestState ir = TestState::Untested;
            TestState nrf24 = TestState::Untested;
            TestState wifi = TestState::Untested;
            int32_t encoderBaseline = 0;
        };

        DiagnosticsState state;

        const char *testStateText(TestState test)
        {
            switch (test)
            {
            case TestState::Passed:
                return "PASS";
            case TestState::Failed:
                return "FAIL";
            default:
                return "UNTESTED";
            }
        }

        void drawCurrentPage()
        {
            char line1[24];
            char line2[24];
            char line3[24];

            switch (state.selectedPage)
            {
            case 0:
                snprintf(line1, sizeof(line1), "Battery: %u%%",
                         static_cast<unsigned int>(readBattery()));
                snprintf(line2, sizeof(line2), "Free heap: %lu KB",
                         static_cast<unsigned long>(ESP.getFreeHeap() / 1024));
                strlcpy(line3, WiFi.status() == WL_CONNECTED ? "WiFi: connected" : "WiFi: offline",
                        sizeof(line3));
                oled.DrawMessagePage("Device Status", line1, line2, line3);
                break;

            case 1:
                strlcpy(line1,
                        state.rotary == TestState::Passed ? "Rotary: PASS"
                        : state.rotary == TestState::Failed ? "Rotary: FAIL"
                                                            : "Turn rotary encoder",
                        sizeof(line1));
                strlcpy(line2,
                        state.mainButton == TestState::Passed ? "Button: PASS"
                        : state.mainButton == TestState::Failed ? "Button: FAIL"
                                                                : "Press main button",
                        sizeof(line2));
                strlcpy(line3,
                        state.buzzer == TestState::Passed ? "Buzzer: PASS"
                                                          : "Press: test buzzer",
                        sizeof(line3));
                oled.DrawMessagePage("Input Test", line1, line2, line3);
                break;

            case 2:
            {
                float distanceCm = 0.0f;
                bool valid = DistanceMeasure::readDistanceCm(distanceCm);
                state.distance = valid ? TestState::Passed : TestState::Failed;
                snprintf(line1, sizeof(line1), valid ? "Distance: %.1f cm" : "Distance: no echo",
                         valid ? distanceCm : 0.0f);
                strlcpy(line2, "Ultrasonic test", sizeof(line2));
                strlcpy(line3, testStateText(state.distance), sizeof(line3));
                oled.DrawMessagePage("Sensor Test", line1, line2, line3);
                break;
            }

            case 3:
                strlcpy(line1,
                        state.ir == TestState::Passed ? "IR: PASS"
                        : state.ir == TestState::Failed ? "IR: FAIL"
                                                         : "Press: test IR TX",
                        sizeof(line1));
                strlcpy(line2, "IR RX/TX hardware", sizeof(line2));
                strlcpy(line3, "Hold: exit", sizeof(line3));
                oled.DrawMessagePage("IR Hardware", line1, line2, line3);
                break;

            case 4:
                strlcpy(line1,
                        state.nrf24 == TestState::Passed ? "nRF24: PASS"
                        : state.nrf24 == TestState::Failed ? "nRF24: FAIL"
                                                           : "Press: test nRF24",
                        sizeof(line1));
                snprintf(line2, sizeof(line2), "Status: %s", NRF24Manager::ready ? "initialized" : "offline");
                strlcpy(line3, "Hold: exit", sizeof(line3));
                oled.DrawMessagePage("nRF24 Hardware", line1, line2, line3);
                break;

            default:
                strlcpy(line1, state.oledTested
                                   ? (state.oledPassed ? "OLED: PASS" : "OLED: FAIL")
                                   : "OLED: press to test",
                        sizeof(line1));
                strlcpy(line2, "WiFi & OLED", sizeof(line2));
                snprintf(line3, sizeof(line3), "WiFi: %s", testStateText(state.wifi));
                oled.DrawMessagePage("Display / WiFi", line1, line2, line3);
                break;
            }

            state.lastRenderedPage = state.selectedPage;
        }

        bool anyFailed()
        {
            return state.rotary == TestState::Failed || state.mainButton == TestState::Failed ||
                   state.buzzer == TestState::Failed || state.distance == TestState::Failed ||
                   state.ir == TestState::Failed || state.nrf24 == TestState::Failed ||
                   state.wifi == TestState::Failed || (state.oledTested && !state.oledPassed);
        }

        void testInputPage()
        {
            if (InputManagerDetail::primaryButton.isInitialized())
                state.mainButton = TestState::Passed;
            else
                state.mainButton = TestState::Failed;

            if (InputManagerDetail::rotaryEncoder.initialized)
                state.rotary = TestState::Passed;

            state.buzzer = TestState::Passed;
            buzzer.playOnceTone(NOTE_G7, 100);
        }

        void testIR()
        {
            IRClone::begin(PIN_IR_RX, PIN_IR_TX);
            state.ir = IRClone::manager.beginSend(1) == IR_SEND_PENDING
                           ? TestState::Passed
                           : TestState::Failed;
        }

        void testNRF24()
        {
            NRF24Manager::deinit();
            state.nrf24 = NRF24Manager::begin() ? TestState::Passed : TestState::Failed;
        }

        void testOLEDAndWiFi()
        {
            state.oledTested = true;
            state.oledPassed = true;

            const wl_status_t status = WiFi.status();
            state.wifi = (status == WL_CONNECTED || status == WL_IDLE_STATUS)
                             ? TestState::Passed
                             : TestState::Failed;
        }
    }

    void enter()
    {
        state = {};
        state.lastRenderedPage = 255;
        state.encoderBaseline = getEncoderPos();
    }

    void exit()
    {
        NRF24Manager::deinit();
        state.lastRenderedPage = 255;
    }

    void handleShortPress(uint8_t encoderOrigin)
    {
        (void)encoderOrigin;
        if (!InputManager::consumeShortPress())
            return;

        switch (state.selectedPage)
        {
        case 1:
            testInputPage();
            break;
        case 3:
            testIR();
            break;
        case 4:
            testNRF24();
            break;
        case 5:
            testOLEDAndWiFi();
            break;
        default:
            buzzer.playOnceTone(NOTE_A6, 15);
            break;
        }

        state.lastRenderedPage = 255;
    }

    void update(uint8_t encoderOrigin)
    {
        if (state.rotary == TestState::Untested &&
            getEncoderPos() != state.encoderBaseline)
        {
            state.rotary = TestState::Passed;
            state.lastRenderedPage = 255;
        }

        state.selectedPage = getNavPos_BasedOnEncoder(getEncoderPos(), encoderOrigin, PAGE_COUNT);
        if (state.lastRenderedPage == state.selectedPage)
            return;
        drawCurrentPage();
    }
}
