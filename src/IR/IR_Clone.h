#ifndef IR_CLONE_H
#define IR_CLONE_H

#include "Runtime.h"
#include "IR_Manager.h"

namespace IRClone
{
    constexpr const char *menuItems[] = {"Capture", "Send", "Profiles"};
    constexpr uint8_t menuItemCount = sizeof(menuItems) / sizeof(menuItems[0]);

    struct MenuState
    {
        int selectedMenu = 0;
        bool onCaptureOrSend = false;
        bool onProfiles = false;
        int lastSelectedMenuIndex = -1;
        bool textDirty = true;
        String label;
        String description;
        String status;
    };

    extern IRManager manager;
    extern MenuState menu;
    extern uint8_t selectedProfileIndex;
    extern bool isEditingProfileName;
    extern char profileNameDraft[IR_PROFILE_NAME_LENGTH];
    extern uint8_t profileNamePosition;
    extern bool profilePageNeedsRedraw;
    extern String profileStatus;

    inline void updateProfileManager(int &encoderOrigin);
    inline void handleProfileShortPress(int &encoderOrigin);

    inline void begin(uint8_t receivePin, uint8_t transmitPin)
    {
        manager.begin(receivePin, transmitPin);
    }

    inline void drawMenu()
    {
        const uint8_t selectedIndex = static_cast<uint8_t>(menu.selectedMenu);
        const uint8_t previousIndex = (selectedIndex + menuItemCount - 1) % menuItemCount;
        const uint8_t nextIndex = (selectedIndex + 1) % menuItemCount;
        oled.DrawMenu(menuItems[selectedIndex], menuItems[previousIndex], menuItems[nextIndex],
                      selectedIndex, menuItemCount);
    }

    inline void enter(int selectedSlot = 0)
    {
        menu.selectedMenu = 0;
        menu.onCaptureOrSend = false;
        menu.onProfiles = false;
        menu.lastSelectedMenuIndex = 0;
        menu.textDirty = true;
        menu.status = "";
        selectedProfileIndex = static_cast<uint8_t>(selectedSlot);
        manager.setSlot(selectedSlot);
        drawMenu();
    }

    inline void exit()
    {
        manager.cancelSend();
        menu.onCaptureOrSend = false;
        menu.onProfiles = false;
        menu.lastSelectedMenuIndex = -1;
    }

    inline void handleShortPress(int &encoderOrigin)
    {
        if (menu.onProfiles)
        {
            handleProfileShortPress(encoderOrigin);
            return;
        }

        if (menu.onCaptureOrSend)
            return;

        if (menu.selectedMenu == 2)
        {
            menu.onProfiles = true;
            selectedProfileIndex = 0;
            manager.setSlot(0);
            profileStatus = "";
            profilePageNeedsRedraw = true;
            encoderOrigin = getEncoderPos();
            return;
        }

        manager.setSlot(selectedProfileIndex);
        menu.onCaptureOrSend = true;
        menu.textDirty = true;
        InputManager::buttonEvents.shortPress = false;
        encoderOrigin = getEncoderPos();
        buzzer.playOnceTone(NOTE_G7, 100);
    }

    inline void updateMenuText()
    {
        if (!menu.textDirty)
            return;

        menu.label = manager.slotLabel();
        const int selectedSlot = manager.getSelectedIdx();
        menu.description =
            manager.slotHasSignal(selectedSlot) ? manager.describeSelected() : String("empty");
        menu.textDirty = false;
    }

    inline void drawPage(bool isCapture)
    {
        updateMenuText();
        const char *hint = menu.status.length() == 0 ? "Rotary=Change Slot" : menu.status.c_str();
        oled.DrawIRPage(menu.label.c_str(), menu.description.c_str(), hint, isCapture);
    }

