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

//GENERAL VAR

const uint8_t MIN_VAL = 0;
const uint8_t MAX_VAL = 100;

const char* listMenu[] = {
    "Wifi Scanning",
    "IR Clone",
    "Distance",
    "Settings",
    "JetVector"

};

const int numOfMenu = sizeof(listMenu) / sizeof(listMenu[0]);

byte indeksMenu = 0;
byte prevIndeksMenu = 0;

// OLED

uint8_t OLED_VAL = 0;

// ==================== WIFI SCANNER VARIABLES ====================
// Use WiFi.scanNetworks(true) = async, To not disturb buzzer
enum WifiScanState
{
    WIFI_IDLE,
    WIFI_SCANNING,
    WIFI_DONE
};

constexpr int WIFI_MAX_NETWORKS = 20;
constexpr int WIFI_SSID_MAX_LENGTH = 33;
int wifiNetworkCount = 0;
int wifiTotalNetworkCount = 0;
char wifiSSID[WIFI_MAX_NETWORKS][WIFI_SSID_MAX_LENGTH] = {};
int wifiRSSI[WIFI_MAX_NETWORKS] = {};
unsigned long lastWifiScan = 0;
unsigned long scanStartTime = 0;
WifiScanState wifiScanState = WIFI_IDLE;
const unsigned long WIFI_SCAN_INTERVAL = 16000;  // interval antar scan (ms)
const unsigned long WIFI_SCAN_TIMEOUT_MS = 16000; // timeout maksimal nunggu hasil

#endif
