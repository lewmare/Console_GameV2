#include <Arduino.h>
#include <U8g2lib.h>

#include "Buzzer/BuzzerEngine.h"
#include "Buzzer/BuzzerNote.h"

U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE); // OLED Display

BuzzerEngine buzzer;

// GENERAL VAR

const uint8_t MIN_VAL = 0;
const uint8_t MAX_VAL = 100;

// OLED VAR

uint8_t OLED_VAL = 0;

// ROTARY VAR

#define PIN_CLK 16
#define PIN_DT 14

const uint8_t db_ROTARY = 4;
unsigned long lastTimeROTARY = 0;

int counterPos = 0;

byte lastAB_ROTARY;

// BUZZER VAR

#define PIN_BUZZER 17

// Declaration

void ReadRotary();
void DrawDisplay(int n);

void setup() {
  Serial.begin(115200);

  u8g2.begin();

  buzzer.init(PIN_BUZZER, 100, 0);

  pinMode(PIN_CLK, INPUT);
  pinMode(PIN_DT, INPUT);

  lastAB_ROTARY = (digitalRead(PIN_CLK) << 1) | digitalRead(PIN_DT);

  DrawDisplay(0);
}

void loop() {

  buzzer.update();

  ReadRotary();
  if (OLED_VAL != counterPos) {

    if (OLED_VAL < counterPos)
      buzzer.playOnceTone(NOTE_E6, 50);
    else
      buzzer.playOnceTone(NOTE_A4, 50);

    OLED_VAL = counterPos;
    DrawDisplay(OLED_VAL);
  }
}

void ReadRotary() {

  unsigned long nowTime = millis();

  if (nowTime - lastTimeROTARY >= db_ROTARY) {
    lastTimeROTARY = nowTime;

    byte nowAB_ROTARY = (digitalRead(PIN_CLK) << 1) | digitalRead(PIN_DT);

    if (nowAB_ROTARY != lastAB_ROTARY) {

      // LOGIC CHECKING
      if ((lastAB_ROTARY == 0b00 && nowAB_ROTARY == 0b10) &&
          counterPos < MAX_VAL) {
        counterPos++;
        Serial.print("Rotate Right >> ");
        Serial.println(counterPos);
      } else if ((lastAB_ROTARY == 0b00 && nowAB_ROTARY == 0b01) &&
                 counterPos > MIN_VAL) {
        counterPos--;
        Serial.print("Rotate left << ");
        Serial.println(counterPos);
      }
      lastAB_ROTARY = nowAB_ROTARY;
    }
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
