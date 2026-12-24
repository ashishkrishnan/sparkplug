#ifndef STATUS_ROUTER_H
#define STATUS_ROUTER_H

#include <WebServer.h>
#include "../../core/StatusJson.h"

class StatusRouter {
public:
    static void handle(WebServer &server) {
        server.send(200, "application/json", StatusJson::render(system_manager.status()));
    }
};
#endif
