#include "connectivity.h"
#include "../config/config.h"
#include "../config/Settings.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <ESPping.h>

#include "../logger/EventLogger.h"

void Connectivity::setupWifi() {
    WiFi.mode(WIFI_STA);
    WiFi.setHostname(HOSTNAME);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASS);

    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_CONNECT_TIMEOUT_IN_SECONDS * 1000) {
        delay(500);
    }

    _wasConnected = (WiFi.status() == WL_CONNECTED);
    _lastReconnectAttempt = millis();
    if (!_wasConnected) {
        // Keep booting: the relay and keyboard must stay in a known state, and
        // handleConnectivityLoop() keeps retrying in the background.
        Log.log("[Connectivity] WiFi not connected after " + String(WIFI_CONNECT_TIMEOUT_IN_SECONDS) +
                "s. Continuing boot and retrying in the background");
    }
}

void Connectivity::setupHostName() {
    MDNS.begin(HOSTNAME);
    ArduinoOTA.setHostname(HOSTNAME);
    if (OTA_PASSWORD[0] != '\0') ArduinoOTA.setPassword(OTA_PASSWORD);
    ArduinoOTA.begin();
}

void Connectivity::handleConnectivityLoop() {
    ArduinoOTA.handle();

    bool connected = (WiFi.status() == WL_CONNECTED);
    if (connected != _wasConnected) {
        Log.log(connected
                    ? "[Connectivity] WiFi connected. IP " + getIpAddress()
                    : String("[Connectivity] WiFi connection lost"));
        _wasConnected = connected;
        _lastReconnectAttempt = millis();
    }

    if (!connected && millis() - _lastReconnectAttempt >= WIFI_RECONNECT_INTERVAL_IN_SECONDS * 1000) {
        _lastReconnectAttempt = millis();
        WiFi.reconnect();
    }
}

bool Connectivity::isTargetPCAlive() {
    if (WiFi.status() != WL_CONNECTED) {
        Log.log("[Connectivity] WiFi not connected, cannot ping target PC");
        return false;
    }

    IPAddress addr;
    if (!addr.fromString(settings.targetIp())) return false;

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
