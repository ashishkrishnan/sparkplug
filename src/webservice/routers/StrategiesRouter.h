#ifndef STRATEGIES_ROUTER_H
#define STRATEGIES_ROUTER_H

#include <WebServer.h>
#include "../../boot/BootStrategy.h"
#include "../../config/Settings.h"

class StrategiesRouter {
public:
    static void handle(WebServer &server) {
        String json = "{";
        json += "\"default\": \"" + settings.defaultStrategy() + "\",";
        json += "\"wait_before_selecting_ms\": " + String(settings.bootMenuWaitMillis()) + ",";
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
