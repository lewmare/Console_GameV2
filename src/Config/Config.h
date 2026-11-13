#ifndef CONFIG_H
#define CONFIG_H

//PIN VAR

//ROTARY
#define PIN_CLK 16
#define PIN_DT 14
#define PIN_SW 15
//BUZZER
#define PIN_BUZZER 17

//BUTTON

#define PIN_BUTTON_1 15

//GENERAL VAR

const uint8_t MIN_VAL = 0;
const uint8_t MAX_VAL = 100;

const char* listMenu[] = {
    "Wifi Scanning",
    "IR Clone",
    "Distance",
    "Settings"
};

const int numOfMenu = sizeof(listMenu) / sizeof(listMenu[0]);

byte indeksMenu = 0;
byte prevIndeksMenu = 0;

// OLED

uint8_t OLED_VAL = 0;

#endif
