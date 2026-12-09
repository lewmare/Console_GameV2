#ifndef BLUETOOTH_SCAN_H
#define BLUETOOTH_SCAN_H

#include "Runtime.h"
#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include <esp_bt.h>
#include <esp_gap_bt_api.h>
#include <string>

namespace BluetoothScanner
{
    constexpr uint8_t MAX_DEVICES = 20;
    constexpr uint8_t NAME_MAX_LENGTH = 33;
    constexpr uint8_t ADDRESS_LENGTH = 18;
    constexpr uint32_t BLE_SCAN_DURATION_SECONDS = 5;
    constexpr uint32_t BLE_SCAN_TIMEOUT_MS = 8000;
    constexpr uint8_t CLASSIC_INQUIRY_LENGTH = 6;
    constexpr uint32_t CLASSIC_SCAN_TIMEOUT_MS = 30000;
    constexpr uint32_t CLASSIC_START_DELAY_MS = 150;

    enum class State
    {
        Idle,
        ScanningBLE,
        StartingClassic,
        ScanningClassic,
        Done,
        Error
    };

    enum Transport : uint8_t
    {
        BLE_TRANSPORT = 1,
        CLASSIC_TRANSPORT = 2
    };

    struct DeviceInfo
    {
        char name[NAME_MAX_LENGTH];
        char address[ADDRESS_LENGTH];
        int rssi;
        uint8_t transports;
    };

    extern volatile State state;
    extern BLEScan *bleScan;
    extern DeviceInfo devices[MAX_DEVICES];
    extern uint8_t deviceCount;
    extern uint32_t scanStartedAt;
    extern volatile bool displayHasDrawn;
    extern bool initialized;
    extern portMUX_TYPE resultsMux;

    inline bool isScanning()
    {
        const State currentState = state;
        return currentState == State::ScanningBLE ||
               currentState == State::StartingClassic ||
               currentState == State::ScanningClassic;
    }

    inline int upsertDevice(const char *address, const char *name, int rssi,
                            uint8_t transport)
    {
        int index = -1;
        portENTER_CRITICAL(&resultsMux);
        for (uint8_t i = 0; i < deviceCount; ++i)
        {
            if (strcasecmp(devices[i].address, address) == 0)
            {
                index = i;
                break;
            }
        }

        if (index < 0 && deviceCount < MAX_DEVICES)
        {
            index = deviceCount++;
            devices[index].rssi = -127;
        }

        if (index >= 0)
        {
            DeviceInfo &device = devices[index];
            strlcpy(device.address, address, sizeof(device.address));
            device.transports |= transport;
            if (rssi != -127)
                device.rssi = rssi;

            if (name != nullptr && name[0] != '\0' &&
                strcmp(name, "<unnamed>") != 0)
            {
                strlcpy(device.name, name, sizeof(device.name));
            }
            else if (device.name[0] == '\0')
            {
                strlcpy(device.name, "<unnamed>", sizeof(device.name));
            }
        }
        portEXIT_CRITICAL(&resultsMux);
        return index;
    }

    class DeviceCallback : public BLEAdvertisedDeviceCallbacks
    {
    public:
        void onResult(BLEAdvertisedDevice advertisedDevice) override
        {
            const std::string address =
                advertisedDevice.getAddress().toString();
            const std::string name = advertisedDevice.haveName()
                                         ? advertisedDevice.getName()
                                         : std::string("<unnamed>");

            upsertDevice(address.c_str(), name.c_str(),
                         advertisedDevice.getRSSI(), BLE_TRANSPORT);
        }
    };

    extern DeviceCallback deviceCallback;

