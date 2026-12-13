#include "connectivity.h"
#include "../config/config.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <ESPping.h>

#include "../logger/EventLogger.h"

void Connectivity::setupWifi() {
    WiFi.setHostname(HOSTNAME);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    while (WiFi.status() != WL_CONNECTED) delay(500);
}

void Connectivity::setupHostName() {
    MDNS.begin(HOSTNAME);
    ArduinoOTA.setHostname(HOSTNAME);
    ArduinoOTA.begin();
}

void Connectivity::handleConnectivityLoop() {
    ArduinoOTA.handle();
}

bool Connectivity::isTargetPCAlive() {
    if (WiFi.status() != WL_CONNECTED) {
        Log.log("[Connectivity] WiFi not connected, cannot ping target PC");
        return false;
    }

    IPAddress addr;
    if (!addr.fromString(TARGET_PC_IP_ADDRESS)) return false;

    // One ping per attempt and stop at the first reply. The library default of
    // 5 pings at 1s intervals froze the main loop for ~5 seconds on every command.
    for (int attempt = 0; attempt < PING_ATTEMPTS; attempt++) {
        if (Ping.ping(addr, 1)) return true;
    }
    return false;
}

String Connectivity::getIpAddress() {
    return WiFi.localIP().toString();
}

long Connectivity::getWifiSignalStrength() {
    return WiFi.RSSI();
}

String Connectivity::getMacAddress() {
    return WiFi.macAddress();
}

void Connectivity::getMacBytes(uint8_t *buf) {
    WiFi.macAddress(buf);
}
