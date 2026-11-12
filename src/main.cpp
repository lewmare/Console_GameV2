#include <Arduino.h>
#include <U8g2lib.h>

#include "Config/Config.h"

#include "Input/InputManager.h"

#include "Display/DisplayLogic.h"

#include "Buzzer/BuzzerEngine.h"
#include "Buzzer/BuzzerNote.h"

BuzzerEngine buzzer;
OLEDManager oled;

uint8_t modPositif(int value, int modulus) {
  int remainder = value % modulus;
  if (remainder < 0) {
    remainder += modulus;
  }
  return static_cast<uint8_t>(remainder);
}

void setup() {
  Serial.begin(115200);

  oled.begin(Menu);

  buzzer.init(PIN_BUZZER, 100, 0);
  initInputRotary(PIN_CLK,PIN_DT,PIN_SW);

  oled.UpdateDisplay();
}

void loop() {
  buzzer.update();

  indeksMenu = modPositif(getEncoderPos(), numOfMenu);

  if (indeksMenu != prevIndeksMenu) {
    prevIndeksMenu = indeksMenu;

    buzzer.playOnceTone(NOTE_A6, 15);

    oled.UpdateDisplay();
  }
}
