#ifndef DIAGNOSTICS_H
#define DIAGNOSTICS_H

#include <stdint.h>

namespace DeviceDiagnostics
{
    void enter();
    void exit();
    void handleShortPress(uint8_t encoderOrigin);
    void update(uint8_t encoderOrigin);
}

#endif
