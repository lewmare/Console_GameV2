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

//IR

#define PIN_IR_RX 13
#define PIN_IR_TX 4

// ULTRASONIC SENSOR

#define Trig 23
#define Echo 19

//BATTERY

#define BATTERY 32

//GENERAL VAR

constexpr const char *listMenu[] = {
    "Wifi Scanning",
    "IR Clone",
    "Distance",
    "Settings",
    "JetVector",
    "Bluetooth Scan"
};

constexpr int numOfMenu = sizeof(listMenu) / sizeof(listMenu[0]);

#endif
