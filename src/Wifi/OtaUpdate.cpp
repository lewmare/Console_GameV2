#include "Wifi/OtaUpdate.h"

#include <Update.h>
#include <WebServer.h>
#include <cstring>

#include "OtaSecrets.h"
#include "Runtime.h"

namespace OtaUpdate
{
    namespace
    {
        WebServer webServer(80);
        char accessPointName[24] = {};
        char statusLine[32] = "192.168.4.1 Hold:exit";
        bool active = false;
        bool accessPointStarted = false;
        bool serverStarted = false;
        bool serverConfigured = false;
        bool uploadFailed = false;
        bool uploadFinished = false;
        bool uploadInProgress = false;
        uint8_t uploadPercent = 0;
        bool pageNeedsRedraw = false;
        size_t otaPartitionSize = 0;

        constexpr char UploadPage[] =
            "<!doctype html><html><head><meta name='viewport' "
            "content='width=device-width,initial-scale=1'><title>Console Game OTA</title>"
            "<style>body{font:16px sans-serif;max-width:520px;margin:2em auto;padding:0 1em}"
            "progress{width:100%;height:1.5em;margin-top:1em}</style></head><body>"
            "<h2>Console Game OTA Update</h2>"
            "<p>Select the firmware .bin file built for this device.</p>"
            "<form id='upload'><input id='firmware' type='file' accept='.bin' required><p>"
            "<button type='submit'>Upload firmware</button></form>"
            "<progress id='progress' max='100' value='0'></progress><p id='status'></p>"
            "<script>const form=document.getElementById('upload');"
            "const progress=document.getElementById('progress');"
            "const status=document.getElementById('status');"
            "form.addEventListener('submit',function(event){event.preventDefault();"
            "const file=document.getElementById('firmware').files[0];"
            "const data=new FormData();data.append('firmware',file);"
            "const button=form.querySelector('button');button.disabled=true;"
            "progress.value=0;"
            "status.textContent='Starting upload...';"
            "const request=new XMLHttpRequest();"
            "request.upload.addEventListener('progress',function(e){if(e.lengthComputable){"
            "const percent=Math.round(e.loaded*100/e.total);progress.value=percent;"
            "status.textContent='Uploading: '+percent+'%';}});"
            "request.addEventListener('load',function(){status.textContent="
            "request.responseText||'Upload finished.';"
            "if(request.status!==200)button.disabled=false;});"
            "request.addEventListener('error',function(){status.textContent="
            "'Connection error. Check the console.';button.disabled=false;});"
            "request.open('POST','/update');"
            "request.send(data);});</script></body></html>";

        void drawPage()
        {
            char line1[32];
            snprintf(line1, sizeof(line1), "AP: %s", accessPointName);
            if (uploadInProgress)
            {
                oled.DrawOtaProgressPage("OTA Update", line1, statusLine, uploadPercent);
                pageNeedsRedraw = false;
                return;
            }
            oled.DrawCompactMessagePage("OTA Update", line1, "Key: local config", statusLine);
            pageNeedsRedraw = false;
        }

        void setStatus(const char *message)
        {
            strlcpy(statusLine, message, sizeof(statusLine));
            pageNeedsRedraw = true;
        }

        bool isConfiguredPasswordValid()
        {
            constexpr char placeholder[] = "CHANGEIT";
            const size_t passwordLength = strlen(OTA_WIFI_PASSWORD);
            if (passwordLength < 8 || passwordLength > 63 ||
                strcmp(OTA_WIFI_PASSWORD, placeholder) == 0)
                return false;

            for (size_t i = 0; i < passwordLength; ++i)
            {
                const char value = OTA_WIFI_PASSWORD[i];
                if (!((value >= 'A' && value <= 'Z') ||
                      (value >= 'a' && value <= 'z') ||
                      (value >= '0' && value <= '9')))
                    return false;
            }
            return true;
        }

        void logUpdateError(const char *message)
        {
            Serial.printf("[OTA] %s\n", message);
            Update.printError(Serial);
        }

        void markUploadFailed(const char *message)
        {
            Update.abort();
            uploadFailed = true;
            uploadFinished = false;
            uploadInProgress = false;
            setStatus("Upload failed; retry");
            logUpdateError(message);
        }

        void setUploadProgress()
        {
            const size_t updateSize = Update.size();
            if (updateSize == 0)
                return;

            const size_t updateProgress = Update.progress();
            const uint8_t percent =
                static_cast<uint8_t>((updateProgress > updateSize
                                          ? 100
                                          : (updateProgress * 100 + updateSize / 2) / updateSize));
            if (percent != uploadPercent)
            {
                uploadPercent = percent;
                pageNeedsRedraw = true;
            }
        }