    inline void updateCaptureOrSend()
    {
        const int encoderDirection = getEncoderDirection();
        if (encoderDirection != 0 && !manager.isSending())
        {
            menu.textDirty = true;
            menu.status = "";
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
                menu.status = "Profile saved";
                buzzer.playOnceTone(NOTE_C6, 100);
            }
            else if (result == IR_RESULT_SAVE_FAILED)
            {
                menu.textDirty = true;
                menu.status = "Storage error";
                buzzer.playOnceTone(NOTE_AS5, 100);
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

    inline void update(int &encoderOrigin)
    {
        if (menu.onProfiles)
        {
            updateProfileManager(encoderOrigin);
            return;
        }

        if (menu.onCaptureOrSend)
        {
            updateCaptureOrSend();
            return;
        }

        getEncoderDirection();
        menu.selectedMenu = getNavPos_BasedOnEncoder(getEncoderPos(), encoderOrigin, menuItemCount);

        if (menu.lastSelectedMenuIndex == menu.selectedMenu)
            return;

        menu.lastSelectedMenuIndex = menu.selectedMenu;
        drawMenu();
    }

    inline void updateProfileManager(int &encoderOrigin)
    {
        const int direction = getEncoderDirection();
        if (isEditingProfileName)
        {
            constexpr char allowedCharacters[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
            char *current = strchr(allowedCharacters, profileNameDraft[profileNamePosition]);
            int characterIndex = current == nullptr ? 1 : current - allowedCharacters;
            const int characterCount = sizeof(allowedCharacters) - 1;
            characterIndex = (characterIndex + direction + characterCount) % characterCount;
            profileNameDraft[profileNamePosition] = allowedCharacters[characterIndex];
            profilePageNeedsRedraw |= direction != 0;
            encoderOrigin = getEncoderPos();
        }
        else
        {
            const uint8_t nextIndex =
                getNavPos_BasedOnEncoder(getEncoderPos(), encoderOrigin, IR_MAX_SIGNALS);
            if (nextIndex != selectedProfileIndex)
            {
                selectedProfileIndex = nextIndex;
                manager.setSlot(nextIndex);
                profileStatus = "";
                profilePageNeedsRedraw = true;
            }
        }

        if (!profilePageNeedsRedraw)
            return;

        const char *name =
            isEditingProfileName ? profileNameDraft : manager.profileName(selectedProfileIndex);
        const String description = manager.describeSlot(selectedProfileIndex);
        char positionText[24];
        snprintf(positionText, sizeof(positionText), "%u/%u: %s",
                 static_cast<unsigned int>(selectedProfileIndex + 1),
                 static_cast<unsigned int>(IR_MAX_SIGNALS), description.c_str());

        const char *hint = isEditingProfileName ? "Rotary: char Press: next Hold: save"
                                                : "Press: rename Hold: back";
        const String &status = profileStatus;
        oled.DrawCompactMessagePage(isEditingProfileName ? "Rename IR Profile" : "IR Profiles",
                                    name, status.length() == 0 ? positionText : status.c_str(),
                                    hint);
        profilePageNeedsRedraw = false;
    }

    inline void handleProfileShortPress(int &encoderOrigin)
    {
        InputManager::buttonEvents.shortPress = false;
        profileStatus = "";
        if (!isEditingProfileName)
        {
            strlcpy(profileNameDraft, manager.profileName(selectedProfileIndex),
                    sizeof(profileNameDraft));
            profileNamePosition = 0;
            isEditingProfileName = true;
            encoderOrigin = getEncoderPos();
        }
        else if (profileNamePosition + 1 < IR_PROFILE_NAME_LENGTH - 1)
        {
            ++profileNamePosition;
            if (profileNameDraft[profileNamePosition] == '\0')
            {
                profileNameDraft[profileNamePosition] = 'A';
                profileNameDraft[profileNamePosition + 1] = '\0';
            }
        }
        profilePageNeedsRedraw = true;
        buzzer.playOnceTone(NOTE_G7, 70);
    }

    inline bool handleProfileLongPress(int &encoderOrigin)
    {
        if (!menu.onProfiles)
            return false;

        if (!isEditingProfileName)
        {
            InputManager::buttonEvents.longPress = false;
            menu.onProfiles = false;
            menu.lastSelectedMenuIndex = -1;
            encoderOrigin = getEncoderPos();
            drawMenu();
            return true;
        }

        InputManager::buttonEvents.longPress = false;
        while (profileNameDraft[0] != '\0')
        {
            const size_t length = strlen(profileNameDraft);
            if (length == 0 || profileNameDraft[length - 1] != ' ')
                break;
            profileNameDraft[length - 1] = '\0';
        }
        if (profileNameDraft[0] == '\0')
            snprintf(profileNameDraft, sizeof(profileNameDraft), "Remote %u",
                     static_cast<unsigned int>(selectedProfileIndex + 1));

        const bool saved = manager.setProfileName(selectedProfileIndex, profileNameDraft);
        profileStatus = saved ? "Profile saved" : "Save failed";
        isEditingProfileName = false;
        profilePageNeedsRedraw = true;
        encoderOrigin = getEncoderPos();
        return true;
    }
} // namespace IRClone

#endif
