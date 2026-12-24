#ifndef RESTART_ROUTER_H
#define RESTART_ROUTER_H

#include <WebServer.h>
#include "../../core/systemmanager.h"
#include "../../config/Settings.h"

class RestartRouter {
public:
    static void handle(WebServer &server) {
        bool force = (server.arg("force") == "true");

        String os = server.hasArg("os") ? server.arg("os") : OS_NAME_PRIMARY;
        if (os == "primary" || os == OS_NAME_PRIMARY || os == "first" || os == "default") {
            os = OS_NAME_PRIMARY;
        } else if (os == "secondary" || os == OS_NAME_SECONDARY || os == "second") {
            os = OS_NAME_SECONDARY;
        }
        if (!settings.isDualBoot()) os = OS_NAME_PRIMARY;

        String strategy = server.hasArg("strategy") ? server.arg("strategy") : settings.defaultStrategy();
        CommandResult result = system_manager.triggerRestart(os, strategy, force, "Web");

        switch (result) {
            case CommandResult::SUCCESS:
                server.send(200, "text/plain", "Restart Sequence Started for " + os + ". Follow it at /status");
                break;

            case CommandResult::BUSY:
                server.send(429, "text/plain", "System Busy. Sequence in progress");
                break;

            case CommandResult::COOLING_DOWN: {
                long remaining = system_manager.getCoolDownRemaining();
                server.send(429, "text/plain", "Safety Check for active cooldown period (" + String(remaining) +
                                               "s remaining). Use ?force=true to override.");
                break;
            }

            case CommandResult::THERMAL_UNSAFE:
                server.send(503, "text/plain", "Critical: System Unsafe (Thermal Limit Exceeded)");
                break;

            case CommandResult::ALREADY_ONLINE:
            case CommandResult::ALREADY_OFFLINE:
                server.send(500, "text/plain", "Unexpected result");
                break;
        }
    }
};
#endif
