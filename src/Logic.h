#ifndef LOGIC_H
#define LOGIC_H

#include "App/ConsoleController.h"

// Compatibility entry point for older code.
inline void ConsoleLogic()
{
    ConsoleController::run();
}

#endif
