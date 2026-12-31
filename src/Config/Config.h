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

#define PIN_ULTRASONIC_TRIG 32
#define PIN_ULTRASONIC_ECHO 33

// Legacy aliases; source code should use the descriptive pin names above.
#define Trig PIN_ULTRASONIC_TRIG
#define Echo PIN_ULTRASONIC_ECHO

// BATTERY

#define PIN_BATTERY_ADC 34
#define BATTERY PIN_BATTERY_ADC
#define R1 94000
#define R2 93000

// OLED I2C

#define PIN_I2C_SDA 21
#define PIN_I2C_SCL 22
#define OLED_I2C_ADDRESS 0x3C

// nRF24L01

#define PIN_NRF_CE 27
#define PIN_NRF_CSN 26
#define PIN_NRF_SPI_SCK 18
#define PIN_NRF_SPI_MISO 19
#define PIN_NRF_SPI_MOSI 23
#define NRF_SPI_SPEED_HZ 19909090

// GENERAL VAR
constexpr uint8_t LOW_BATTERY_WARNING_PERCENT = 15;

constexpr const char *listMenu[] = {"Wifi Scanning", "IR Clone",          "Distance",   "Settings",
                                    "Game",          "Bluetooth Control", "NRF24 Control",
                                    "Diagnostics",   "OTA Update"};

constexpr int numOfMenu = sizeof(listMenu) / sizeof(listMenu[0]);

#endif