        void handleFirmwareUpload()
        {
            HTTPUpload &upload = webServer.upload();
            switch (upload.status)
            {
            case UPLOAD_FILE_START:
                uploadFailed = false;
                uploadFinished = false;
                uploadInProgress = true;
                uploadPercent = 0;
                if (upload.name != "firmware")
                {
                    markUploadFailed("Unexpected upload field");
                    return;
                }

                {
                    otaPartitionSize = ESP.getFreeSketchSpace();
                    if (otaPartitionSize < 64 * 1024)
                    {
                        markUploadFailed("OTA partition is unavailable or too small");
                        return;
                    }
                    if (!Update.begin(otaPartitionSize, U_FLASH))
                    {
                        markUploadFailed("Could not start firmware update");
                        return;
                    }
                }
                setStatus("Receiving firmware...");
                Serial.printf("[OTA] Receiving %s (%u bytes available)\n",
                              upload.filename.c_str(),
                              static_cast<unsigned int>(otaPartitionSize));
                break;

            case UPLOAD_FILE_WRITE:
                if (uploadFailed)
                    return;
                if (otaPartitionSize != 0 && upload.totalSize > otaPartitionSize)
                {
                    markUploadFailed("Firmware is larger than OTA partition");
                    return;
                }
                if (Update.write(upload.buf, upload.currentSize) != upload.currentSize)
                    markUploadFailed("Could not write firmware data");
                else
                    setUploadProgress();
                break;

            case UPLOAD_FILE_END:
                if (uploadFailed)
                    return;
                if (upload.totalSize < 64 * 1024)
                {
                    markUploadFailed("Firmware file is too small");
                    return;
                }
                if (otaPartitionSize != 0 && upload.totalSize > otaPartitionSize)
                {
                    markUploadFailed("Firmware is larger than OTA partition");
                    return;
                }
                if (Update.end(true))
                {
                    uploadFinished = true;
                    uploadInProgress = true;
                    uploadPercent = 100;
                    setStatus("Update ready; rebooting");
                    Serial.printf("[OTA] Firmware received: %u bytes\n",
                                  static_cast<unsigned int>(upload.totalSize));
                }
                else
                {
                    markUploadFailed("Firmware validation failed");
                }
                break;

            case UPLOAD_FILE_ABORTED:
                markUploadFailed("Firmware upload was aborted");
                break;

            default:
                break;
            }
        }

        void configureServer()
        {
            webServer.on("/", HTTP_GET,
                         []() { webServer.send(200, "text/html", UploadPage); });
            webServer.on(
                "/update", HTTP_POST,
                []()
                {
                    if (uploadFailed || !uploadFinished)
                    {
                        webServer.send(500, "text/plain",
                                       "Firmware update failed. Return to the device and retry.");
                        return;
                    }

                    webServer.send(200, "text/plain",
                                   "Firmware update complete. The console is restarting.");
                    delay(700);
                    ESP.restart();
                },
                handleFirmwareUpload);
            webServer.onNotFound([]() { webServer.send(404, "text/plain", "Not found"); });
        }
    } // namespace

    bool begin()
    {
        if (active)
            return true;

        active = true;
        uploadFailed = false;
        uploadFinished = false;
        uploadInProgress = false;
        uploadPercent = 0;
        snprintf(accessPointName, sizeof(accessPointName), "ConsoleGame-%04X",
                 static_cast<unsigned int>(ESP.getEfuseMac() & 0xFFFF));
        if (!isConfiguredPasswordValid())
        {
            Serial.println("[OTA] Configure an 8-63 character alphanumeric password in OtaSecrets.h");
            setStatus("Set local 8-63 key");
            drawPage();
            return false;
        }

        if (!WiFi.mode(WIFI_AP))
        {
            Serial.println("[OTA] Could not enable access point mode");
            setStatus("WiFi mode failed; exit");
            drawPage();
            return false;
        }

        accessPointStarted = WiFi.softAP(accessPointName, OTA_WIFI_PASSWORD, 1, false, 1);
        if (!accessPointStarted)
        {
            Serial.println("[OTA] Could not start update access point");
            setStatus("AP failed; hold to exit");
            drawPage();
            return false;
        }

        if (!serverConfigured)
        {
            configureServer();
            serverConfigured = true;
        }
        webServer.begin();
        serverStarted = true;
        setStatus("192.168.4.1 Hold:exit");
        drawPage();
        Serial.printf("[OTA] Update AP started: %s\n", accessPointName);
        return true;
    }

    void update()
    {
        if (!active)
            return;

        if (serverStarted)
            webServer.handleClient();
        if (pageNeedsRedraw)
            drawPage();
    }

    void exit()
    {
        if (Update.isRunning() && !uploadFinished)
            Update.abort();

        if (serverStarted)
        {
            webServer.stop();
            serverStarted = false;
        }
        if (accessPointStarted)
        {
            WiFi.softAPdisconnect(true);
            accessPointStarted = false;
        }

        WiFi.mode(WIFI_STA);
        WiFi.disconnect();
        memset(accessPointName, 0, sizeof(accessPointName));
        active = false;
        pageNeedsRedraw = false;
    }
} // namespace OtaUpdate
