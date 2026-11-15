#ifndef LOGIC_H
#define LOGIC_H

namespace ConsoleLogicDetail
{

  enum class Page
  {
    Menu,
    WifiScan,
    IrClone,
    Distance,
    Settings
  };

  static Page activePage = Page::Menu;
  static int encoderOrigin = 0;
  static bool soundEnabled = true;
  static unsigned long lastWifiDisplayAt = 0;
  static bool wifiDisplayHasDrawn = false;

  static inline void finishWifiScan(int result, unsigned long now)
  {
    if (result >= 0)
    {
      wifiTotalNetworkCount = result;
      wifiNetworkCount =
          result < WIFI_MAX_NETWORKS ? result : WIFI_MAX_NETWORKS;

      for (int i = 0; i < wifiNetworkCount; ++i)
      {
        const String ssid = WiFi.SSID(i);
        if (ssid.length() == 0)
        {
          snprintf(wifiSSID[i], sizeof(wifiSSID[i]), "<hidden>");
        }
        else
        {
          ssid.toCharArray(wifiSSID[i], sizeof(wifiSSID[i]));
        }
        wifiRSSI[i] = WiFi.RSSI(i);
      }

      if (wifiNetworkCount > 0)
      {
        buzzer.playOnceTone(1000, 50);
      }
      Serial.printf("[WiFi] Scan complete: %d found, storing %d\n",
                    wifiTotalNetworkCount, wifiNetworkCount);
    }
    else
    {
      wifiNetworkCount = -1;
      wifiTotalNetworkCount = 0;
      Serial.printf("[WiFi] Scan failed: %d\n", result);
    }

    WiFi.scanDelete();
    lastWifiScan = now;
    wifiScanState = WIFI_DONE;
    wifiDisplayHasDrawn = false;
  }

  static inline void drawWifiPage()
  {
    const unsigned long now = millis();
    if (wifiDisplayHasDrawn && now - lastWifiDisplayAt < 250)
    {
      return;
    }

    wifiDisplayHasDrawn = true;
    lastWifiDisplayAt = now;

    switch (wifiScanState)
    {
    case WIFI_IDLE:
    case WIFI_SCANNING:
    {
      // Animated progress indicator (dots)
      unsigned long elapsed = millis() - scanStartTime;
      int dotCount = (elapsed / 400) % 4;
      char scanMsg[20];
      snprintf(scanMsg, sizeof(scanMsg), "Scanning%s",
               dotCount == 0 ? "." : dotCount == 1 ? ".."
                                 : dotCount == 2   ? "..."
                                                   : "....");

      oled.DrawWifiPage(scanMsg);
      break;
    }

    case WIFI_DONE:
    {
      // Display scan results

      if (wifiNetworkCount < 0)
      {
        oled.DrawMessagePage("Wifi Scan", "Scan Error");
      }
      else if (wifiNetworkCount == 0)
      {
        oled.DrawMessagePage("Wifi Scan", "No Network Found");
      }
      else
      {
        const int WiFi_Indeks =
            getNavPos_BasedOnEncoder(getEncoderPos(), encoderOrigin,
                                     wifiNetworkCount);
        const char *networkName = wifiSSID[WiFi_Indeks];

        char signaldb[24];
        snprintf(signaldb, sizeof(signaldb), "Signal: %d dBm",
                 wifiRSSI[WiFi_Indeks]);

        char buff[20];
        snprintf(buff, sizeof(buff), "AP %d/%d",
                 WiFi_Indeks + 1, wifiTotalNetworkCount);

        oled.DrawMessagePage("Wifi Scan", buff, networkName, signaldb);
      }
      break;
    }
    }
  }

