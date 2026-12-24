#include "wol.h"

#include "../config/config.h"
#include "../config/Settings.h"
#include "../logger/EventLogger.h"

Wol::Wol() {
    memset(_systemMac, 0, 6);
}

void Wol::setupWol(WakeCallback onWakeUpCallback, IConnection &network) {
    onWakeUp = onWakeUpCallback;
    Udp.begin(WOL_PORT);
    network.getMacBytes(_systemMac);
    Log.log("[WoL] Setup complete");
}

void Wol::handleWolLoop() {
    int packetSize = Udp.parsePacket();
    if (packetSize < (int) WolPacket::MAGIC_PACKET_SIZE) return;

    int bytesRead = Udp.read(packetBuffer, sizeof(packetBuffer));
    if (bytesRead < 0) return;

    WolTarget target = WolPacket::classify(packetBuffer, bytesRead, _systemMac,
                                           VIRTUAL_MAC_HEX_PRIMARY, VIRTUAL_MAC_HEX_SECONDARY);
    if (target == WolTarget::None || !onWakeUp) return;

    if (WOL_REQUIRE_SECUREON_PASSWORD && !WolPacket::hasPassword(packetBuffer, bytesRead, WOL_SECUREON_PASSWORD)) {
        Log.log("[WoL] Magic packet rejected: SecureOn password missing or wrong");
        return;
    }

    bool secondary = (target == WolTarget::Secondary) && settings.isDualBoot();
    const char *os = secondary ? OS_NAME_SECONDARY : OS_NAME_PRIMARY;
    onWakeUp(os, settings.defaultStrategy());
}
