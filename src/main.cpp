#include <Arduino.h>
#include <U8g2lib.h>

#include "Config/Config.h"

#include "Input/InputManager.h"

#include "Display/DisplayLogic.h"

#include "Buzzer/BuzzerEngine.h"
#include "Buzzer/BuzzerNote.h"

BuzzerEngine buzzer;
// Declaration

void ReadRotary();
void DrawDisplay(int n);

void setup() {
  Serial.begin(115200);

  u8g2.begin();

  buzzer.init(PIN_BUZZER, 100, 0);

  initInputRotary(PIN_CLK,PIN_DT,PIN_SW);

  DrawDisplay(0);
}

void loop() {

  buzzer.update();

  if (OLED_VAL != counterPos) {

    if (OLED_VAL < counterPos)
      buzzer.playOnceTone(NOTE_E6, 50);
    else
      buzzer.playOnceTone(NOTE_A4, 50);

    OLED_VAL = counterPos;
    DrawDisplay(OLED_VAL);
  }
}

void DrawDisplay(int n) {
  char buf[8];

  u8g2.clearBuffer();

  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 9, "ROTARY ENCODER");
  u8g2.drawHLine(0, 12, 128);

  u8g2.setFont(u8g2_font_logisoso24_tn);
  itoa(n, buf, 10);
  int x = (128 - u8g2.getStrWidth(buf)) / 2;
  u8g2.drawStr(x, 43, buf);

  u8g2.drawFrame(0, 47, 128, 8);
  int W_Bar = map(n, MIN_VAL, MAX_VAL, 0, 124);
  u8g2.drawBox(2, 49, W_Bar, 4);

  u8g2.sendBuffer();
}
