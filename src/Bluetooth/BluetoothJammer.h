#ifndef BLUETOOTHJAMMER_H
#define BLUETOOTHJAMMER_H

#include <RF24.h>
#include <esp_bt.h>
#include <esp_bt_main.h>

namespace BluetoothJammer
{

    extern SPIClass *sp;
    extern RF24 radio;  

    extern uint8_t i;
    extern uint8_t ptr_hop;
    extern uint8_t flag;
    constexpr uint8_t hopping_channel[] = {32, 34, 46, 48, 50, 52, 0, 1, 2, 4, 6, 8, 22, 24, 26, 28, 30, 74, 76, 78, 80, 82, 84, 86};

    inline void nrfSPIInit()
    {
        sp = new SPIClass(VSPI);
        sp->begin();
        if (radio.begin(sp))
        {
            radio.setAutoAck(false);
            radio.stopListening();
            radio.setRetries(0, 0);
            radio.setPayloadSize(31);
            radio.setAddressWidth(4);
            radio.setPALevel(RF24_PA_MAX, true);
            radio.setDataRate(RF24_2MBPS);
            radio.setCRCLength(RF24_CRC_DISABLED);
            radio.startConstCarrier(RF24_PA_MAX, i);
        }
    }

    inline void nrfSPIDeinit()
{
    radio.stopConstCarrier(); 
    radio.powerDown();       

    if (sp != nullptr)
    {
        sp->end();            
        delete sp;            
        sp = nullptr;         
    }
}


    inline void reset()
    {
        i = 45;
        ptr_hop = 0;
        flag = 0;

        nrfSPIDeinit(); 
    }

    inline void initialize()
    {
        esp_bt_controller_deinit();
        if (esp_bluedroid_get_status() == ESP_BLUEDROID_STATUS_ENABLED)
        {
            esp_bluedroid_disable();
            esp_bluedroid_deinit();
        }
        nrfSPIInit();
    }

    inline void adjustAndSweepChannels()
    {
        flag = (i > 79) ? 1 : (i < 2 ? 0 : flag);
        i += flag ? -2 : 2;
        for (int j = 0; j <= 79; j++)
            radio.setChannel(j);
    }

    inline void update()
    {
        adjustAndSweepChannels();
        ptr_hop = (ptr_hop + 1) % sizeof(hopping_channel);
        radio.setChannel(hopping_channel[ptr_hop]);
    }
}

#endif