#ifndef SHUTDOWN_ROUTER_H
#define SHUTDOWN_ROUTER_H

#include <WebServer.h>
#include "../../core/systemmanager.h"

class ShutdownRouter {
public:
    static void handle(WebServer &server) {
        bool force = (server.arg("force") == "true");
        bool hard = (server.arg("hard") == "true");

        CommandResult result = system_manager.triggerShutdown("Web", force, hard);
        switch (result) {
            case CommandResult::SUCCESS:
                server.send(200, "text/plain", hard ? "Hard power-off Started" : "Shutdown Sequence Started");
                break;

            case CommandResult::ALREADY_OFFLINE:
                server.send(409, "text/plain", "Target PC is already Offline.");
                break;

            case CommandResult::BUSY:
                server.send(429, "text/plain", "System Busy. Sequence in progress");
                break;

            case CommandResult::THERMAL_UNSAFE:
            case CommandResult::ALREADY_ONLINE:
                // Not produced by shutdown.
                server.send(500, "text/plain", "Unexpected result");
                break;
            case CommandResult::COOLING_DOWN: {
                long remaining = system_manager.getCoolDownRemaining();
                String msg = "Safety Check for active cooldown period (" + String(remaining) +
                             "s remaining). Use ?force=true to override.";
                server.send(429, "text/plain", msg);
                break;
            }
        }
    }
};
#endif