    inline void classicGapCallback(esp_bt_gap_cb_event_t event,
                                   esp_bt_gap_cb_param_t *param)
    {
        if (event == ESP_BT_GAP_DISC_RES_EVT &&
            state == State::ScanningClassic)
        {
            char address[ADDRESS_LENGTH];
            snprintf(address, sizeof(address),
                     "%02X:%02X:%02X:%02X:%02X:%02X",
                     param->disc_res.bda[0], param->disc_res.bda[1],
                     param->disc_res.bda[2], param->disc_res.bda[3],
                     param->disc_res.bda[4], param->disc_res.bda[5]);

            char name[NAME_MAX_LENGTH] = "";
            int rssi = -127;

            for (int i = 0; i < param->disc_res.num_prop; ++i)
            {
                const esp_bt_gap_dev_prop_t &property = param->disc_res.prop[i];
                if (property.val == nullptr)
                    continue;

                if (property.type == ESP_BT_GAP_DEV_PROP_BDNAME &&
                    property.len > 0)
                {
                    size_t length = static_cast<size_t>(property.len);
                    if (length >= sizeof(name))
                        length = sizeof(name) - 1;
                    memcpy(name, property.val, length);
                    name[length] = '\0';
                }
                else if (property.type == ESP_BT_GAP_DEV_PROP_EIR &&
                         name[0] == '\0')
                {
                    uint8_t nameLength = 0;
                    uint8_t *eir = static_cast<uint8_t *>(property.val);
                    uint8_t *eirName = esp_bt_gap_resolve_eir_data(
                        eir, ESP_BT_EIR_TYPE_CMPL_LOCAL_NAME, &nameLength);
                    if (eirName == nullptr)
                        eirName = esp_bt_gap_resolve_eir_data(
                            eir, ESP_BT_EIR_TYPE_SHORT_LOCAL_NAME, &nameLength);

                    if (eirName != nullptr && nameLength > 0)
                    {
                        size_t length = nameLength;
                        if (length >= sizeof(name))
                            length = sizeof(name) - 1;
                        memcpy(name, eirName, length);
                        name[length] = '\0';
                    }
                }
                else if (property.type == ESP_BT_GAP_DEV_PROP_RSSI &&
                         property.len >= static_cast<int>(sizeof(int8_t)))
                {
                    int8_t receivedSignal = 0;
                    memcpy(&receivedSignal, property.val, sizeof(receivedSignal));
                    rssi = receivedSignal;
                }
            }

            upsertDevice(address, name, rssi, CLASSIC_TRANSPORT);
            return;
        }

        if (event == ESP_BT_GAP_DISC_STATE_CHANGED_EVT &&
            param->disc_st_chg.state == ESP_BT_GAP_DISCOVERY_STOPPED &&
            state == State::ScanningClassic)
        {
            state = State::Done;
            displayHasDrawn = false;
            Serial.println("[Bluetooth] Classic inquiry and name discovery complete");
        }
    }

    inline void scanComplete(BLEScanResults)
    {
        if (state == State::ScanningBLE)
        {
            state = State::StartingClassic;
            scanStartedAt = millis();
            displayHasDrawn = false;
            Serial.println("[Bluetooth] BLE scan complete");
        }
    }

    inline bool initialize()
    {
        if (initialized)
            return true;

        BLEDevice::init("");
        bleScan = BLEDevice::getScan();
        if (bleScan == nullptr)
        {
            Serial.println("[Bluetooth] Failed to initialize BLE scanner");
            state = State::Error;
            return false;
        }

        if (esp_bt_gap_register_callback(classicGapCallback) != ESP_OK)
        {
            Serial.println("[Bluetooth] Failed to register Classic GAP callback");
            state = State::Error;
            return false;
        }

        bleScan->setAdvertisedDeviceCallbacks(&deviceCallback, true);
        bleScan->setActiveScan(true);
        bleScan->setInterval(100);
        bleScan->setWindow(60);
        initialized = true;
        return true;
    }

    inline void enter()
    {
        displayHasDrawn = false;
        if (initialize())
            state = State::Idle;
    }

    inline void startScan()
    {
        if (!initialize())
            return;

        portENTER_CRITICAL(&resultsMux);
        memset(devices, 0, sizeof(devices));
        deviceCount = 0;
        portEXIT_CRITICAL(&resultsMux);

        displayHasDrawn = false;
        scanStartedAt = millis();
        state = State::ScanningBLE;
        if (!bleScan->start(BLE_SCAN_DURATION_SECONDS, scanComplete, false))
        {
            state = State::Error;
            displayHasDrawn = false;
            Serial.println("[Bluetooth] Failed to start BLE scan");
            return;
        }

        Serial.println("[Bluetooth] BLE scan started");
    }

