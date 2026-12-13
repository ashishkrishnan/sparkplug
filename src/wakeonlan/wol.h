#ifndef WOL_H
#define WOL_H
#include <Arduino.h>
#include <WiFiUdp.h>
#include "WolPacket.h"
#include "../connectivity/connectivity.h"

typedef void (*WakeCallback)(String, String);

/**
 * Handles Wake-on-lan functionality. In prior versions of sparkplug, it was present in WebService
 */
class Wol {
private:
    WiFiUDP Udp;
    WakeCallback onWakeUp = nullptr;
    byte packetBuffer[WolPacket::MAGIC_PACKET_SIZE];
    uint8_t _systemMac[6];

public:
    Wol();

    void setupWol(WakeCallback onWakeUpCallback, IConnection &network);

    void handleWolLoop();
};

#endif //WOL_H
