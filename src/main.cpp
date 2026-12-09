#include <Arduino.h>

#include "Include.h"

BuzzerEngine buzzer;
OLEDManager oled;

#include "Wifi/WifiScan.h"

#include "IR/IR_Manager.h"
#include "IR/IR_Clone.h"

#include "DistanceMeasure/Distance.h"

#include "Game/JetVector.h"
#include "Setting/Setting.h"
#include "Bluetooth/BluetoothScan.h"

volatile BluetoothScanner::State BluetoothScanner::state = BluetoothScanner::State::Idle;
BLEScan *BluetoothScanner::bleScan = nullptr;
BluetoothScanner::DeviceInfo BluetoothScanner::devices[BluetoothScanner::MAX_DEVICES] = {};
uint8_t BluetoothScanner::deviceCount = 0;
uint32_t BluetoothScanner::scanStartedAt = 0;
volatile bool BluetoothScanner::displayHasDrawn = false;
bool BluetoothScanner::initialized = false;
portMUX_TYPE BluetoothScanner::resultsMux = portMUX_INITIALIZER_UNLOCKED;
BluetoothScanner::DeviceCallback BluetoothScanner::deviceCallback;

#include "Logic.h"

void setup()
{
  Serial.begin(115200);

  oled.begin(Menu);

  buzzer.init(PIN_BUZZER, 100, 0);
  Setting::begin();
  initInputRotary(PIN_CLK, PIN_DT, PIN_SW);
  initInputButton(PIN_BUTTON_1);

  IRClone::begin(PIN_IR_RX, PIN_IR_TX);
  DistanceMeasure::begin();
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  oled.setBatteryPercentage(readBattery());
  oled.UpdateDisplay(0);
}

void loop()
{
  buzzer.update();

  //static uint32_t last = micros();
  //uint32_t t = micros();
  //Serial.printf("loop: %lu us\n", t - last);
  //last = t;

  ConsoleLogic();
}
