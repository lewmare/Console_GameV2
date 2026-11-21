#ifndef WIFISCAN_H
#define WIFISCAN_H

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

        oled.DrawMessagePage("Wifi Scan", networkName, buff, signaldb);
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

#endif