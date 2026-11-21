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
    Settings,
    JetVector
  };

  static Page activePage = Page::Menu;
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

    buzzer.playOnceTone(NOTE_E6, 100);

    activePage = Page::Menu;
    encoderOrigin = getEncoderPos() - indeksMenu;
    prevIndeksMenu = indeksMenu;
    oled.UpdateDisplay();
  }

  static inline void handleButtonShortPress()
  {

    if (activePage == Page::IrClone)
    {
      if (!irMenuData.onCaptureOrSend)
      {
        irMenuData.onCaptureOrSend = true;
        irMenuData.textDirty = true;
        InputManager::buttonEvents.shortPress = false;

        buzzer.playOnceTone(NOTE_G7, 100);
      }

      return;
    }

    if (activePage == Page::Menu)
    {
      buzzer.playOnceTone(NOTE_G7, 70);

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
        break;
      case 3:
        activePage = Page::Settings;
        oled.DrawMessagePage("Settings",
                             buzzer.buzzerEnabled ? "Sound: ON" : "Sound: OFF",
                             "Rotate to toggle");
        break;
      case 4:
        activePage = Page::JetVector;
        InitializeJetVectorGame();
        getEncoderDirection();

      default:
        break;
      }
    }
  }

  static inline void handleButtonLongPress()
  {

    if (activePage != Page::Menu)
    {
      resetEncoderPos();
      returnToMenu();
    }
    if (activePage == Page::IrClone)
    {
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

      // Serial.print("IndeksMenu: ");
      // Serial.println(indeksMenu);F
      // Serial.print("EncoderOrigin: ");
      // Serial.println(encoderOrigin);
      Serial.print("Direction: ");
      Serial.println(getEncoderDirection());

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
                           "Rotate to toggle");
    }
    return;
  }

  if (activePage == Page::Distance)
  {
    DistanceMeasure::updateDisplay();
    return;
  }

  if (activePage == Page::JetVector)
  {

    JetVector();

    return;
  }
}

#endif