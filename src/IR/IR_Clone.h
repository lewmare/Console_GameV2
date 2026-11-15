#ifndef IR_CLONE_H
#define IR_CLONE_H

IRManager irManager;

struct IRMenuData
{
    int selectedMenu = 0;
    bool onCaptureOrSend = false;
    int lastSelectedMenuIndex = -1;
    bool textDirty = true;
    String label, desc;
};

IRMenuData irMenuData;

void initIR(int Rpin, int Tpin)
{
    irManager.begin(Rpin, Tpin);
}

static inline void startIRCAPTUREORSEND()
{

    int DirEncoder = getEncoderDirection();

    if (DirEncoder != 0)
        irMenuData.textDirty = true;

    if (DirEncoder == 1)
    {
        irManager.nextSlot();
        buzzer.playOnceTone(NOTE_A6, 15);
    }
    else if (DirEncoder == -1)
    {
        irManager.prevSlot();
        buzzer.playOnceTone(NOTE_AS5, 15);
    }

    switch (irMenuData.selectedMenu)
    {
    // CAPTURE
    case 0:
    {

        IRCaptureResult res = irManager.update();
        if (res == IR_RESULT_OK)
        {
            irMenuData.textDirty = true;
            buzzer.playOnceTone(NOTE_C6, 100);
        }

        if (irMenuData.textDirty)
        {
            irMenuData.label = irManager.slotLabel();
            irMenuData.desc = irManager.slotHasSignal(irManager.getSelectedIdx())
                                  ? irManager.describeSelected()
                                  : String("empty");
            irMenuData.textDirty = false;
        }
        oled.DrawIRPage(irMenuData.label.c_str(), irMenuData.desc.c_str(), "Rotary=Change Slot");

        break;
    }
    case 1:
    {
        if (InputManager::buttonEvents.shortPress)
        {
            IRSendResult res = irManager.send(3);
            if (res == IR_SEND_OK)
            {
                buzzer.playOnceTone(NOTE_C6, 100);
            }
        }

        if (irMenuData.textDirty)
        {
            irMenuData.label = irManager.slotLabel();
            irMenuData.desc = irManager.slotHasSignal(irManager.getSelectedIdx())
                                  ? irManager.describeSelected()
                                  : String("empty");
            irMenuData.textDirty = false;
        }
        oled.DrawIRPage(irMenuData.label.c_str(), irMenuData.desc.c_str(), "Rotary=Change Slot",false);
    }
    break;
    default:
        break;
    }
}

static inline void IR_CloneLunch(int encoderOrigin)
{
    if (!irMenuData.onCaptureOrSend)

    {
        irMenuData.selectedMenu = getNavPos_BasedOnEncoder(getEncoderPos(), encoderOrigin, 2);

        if (irMenuData.lastSelectedMenuIndex == irMenuData.selectedMenu)
            return;

        irMenuData.lastSelectedMenuIndex = irMenuData.selectedMenu;
        oled.DrawIRMenuPage(irMenuData.selectedMenu);
        return;
    }

    startIRCAPTUREORSEND();
}

#endif // IR_CLONE_H
