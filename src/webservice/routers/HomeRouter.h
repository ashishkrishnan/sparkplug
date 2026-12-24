#ifndef HOME_ROUTER_H
#define HOME_ROUTER_H

#include <WebServer.h>
#include "../HomePage.h"
#include "../SetupPage.h"
#include "../ApiAuth.h"
#include "../../connectivity/connectivity.h"
#include "../../core/systemmanager.h"
#include "../../system/systeminfo.h"
#include "../../time/timeprovider.h"

class HomeRouter {
public:
    static void handle(WebServer &server, Connectivity &network) {
        if (!settings.isSetupDone()) {
            server.sendHeader("Location", "/setup");
            server.send(303, "text/plain", "Setup needed");
            return;
        }

        HomePageStatus status;
        status.state = stateText();
        status.uptime = system_info.getUptime();
        status.temperature = String(system_info.getInternalTemp(), 1) + " C";
        status.wifiSignal = String(network.getWifiSignalStrength()) + " dBm";
        status.ipAddress = network.getIpAddress();
        status.time = time_provider.getFormattedTime();
        status.tokenRequired = ApiAuth::isEnabled(API_TOKEN);

        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "text/html; charset=utf-8", "");
        HomePage::render(status, [&server](const char *chunk) {
            server.sendContent(chunk, strlen(chunk));
        });
        server.sendContent("");
    }

    static void handleSetup(WebServer &server) {
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "text/html; charset=utf-8", "");
        SetupPage::render([&server](const char *chunk) {
            server.sendContent(chunk, strlen(chunk));
        }, ApiAuth::isEnabled(API_TOKEN));
        server.sendContent("");
    }

private:
    static String stateText() {
        if (system_manager.isBusy()) return "BUSY";
        long remaining = system_manager.getCoolDownRemaining();
        if (remaining > 0) return "COOLING DOWN " + String(remaining) + "s";
        return "READY";
    }
};
#endif
