#pragma once
#include <stdint.h>

struct ControlState
{
    uint32_t seq;
    int16_t throttle;         // 0..1000
    int16_t roll, pitch, yaw; // -500..500
    bool arm;
    bool valid;           // at least one frame from the active client
    uint32_t lastRxMs;    // millis() of the last accepted frame
    uint32_t rxOk, rxBad; // accepted / rejected (stale, malformed, other client)
};

void commBegin();              // start access point + HTTP/WebSocket server
void commUpdate();             // call periodically from loop()
ControlState commGetControl(); // thread-safe snapshot
uint32_t commTakeMaxRxGap();   // longest gap between accepted frames [ms], then reset