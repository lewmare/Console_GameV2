#ifndef CONFIG_H
#define CONFIG_H

// PIN VAR

// ROTARY
#define PIN_CLK 16
#define PIN_DT 17
#define PIN_SW 15
// BUZZER
#define PIN_BUZZER 12

// BUTTON

#define PIN_BUTTON_1 4

// IR

#define PIN_IR_RX 14
#define PIN_IR_TX 13

// ULTRASONIC SENSOR

#define Trig 32
#define Echo 33

// BATTERY

#define BATTERY 34
#define R1 94000
#define R2 93000

// GENERAL VAR
constexpr uint8_t LOW_BATTERY_WARNING_PERCENT = 15;

constexpr const char *listMenu[] = {"Wifi Scanning", "IR Clone",          "Distance",   "Settings",
                                    "Game",          "Bluetooth Control", "Diagnostics",
                                    "OTA Update"};

constexpr int numOfMenu = sizeof(listMenu) / sizeof(listMenu[0]);

#endif
