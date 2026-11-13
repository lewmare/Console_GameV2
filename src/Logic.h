#ifndef LOGIC_H
#define LOGIC_H

#include <WiFi.h>

static inline uint8_t modPositif(int value, int modulus) {
  int remainder = value % modulus;
  if (remainder < 0) {
    remainder += modulus;
  }
  return static_cast<uint8_t>(remainder);
}

namespace ConsoleLogicDetail {

enum class Page {
  Menu,
  WifiScan,
  IrClone,
  Distance,
  Settings
};

static Page activePage = Page::Menu;
static int encoderOrigin = 0;
static bool soundEnabled = true;
static bool wifiScanning = false;
static bool wifiScanFailed = false;
static int wifiNetworkCount = 0;
static int selectedNetwork = 0;
static bool wifiDisplayValid = false;
static bool lastDisplayedScanning = false;
static bool lastDisplayedFailed = false;
static int lastDisplayedCount = -1;
static int lastDisplayedSelection = -1;


static inline void drawWifiPage() {
  const bool animationFrameChanged =
      wifiScanning && oled.UpdateWifiAnimation();

  if (wifiScanning) {
    const int result = WiFi.scanComplete();
    if (result >= 0) {
      wifiScanning = false;
      wifiNetworkCount = result;
      selectedNetwork = 0;
    } else if (result == WIFI_SCAN_FAILED) {
      wifiScanning = false;
      wifiScanFailed = true;
    }
  }

  if (!wifiScanning && !wifiScanFailed && wifiNetworkCount > 0) {
    selectedNetwork =
        modPositif(getEncoderPos() - encoderOrigin, wifiNetworkCount);
  }

  if (wifiDisplayValid &&
      !animationFrameChanged &&
      lastDisplayedScanning == wifiScanning &&
      lastDisplayedFailed == wifiScanFailed &&
      lastDisplayedCount == wifiNetworkCount &&
      lastDisplayedSelection == selectedNetwork) {
    return;
  }

  wifiDisplayValid = true;
  lastDisplayedScanning = wifiScanning;
  lastDisplayedFailed = wifiScanFailed;
  lastDisplayedCount = wifiNetworkCount;
  lastDisplayedSelection = selectedNetwork;

  if (!wifiScanning && !wifiScanFailed && wifiNetworkCount > 0) {
    const String ssid = WiFi.SSID(selectedNetwork);
    oled.DrawWifiPage(false, false, wifiNetworkCount, selectedNetwork,
                      ssid.c_str(), WiFi.RSSI(selectedNetwork));
  } else {
    oled.DrawWifiPage(wifiScanning, wifiScanFailed, wifiNetworkCount,
                      selectedNetwork, "", 0);
  }
}

static inline void startWifiScan() {
  WiFi.mode(WIFI_STA);
  WiFi.scanDelete();

  const int result = WiFi.scanNetworks(true);
  wifiScanning = result == WIFI_SCAN_RUNNING;
  wifiScanFailed = result == WIFI_SCAN_FAILED;
  wifiNetworkCount = result >= 0 ? result : 0;
  selectedNetwork = 0;
  wifiDisplayValid = false;
  oled.RestartWifiAnimation();
}

static inline void returnToMenu() {
  if (activePage == Page::WifiScan) {
    WiFi.scanDelete();
  }

  activePage = Page::Menu;
  oled.UpdateDisplay();
}

static inline void handleButtonPress() {
  if (activePage != Page::Menu) {
    returnToMenu();
    return;
  }

  encoderOrigin = getEncoderPos();
  switch (indeksMenu) {
    case 0:
      activePage = Page::WifiScan;
      startWifiScan();
      drawWifiPage();
      break;
    case 1:
      activePage = Page::IrClone;
      oled.DrawMessagePage("IR Clone", "IR module required",
                           "Add an IR receiver", "and IR LED to use");
      break;
    case 2:
      activePage = Page::Distance;
      oled.DrawMessagePage("Distance", "Distance sensor",
                           "not connected.", "Press to return");
      break;
    case 3:
      activePage = Page::Settings;
      oled.DrawMessagePage("Settings",
                           soundEnabled ? "Sound: ON" : "Sound: OFF",
                           "Rotate to toggle", "Press to return");
      break;
    default:
      break;
  }
}

}  // namespace ConsoleLogicDetail

static inline void ConsoleLogic() {
  using namespace ConsoleLogicDetail;

  if (activePage == Page::Menu) {
    indeksMenu = modPositif(getEncoderPos(), numOfMenu);
    if (indeksMenu != prevIndeksMenu) {
      prevIndeksMenu = indeksMenu;
      if (soundEnabled) {
        buzzer.playOnceTone(NOTE_A6, 15);
      }
      oled.UpdateDisplay();
    }
  }

  ButtonUpdate(PIN_BUTTON_1, handleButtonPress);

  if (activePage == Page::WifiScan) {
    drawWifiPage();
    return;
  }

  if (activePage == Page::Settings) {
    const int currentEncoderPosition = getEncoderPos();
    if (currentEncoderPosition != encoderOrigin) {
      soundEnabled = !soundEnabled;
      encoderOrigin = currentEncoderPosition;
      oled.DrawMessagePage("Settings",
                           soundEnabled ? "Sound: ON" : "Sound: OFF",
                           "Rotate to toggle", "Press to return");
    }
    return;
  }
}

#endif