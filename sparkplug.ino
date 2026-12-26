#include "src/boot/keyboard/usbkeyboard.h"
#include "src/power/relay.h"
#include "src/power/powersense.h"
#include "src/safety/safety.h"
#include "src/power/power.h"
#include "src/boot/boot.h"
#include "src/connectivity/connectivity.h"
#include "src/webservice/webservice.h"
#include "src/wakeonlan/wol.h"
#include "src/time/timeprovider.h"
#include "src/logger/EventLogger.h"
#include <Arduino.h>
#include <ArduinoOTA.h>
#include "src/core/systemmanager.h"
#include "src/config/NvsSettingsStore.h"

Relay hwRelay;
NvsSettingsStore settingsStore;
GpioPowerSense hwPowerSense;
USBKeyboard hwKb;

Connectivity network;

Power power(&hwRelay);
Boot *bootSystem = nullptr;
Safety safety;
WebService web_service;
Wol *wol = nullptr;

void onWolRequest(String os, String strategy);

void setup() {
    Serial.begin(115200);
    Log.setup(); // Initialize File System and Logger first
    hwKb.init();
    delay(2000);

    Log.log("Starting system");

    settings.begin(&settingsStore);

    power.setup();
    hwPowerSense.configure();
    network.setupWifi();
    time_provider.setup();
    Log.setTimeProvider([]() -> String {
        return time_provider.getFormattedTime();
    });
    ArduinoOTA.onStart([]() {
        power.release();
        Log.log("[OTA] Firmware update started, power button released");
    });
    network.setupHostName();
    safety.setup(&network, &hwPowerSense);
    Log.log(hwPowerSense.isAvailable()
                ? "[Safety] Target PC state is read from the power-sense pin"
                : "[Safety] Target PC state is read via ping (no power-sense pin configured)");

    bootSystem = new Boot(&hwKb);
    system_manager.setup(&power, bootSystem, &safety);

    wol = new Wol();
    wol->setupWol(onWolRequest, network);

    web_service.setupWebAPI(network, hwKb);

    Log.log("[Sparkplug] Boot Complete - All systems go!");
}

void loop() {
    network.handleConnectivityLoop();

    // Handle Wake-on-Lan requests
    wol->handleWolLoop();

    // Handle API requests
    web_service.handleWebAPILoop();
    system_manager.update();
}

void onWolRequest(String os, String strategy) {
    Log.log("[WoL] Received Wake-on-Lan request for " + os);
    CommandResult result = system_manager.triggerWake(os, strategy, false, "WoL");
    if (result != CommandResult::SUCCESS) {
        Log.log("[WoL] Wake request not executed: " + String(toString(result)));
    }
}
