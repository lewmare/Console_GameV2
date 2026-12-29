#include "IR/IR_Clone.h"

namespace IRClone
{
    IRManager manager;
    MenuState menu;
    uint8_t selectedProfileIndex = 0;
    bool isEditingProfileName = false;
    char profileNameDraft[IR_PROFILE_NAME_LENGTH] = {};
    uint8_t profileNamePosition = 0;
    bool profilePageNeedsRedraw = true;
    String profileStatus;
} // namespace IRClone