    inline void update()
    {
        const uint32_t now = millis();
        if (state == State::ScanningBLE &&
            now - scanStartedAt > BLE_SCAN_TIMEOUT_MS)
        {
            state = State::Error;
            displayHasDrawn = false;
            bleScan->stop();
            Serial.println("[Bluetooth] BLE scan timed out");
            return;
        }

        if (state == State::StartingClassic)
        {
            if (now - scanStartedAt < CLASSIC_START_DELAY_MS)
                return;

            state = State::ScanningClassic;
            scanStartedAt = now;
            displayHasDrawn = false;
            if (esp_bt_gap_start_discovery(
                    ESP_BT_INQ_MODE_GENERAL_INQUIRY,
                    CLASSIC_INQUIRY_LENGTH, 0) != ESP_OK)
            {
                state = State::Error;
                displayHasDrawn = false;
                Serial.println("[Bluetooth] Failed to start Classic inquiry");
            }
            else
            {
                Serial.println("[Bluetooth] Classic inquiry started");
            }
            return;
        }

        if (state == State::ScanningClassic &&
            now - scanStartedAt > CLASSIC_SCAN_TIMEOUT_MS)
        {
            state = State::Error;
            displayHasDrawn = false;
            esp_bt_gap_cancel_discovery();
            Serial.println("[Bluetooth] Classic inquiry timed out");
            return;
        }
    }

    inline void drawPage(int encoderOrigin)
    {
        if (state == State::Idle)
        {
            if (!displayHasDrawn)
            {
                oled.DrawMessagePage("Bluetooth Scan",
                                     "BLE + Classic",
                                     "Press: start scan",
                                     "Hold: exit");
                displayHasDrawn = true;
            }
            return;
        }

        if (state == State::ScanningBLE ||
            state == State::StartingClassic ||
            state == State::ScanningClassic)
        {
            if (!displayHasDrawn)
            {
                const char *status = "Scanning BLE";
                if (state == State::StartingClassic)
                    status = "Starting Classic";
                else if (state == State::ScanningClassic)
                    status = "Scanning Classic";
                oled.DrawWifiPage(status);
                displayHasDrawn = true;
            }
            return;
        }

        if (state == State::Error)
        {
            if (!displayHasDrawn)
            {
                oled.DrawMessagePage("Bluetooth Scan",
                                     "Scan failed",
                                     "Check Serial Monitor",
                                     "Press: retry");
                displayHasDrawn = true;
            }
            return;
        }

        DeviceInfo snapshot[MAX_DEVICES];
        uint8_t count = 0;
        portENTER_CRITICAL(&resultsMux);
        count = deviceCount;
        memcpy(snapshot, devices, count * sizeof(DeviceInfo));
        portEXIT_CRITICAL(&resultsMux);

        if (count == 0)
        {
            if (!displayHasDrawn)
            {
                oled.DrawMessagePage("Bluetooth Scan",
                                     "No devices found",
                                     "BLE + Classic",
                                     "Press: scan again");
                displayHasDrawn = true;
            }
            return;
        }

        const int selectedDevice =
            getNavPos_BasedOnEncoder(getEncoderPos(), encoderOrigin, count);
        static int lastRenderedDevice = -1;
        if (displayHasDrawn && lastRenderedDevice == selectedDevice)
            return;

        char displayName[16];
        strlcpy(displayName, snapshot[selectedDevice].name[0] != '\0'
                                ? snapshot[selectedDevice].name
                                : "<unnamed>",
                sizeof(displayName));

        char signalText[24];
        snprintf(signalText, sizeof(signalText), "RSSI: %d dBm",
                 snapshot[selectedDevice].rssi);

        const char *transport = "BLE";
        if (snapshot[selectedDevice].transports ==
            (BLE_TRANSPORT | CLASSIC_TRANSPORT))
            transport = "BLE + Classic";
        else if (snapshot[selectedDevice].transports == CLASSIC_TRANSPORT)
            transport = "Classic";

        char deviceText[24];
        snprintf(deviceText, sizeof(deviceText), "%s %d/%u",
                 transport, selectedDevice + 1, count);

        oled.DrawMessagePage("Bluetooth Scan",
                             displayName,
                             signalText,
                             deviceText);
        displayHasDrawn = true;
        lastRenderedDevice = selectedDevice;
    }

    inline void reset()
    {
        const State previousState = state;
        state = State::Idle;
        if (previousState == State::ScanningBLE && bleScan != nullptr)
            bleScan->stop();
        else if (previousState == State::ScanningClassic)
            esp_bt_gap_cancel_discovery();

        portENTER_CRITICAL(&resultsMux);
        memset(devices, 0, sizeof(devices));
        deviceCount = 0;
        portEXIT_CRITICAL(&resultsMux);
        displayHasDrawn = false;
    }
}

#endif
