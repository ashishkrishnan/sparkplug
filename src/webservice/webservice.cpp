#include "webservice.h"
#include "../config/config.h"

#include "routers/HealthRouter.h"
#include "routers/WakeRouter.h"
#include "routers/ShutdownRouter.h"
#include "routers/DebugRouter.h"
#include "routers/StrategiesRouter.h"
#include "routers/ConfigRouter.h"
#include "routers/HomeRouter.h"
#include "routers/StatusRouter.h"
#include "routers/RestartRouter.h"

WebService::WebService() : server(HTTP_PORT) {
}

void WebService::setupWebAPI(Connectivity &network, IKeyboard &keyboard) {
    _network = &network;
    _keyboard = &keyboard;

    Log.log("[Webservice] WebService Starting");

    server.on("/", HTTP_GET, [this]() {
        HomeRouter::handle(server, *_network);
    });

    server.on("/setup", HTTP_GET, [this]() {
        HomeRouter::handleSetup(server);
    });

    server.on("/config", HTTP_GET, [this]() {
        ConfigRouter::handleGet(server);
    });

    server.on("/config", HTTP_POST, [this]() {
        ConfigRouter::handlePost(server);
    });

    server.on("/status", HTTP_GET, [this]() {
        StatusRouter::handle(server);
    });

    server.on("/health", HTTP_GET, [this]() {
        HealthRouter::handle(server, *_network);
    });

    server.on("/wake", HTTP_ANY, [this]() {
        WakeRouter::handle(server);
    });

    server.on("/shutdown", HTTP_ANY, [this]() {
        ShutdownRouter::handle(server);
    });

    server.on("/restart", HTTP_ANY, [this]() {
        RestartRouter::handle(server);
    });

    server.on("/strategies", HTTP_GET, [this]() {
        StrategiesRouter::handle(server);
    });

    server.on("/debug/type", HTTP_GET, [this]() {
        DebugRouter::handleType(server, *_keyboard);
    });

    server.on("/logs", HTTP_GET, [this]() {
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "text/plain", "");
        Log.dumpLogs(server.client());
        server.client().stop();
    });

    server.begin();
    Log.log("[WebService] Service Ready!");
}

void WebService::handleWebAPILoop() {
    server.handleClient();
}
