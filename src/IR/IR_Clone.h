#ifndef IR_CLONE_H
#define IR_CLONE_H

#include "Runtime.h"
#include "IR_Manager.h"

namespace IRClone
{
    struct MenuState
    {
        int selectedMenu = 0;
        bool onCaptureOrSend = false;
        int lastSelectedMenuIndex = -1;
        bool textDirty = true;
        String label;
        String description;
    };

    extern IRManager manager;
    extern MenuState menu;

    inline void begin(uint8_t receivePin, uint8_t transmitPin)
    {
        manager.begin(receivePin, transmitPin);
    }

    inline void enter()
    {
        menu.selectedMenu = 0;
        menu.onCaptureOrSend = false;
        menu.lastSelectedMenuIndex = 0;
        menu.textDirty = true;
        manager.setSlot(0);
        oled.DrawIRMenuPage(menu.selectedMenu);
    }

    inline void exit()
    {
        manager.cancelSend();
        menu.onCaptureOrSend = false;
        menu.lastSelectedMenuIndex = -1;
    }

    inline void handleShortPress()
    {
        if (menu.onCaptureOrSend)
            return;

        menu.onCaptureOrSend = true;
        menu.textDirty = true;
        InputManager::buttonEvents.shortPress = false;
        buzzer.playOnceTone(NOTE_G7, 100);
    }

    inline void updateMenuText()
    {
        if (!menu.textDirty)
            return;

        menu.label = manager.slotLabel();
        const int selectedSlot = manager.getSelectedIdx();
        menu.description = manager.slotHasSignal(selectedSlot)
                               ? manager.describeSelected()
                               : String("empty");
        menu.textDirty = false;
    }

    inline void drawPage(bool isCapture)
    {
        updateMenuText();
        oled.DrawIRPage(menu.label.c_str(),
                        menu.description.c_str(),
                        "Rotary=Change Slot",
                        isCapture);
    }

    inline void updateCaptureOrSend()
    {
        const int encoderDirection = getEncoderDirection();
        if (encoderDirection != 0 && !manager.isSending())
        {
            menu.textDirty = true;
            if (encoderDirection > 0)
            {
                if (menu.selectedMenu == 1)
                    manager.nextSendSlot();
                else
                    manager.nextSlot();
                buzzer.playOnceTone(NOTE_A6, 15);
            }
            else
            {
                if (menu.selectedMenu == 1)
                    manager.prevSendSlot();
                else
                    manager.prevSlot();
                buzzer.playOnceTone(NOTE_AS5, 15);
            }
        }

        switch (menu.selectedMenu)
        {
        case 0:
        {
            const IRCaptureResult result = manager.update();
            if (result == IR_RESULT_OK)
            {
                menu.textDirty = true;
                buzzer.playOnceTone(NOTE_C6, 100);
            }

            drawPage(true);
            break;
        }

        case 1:
        {
            if (InputManager::buttonEvents.shortPress)
                manager.beginSend(3);

            if (manager.updateSend() == IR_SEND_OK)
                buzzer.playOnceTone(NOTE_C6, 100);

            drawPage(false);
            break;
        }

        default:
            break;
        }
    }

    inline void update(int encoderOrigin)
    {
        if (menu.onCaptureOrSend)
        {
            updateCaptureOrSend();
            return;
        }

        getEncoderDirection();
        menu.selectedMenu =
            getNavPos_BasedOnEncoder(getEncoderPos(), encoderOrigin, 2);

        if (menu.lastSelectedMenuIndex == menu.selectedMenu)
            return;

        menu.lastSelectedMenuIndex = menu.selectedMenu;
        oled.DrawIRMenuPage(menu.selectedMenu);
    }
}

#endif
