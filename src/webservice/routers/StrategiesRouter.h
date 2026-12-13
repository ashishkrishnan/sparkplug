#ifndef STRATEGIES_ROUTER_H
#define STRATEGIES_ROUTER_H

#include <WebServer.h>
#include "../../boot/BootStrategy.h"
#include "../../config/config.h"

class StrategiesRouter {
public:
    static void handle(WebServer &server) {
        String json = "{";
        json += "\"default\": \"" + String(DEFAULT_BOOT_STRATEGY) + "\",";
        json += "\"wait_before_selecting_ms\": " + String(TIME_TAKEN_TO_REACH_BOOT_MENU_IN_MILLIS) + ",";
        json += "\"strategies\": [";

        for (size_t i = 0; i < BootStrategy::COUNT; i++) {
            const BootStrategy::Info &strategy = BootStrategy::ALL[i];
            if (i > 0) json += ",";
            json += "{";
            json += "\"name\": \"" + String(strategy.name) + "\",";
            json += "\"description\": \"" + String(strategy.description) + "\"";
            json += "}";
        }

        json += "]";
        json += "}";

        server.send(200, "application/json", json);
    }
};
#endif
