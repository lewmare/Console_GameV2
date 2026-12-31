#include <Arduino.h>
#include <WiFi.h>

#include "Runtime.h"
#include "Battery.h"
#include "Setting/Setting.h"
#include "IR/IR_Clone.h"
#include "DistanceMeasure/Distance.h"
#include "App/ConsoleController.h"

BuzzerEngine buzzer;
OLEDManager oled;

namespace
{
    void initializeDisplay()
    {
        oled.begin();
    }

    void initializeSettingsAndInputs()
    {
        buzzer.init(PIN_BUZZER, 100, 0);
        Setting::begin();
        initInputRotary(PIN_CLK, PIN_DT, PIN_SW);
        initInputButton(PIN_BUTTON_1);
    }

    void initializeSensors()
    {
        IRClone::begin(PIN_IR_RX, PIN_IR_TX);
        DistanceMeasure::begin();
    }

    void initializeWifi()
    {
        WiFi.mode(WIFI_STA);
        WiFi.disconnect();
    }

    void drawInitialScreen()
    {
        oled.setBatteryPercentage(readBattery());
        oled.DrawMainMenu(0);
    }
} // namespace

void setup()
{
    Serial.begin(115200);

    initializeDisplay();
    initializeSettingsAndInputs();
    initializeSensors();
    initializeWifi();
    drawInitialScreen();
}

void loop()
{
    buzzer.update();
    ConsoleController::run();
}
