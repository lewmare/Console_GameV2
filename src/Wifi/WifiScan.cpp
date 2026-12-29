#include "Wifi/WifiScan.h"

namespace WifiScanner
{
    State state = State::Idle;
    int networkCount = 0;
    int totalNetworkCount = 0;
    char ssids[MAX_NETWORKS][SSID_MAX_LENGTH] = {};
    int signalStrengths[MAX_NETWORKS] = {};
    unsigned long lastScanAt = 0;
    unsigned long scanStartedAt = 0;
    unsigned long lastScanPollAt = 0;
    bool displayHasDrawn = false;
} // namespace WifiScanner
