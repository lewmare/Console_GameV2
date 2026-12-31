# Console Game V2

Console Game V2 is an ESP32-based console project with an OLED display, rotary
encoder, buzzer, and several sensors. The firmware uses the Arduino framework
through PlatformIO.

## Features

- **WiFi Scanning** - scans nearby WiFi networks and displays their names and
  signal strength.
- **IR Clone** - captures and retransmits infrared signals. Signal profiles can
  be saved, named, and selected from the IR menu.
- **Distance** - reads an ultrasonic sensor and displays distance, minimum and
  maximum values, and measurement history. The buzzer alerts based on distance.
- **Game**
  - **JetVector** - dodge obstacles and fire missiles.
  - **Snake** - steer the snake to collect food; the buzzer sounds when food is
    collected.
  - **Tetris** - move and rotate falling pieces; completed rows award points.
  - **Ping Pong** - play against the console's paddle; first to five points wins.
  - **Score** - view the JetVector and Snake leaderboards.
- **Bluetooth Control** - includes Bluetooth scanning and experimental radio
  features. Use radio features only with authorized devices and in an
  environment where you are permitted to do so.
- **Water Plant** - a communication option using an nRF24L01+ module; the
  receiver must use a compatible configuration.
- **Settings** - adjust volume, brightness, difficulty for all games, distance
  alert threshold and calibration, screen timeout, and display theme.
- **Diagnostics** - check device status, sensors, and input controls.
- **OTA Update** - upload firmware over a temporary, password-protected WiFi
  access point using a browser.
- **Power management** - low-battery warnings, automatic dimming, and screen
  timeout.

## Hardware

The configured target is the **DOIT ESP32 DEVKIT V1**. The following table
lists the pins used by the firmware:

| Component | ESP32 pin |
| --- | --- |
| Rotary encoder CLK | GPIO 16 |
| Rotary encoder DT | GPIO 17 |
| Rotary encoder button | GPIO 15 |
| Main button | GPIO 4 |
| Buzzer | GPIO 12 |
| IR receiver | GPIO 14 |
| IR transmitter | GPIO 13 |
| Ultrasonic sensor TRIG | GPIO 32 |
| Ultrasonic sensor ECHO | GPIO 33 |
| Battery voltage input | GPIO 34 |
| nRF24L01+ CE / CSN | GPIO 27 / GPIO 26 |

The display is a 128x64 SH1106 OLED connected over I2C. Use the board's default
I2C pins, or adjust the connections if your board uses different pins. The
battery voltage divider is currently configured with R1 = 94 kOhm and R2 =
93 kOhm in `src/Config/Config.h`.

**Wiring note:** ESP32 GPIO pins are not 5 V tolerant. Use a voltage divider or
level shifter for the ECHO pin of a 5 V ultrasonic sensor, and ensure the
voltage on GPIO 34 stays within the board's input limits.

## Controls

- Rotate the encoder to navigate menus or change values.
- Press the main button to select an item or perform an action.
- Hold the main button to return or exit a submenu.
- In Snake, rotate the encoder to change direction. Press the button to pause,
  resume, or restart after a game over.
- In JetVector, rotate the encoder to move the ship and press the button to fire
  a missile.
- In Tetris, rotate the encoder to move pieces left or right and press the
  button to rotate. Press to restart after a game over.
- In Ping Pong, rotate the encoder to move your paddle and press the button to
  serve or restart after a game.
- Hold the button in any game to return to the Game menu.

Page-specific instructions are also shown on the OLED.

## Build and upload

### Prerequisites

1. Install Visual Studio Code with the PlatformIO IDE extension, or install
   PlatformIO Core.
2. Open this project directory in PlatformIO.
3. Connect the ESP32 over USB and make sure its driver and serial port are
   available.

Library dependencies are declared in `platformio.ini` and will be installed by
PlatformIO during the build.

### Using the PlatformIO CLI

Run these commands from the project directory:

```sh
pio run -e esp32doit-devkit-v1
pio run -e esp32doit-devkit-v1 -t upload
pio device monitor -b 115200
```

Specify the serial port explicitly if needed:

```sh
pio run -e esp32doit-devkit-v1 -t upload --upload-port /dev/ttyUSB0
pio device monitor -b 115200 --port /dev/ttyUSB0
```

On Windows, replace the example port with the appropriate COM port.

### Updating firmware over WiFi

The first firmware using the OTA partition layout must be uploaded over USB.
Before building, copy `include/OtaSecrets.example.h` to
`include/OtaSecrets.h` and replace `CHANGEIT` with your own alphanumeric
password containing 8-63 characters. `OtaSecrets.h` is ignored by Git and
must not be committed. The firmware will refuse to start OTA while the
placeholder is unchanged.

After the first USB upload, select **OTA Update** from the console menu,
connect to the WiFi network shown on the OLED using your configured password,
then open `http://192.168.4.1`. The browser displays upload progress. Upload:

```text
.pio/build/esp32doit-devkit-v1/firmware.bin
```

The console reboots automatically after a successful update. The temporary
access point is disabled when leaving the OTA screen. The upload uses HTTP
without TLS; only use OTA in a trusted, physically controlled area. The OTA
layout uses two firmware slots; its SPIFFS partition is smaller than the
previous layout.

## Data storage

The firmware uses ESP32 Preferences/NVS to store:

- Device settings.
- IR profiles and profile names.
- The five highest JetVector scores.
- The five highest Snake scores.

Using **Reset defaults** in Settings also clears saved IR signals and restores
the default IR profile names.

NVS data is retained when the device is powered off. Erasing the flash or NVS
will delete this data.

## Source structure

```text
src/
  App/             Application controller and page navigation
  Bluetooth/       Bluetooth menus and scanning features
  Config/          Pins and general configuration
  Display/         OLED renderer and bitmap assets
  DistanceMeasure/ Distance sensor reading and display
  Game/            JetVector and Snake
  IR/              IR capture, transmission, and profiles
  Input/           Rotary encoder and buttons
  Setting/         Settings and configuration storage
  Wifi/            WiFi network scanning
  NRF24/           nRF24 radio manager and radio features
  main.cpp         Arduino setup and loop
```

To change pins, the low-battery threshold, or the main menu items, see
`src/Config/Config.h`. Board, framework, and library configuration is in
`platformio.ini`.
