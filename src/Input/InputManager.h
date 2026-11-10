#ifndef INPUT_MANAGER_H
#define INPUT_MANAGER_H

struct RotaryEncoder {
    uint8_t pin_CLK;
    uint8_t pin_DT;
    uint8_t pin_SW;
    unsigned long lastTimeROTARY = 0;
    byte lastAB_ROTARY;
};

static RotaryEncoder encButton;

static volatile int counterPos = 0;
const uint8_t db = 2;

void ISR_ReadEncoder(){
    unsigned long nowTime = millis();

  if (nowTime - encButton.lastTimeROTARY >= db) {
    encButton.lastTimeROTARY = nowTime;

    byte nowAB_ROTARY = (digitalRead(encButton.pin_CLK) << 1) | digitalRead(encButton.pin_DT);

    if (nowAB_ROTARY != encButton.lastAB_ROTARY) {

      // LOGIC CHECKING
      if (encButton.lastAB_ROTARY == 0b00 && nowAB_ROTARY == 0b10){
        counterPos++;
        Serial.print("Rotate Right >> ");
        Serial.println(counterPos);
      } else if (encButton.lastAB_ROTARY == 0b00 && nowAB_ROTARY == 0b01) {
        counterPos--;
        Serial.print("Rotate left << ");
        Serial.println(counterPos);
      }
      encButton.lastAB_ROTARY = nowAB_ROTARY;
    }
  }
}

void initInputRotary(uint8_t pinCLK, uint8_t pinDT, uint8_t pinSW){
    encButton.pin_CLK  = pinCLK;
    encButton.pin_DT = pinDT;
    encButton.pin_SW = pinSW;

    pinMode(pinCLK, INPUT);
    pinMode(pinDT, INPUT);

    encButton.lastAB_ROTARY = (digitalRead(pinCLK) << 1) | digitalRead(pinDT);

    attachInterrupt(digitalPinToInterrupt(pinCLK), ISR_ReadEncoder, FALLING);

};

int getEncoderPos() {
    return counterPos;
};

#endif 