  static inline void startWifiScan()
  {
    unsigned long now = millis();

    switch (wifiScanState)
    {
    case WIFI_IDLE:
      if (now - lastWifiScan >= WIFI_SCAN_INTERVAL || lastWifiScan == 0)
      {
        WiFi.mode(WIFI_STA);
        scanStartTime = now;
        wifiDisplayHasDrawn = false;

        const int result = WiFi.scanNetworks(true, true, false, 300, 0);
        if (result == WIFI_SCAN_RUNNING)
        {
          wifiScanState = WIFI_SCANNING;
          Serial.println("[WiFi] Scan started (all channels)");
        }
        else
        {
          finishWifiScan(result, now);
        }
      }
      break;

    case WIFI_SCANNING:
    {
      const int result = WiFi.scanComplete();

      if (result == WIFI_SCAN_RUNNING)
      {
        if (now - scanStartTime > WIFI_SCAN_TIMEOUT_MS)
        {
          WiFi.scanDelete();
          wifiNetworkCount = -1;
          wifiTotalNetworkCount = 0;
          lastWifiScan = now;
          wifiScanState = WIFI_DONE;
          wifiDisplayHasDrawn = false;
          Serial.println("[WiFi] Scan timeout - will retry");
        }
        break;
      }

      finishWifiScan(result, now);
      break;
    }

    case WIFI_DONE:
      if (now - lastWifiScan >= WIFI_SCAN_INTERVAL)
      {
        wifiScanState = WIFI_IDLE;
      }
      break;
    }
  }

  static inline void returnToMenu()
  {
    if (activePage == Page::WifiScan)
    {
      if (wifiScanState == WIFI_SCANNING)
      {
        WiFi.scanDelete();
      }
      wifiScanState = WIFI_IDLE;
      wifiNetworkCount = 0;
      wifiTotalNetworkCount = 0;
      lastWifiScan = 0;
      wifiDisplayHasDrawn = false;

      irMenuData.lastSelectedMenuIndex = -1;
    }

    activePage = Page::Menu;
    oled.UpdateDisplay();
  }

  static inline void handleButtonShortPress()
  {

    if (activePage != Page::Menu && activePage != Page::IrClone)
    {
      resetEncoderPos();
      returnToMenu();
      return;
    }

    if (activePage == Page::IrClone)
    {
      if (!irMenuData.onCaptureOrSend)
      {
        irMenuData.onCaptureOrSend = true;
        irMenuData.textDirty = true;
        InputManager::buttonEvents.shortPress = false;
      }

      return;
    }

    resetEncoderPos();

    buzzer.playOnceTone(NOTE_G7, 100);

    encoderOrigin = getEncoderPos();
    switch (indeksMenu)
    {
    case 0:
      activePage = Page::WifiScan;
      break;
    case 1:
      activePage = Page::IrClone;
      irMenuData.onCaptureOrSend = false;
      irMenuData.lastSelectedMenuIndex = -1;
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

  static inline void handleButtonLongPress()
  {
    if (activePage == Page::IrClone)
    {
      returnToMenu();
      irMenuData.onCaptureOrSend = false;
    }
  }

}

static inline void ConsoleLogic()
{
  using namespace ConsoleLogicDetail;

  if (activePage == Page::Menu)
  {
    indeksMenu = getNavPos_BasedOnEncoder(getEncoderPos(), encoderOrigin, numOfMenu);
    if (indeksMenu != prevIndeksMenu)
    {
      prevIndeksMenu = indeksMenu;
      buzzer.playOnceTone(NOTE_A6, 15);
      oled.UpdateDisplay();
    }
  }

  ButtonUpdate(PIN_BUTTON_1);

  if (InputManager::buttonEvents.shortPress)
  {
    handleButtonShortPress();
  }

  if (InputManager::buttonEvents.longPress)
  {
    handleButtonLongPress();
  }

  if (activePage == Page::IrClone)
  {
    IR_CloneLunch(encoderOrigin);
    return;
  }

  if (activePage == Page::WifiScan)
  {
    startWifiScan();
    drawWifiPage();
    return;
  }

  if (activePage == Page::Settings)
  {
    const int currentEncoderPosition = getEncoderPos();
    if (currentEncoderPosition != encoderOrigin)
    {

      buzzer.buzzerEnabled = !buzzer.buzzerEnabled;

      encoderOrigin = currentEncoderPosition;
      oled.DrawMessagePage("Settings",
                           buzzer.buzzerEnabled ? "Sound: ON" : "Sound: OFF",
                           "Rotate to toggle", "Press to return");
    }
    return;
  }
}

#endif