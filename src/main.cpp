#include <Arduino.h>
#include <U8g2lib.h>

#include "Config/Config.h"

#include "Input/InputManager.h"

#include "Display/DisplayLogic.h"

#include "Buzzer/BuzzerEngine.h"
#include "Buzzer/BuzzerNote.h"

BuzzerEngine buzzer;
OLEDManager oled;

#include "Logic.h"

void setup() {
  Serial.begin(115200);

  oled.begin(Menu);

  buzzer.init(PIN_BUZZER, 100, 0);
  initInputRotary(PIN_CLK,PIN_DT,PIN_SW);
  initInputButton(PIN_BUTTON_1);

  oled.UpdateDisplay();
}

void loop() {
  buzzer.update();

  ConsoleLogic();

}
